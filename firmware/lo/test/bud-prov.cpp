// Prov av bud på datorn: tolkningen av datagram och mottagaren med
// dubbletter och spärr (B40).
//
// Del 1: kända datagram, giltiga och ogiltiga.
// Del 2: slumpade och förvanskade datagram. Bara exakta bud går igenom.
// Del 3: dubbletter och spärren.
// Del 4: vilka bud som blir händelser i beteendet.
//
// Bygg och kör: make bud (i den här mappen).
// Med --tolka läser programmet ett datagram på stdin och skriver ordet och
// numret, eller "ingen". bud-prov.py använder det för att prova
// verktyg/bud.py mot samma tolkning som på kortet.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "../src/bud.h"

using bud::Mottagare;
using bud::Sort;

namespace {

int fel = 0;
long kontroller = 0;

void kolla(bool villkor, const char *format, ...) __attribute__((format(printf, 2, 3)));

void kolla(bool villkor, const char *format, ...) {
  ++kontroller;
  if (villkor) return;
  ++fel;
  if (fel > 20) return;
  va_list ap;
  va_start(ap, format);
  printf("  FEL: ");
  vprintf(format, ap);
  printf("\n");
  va_end(ap);
}

uint32_t slump = 20261214u;
uint32_t nasta() {
  slump ^= slump << 13;
  slump ^= slump >> 17;
  slump ^= slump << 5;
  return slump;
}

Sort tolka(const std::string &s, bool *harNr = nullptr, uint16_t *nr = nullptr) {
  return bud::tolka(reinterpret_cast<const uint8_t *>(s.data()), static_cast<int>(s.size()), harNr, nr);
}

Sort tag(Mottagare &m, const std::string &s, uint32_t nu) {
  return m.tag(reinterpret_cast<const uint8_t *>(s.data()), static_cast<int>(s.size()), nu);
}

const Sort ALLA[] = {Sort::fraga, Sort::svar, Sort::klart, Sort::bra, Sort::illa, Sort::slack, Sort::tand};

void kanda() {
  printf("Del 1: kända datagram\n");
  for (Sort s : ALLA) {
    std::string o = bud::ord(s);
    bool harNr = true;
    uint16_t nr = 7;
    kolla(tolka("lo1 " + o, &harNr, &nr) == s && !harNr && nr == 0, "lo1 %s tolkades inte", o.c_str());
    kolla(tolka("lo1 " + o + "\n") == s && tolka("lo1 " + o + "\r\n") == s, "lo1 %s med radslut tolkades inte", o.c_str());
    kolla(tolka("lo1 " + o + " 0", &harNr, &nr) == s && harNr && nr == 0, "lo1 %s 0 tolkades inte", o.c_str());
    kolla(tolka("lo1 " + o + " 65535\n", &harNr, &nr) == s && harNr && nr == 65535, "lo1 %s 65535 tolkades inte", o.c_str());
    kolla(tolka("lo1 " + o + " 4711", &harNr, &nr) == s && harNr && nr == 4711, "lo1 %s 4711 tolkades inte", o.c_str());
    kolla(strlen(bud::namn(s)) > 0, "budet %s har inget namn", o.c_str());
  }
  kolla(strlen(bud::ord(Sort::ingen)) == 0, "ingen har ett ord");

  const char *ogiltiga[] = {
      "",          "lo1",          "lo1 ",          "lo1  klart",   "lo2 klart",     "Lo1 klart",       "lo1 Klart",
      "lo1 klar",  "lo1 klartt",   "lo1 klart ",    "lo1 klart  1", "lo1 klart 01",  "lo1 klart 65536", "lo1 klart 123456",
      "lo1 klart -1", "lo1 klart 1 2", "lo1 klart x", " lo1 klart",  "lo1 klart\n\n", "lo1 klart\r",     "lo1\tklart",
      "lo1 ingen", "klart",        "lo1 klart 1 ",  "lo1 fraga?",   "lo1 släck",     "lo1 klart 99999", "lo1 bra 6553600001",
  };
  for (const char *o : ogiltiga) kolla(tolka(o) == Sort::ingen, "\"%s\" tolkades som ett bud", o);
  kolla(bud::tolka(nullptr, 9) == Sort::ingen, "nullptr tolkades som ett bud");
  kolla(tolka(std::string("lo1 klart\0", 10)) == Sort::ingen, "ett datagram med en nolla sist tolkades som ett bud");
  kolla(tolka(std::string("lo1 \0lart", 9)) == Sort::ingen, "ett datagram med en nolla i ordet tolkades som ett bud");
  // Det längsta budet ryms, och ett byte till gör det inte.
  std::string langst = "lo1 fraga 65535\r\n";
  kolla(static_cast<int>(langst.size()) <= bud::LANGST && tolka(langst) == Sort::fraga, "det längsta budet ryms inte i LANGST");
  kolla(tolka(std::string(bud::LANGST + 1, 'a')) == Sort::ingen, "ett för långt datagram tolkades som ett bud");
}

void slumpade() {
  printf("Del 2: slumpade och förvanskade datagram\n");
  // Helt slumpade byte: inget ska gå igenom, och inget ska läsas utanför datagrammet.
  int igenom = 0;
  for (int i = 0; i < 300000; ++i) {
    int n = static_cast<int>(nasta() % 40);
    std::vector<uint8_t> d(n);   // exakt så stor, så att en läsning utanför syns med en adresskontroll
    for (int k = 0; k < n; ++k) d[k] = static_cast<uint8_t>(nasta() >> (nasta() % 2 == 0 ? 24 : 0));
    if (bud::tolka(d.data(), n) != Sort::ingen) ++igenom;
  }
  kolla(igenom == 0, "%d slumpade datagram tolkades som bud", igenom);

  // Giltiga bud med en byte ändrad, tillagd eller borttagen: bara det som fortfarande är ett giltigt bud går igenom.
  int provade = 0, kvar = 0, felaktiga = 0;
  for (int i = 0; i < 200000; ++i) {
    Sort s = ALLA[nasta() % 7];
    std::string d = std::string("lo1 ") + bud::ord(s);
    bool medNr = nasta() % 2 == 0;
    if (medNr) d += " " + std::to_string(nasta() % 65536);
    std::string f = d;
    size_t plats = nasta() % (f.size() + 1);
    switch (nasta() % 3) {
      case 0: if (plats < f.size()) f[plats] = static_cast<char>(nasta()); break;
      case 1: f.insert(plats, 1, static_cast<char>(nasta())); break;
      default: if (plats < f.size()) f.erase(plats, 1); break;
    }
    if (f == d) continue;
    ++provade;
    bool harNr = false;
    uint16_t nr = 0;
    Sort t = tolka(f, &harNr, &nr);
    if (t == Sort::ingen) continue;
    ++kvar;
    // Det som gick igenom ska vara exakt ett bud, skrivet på det enda sättet.
    std::string facit = std::string("lo1 ") + bud::ord(t) + (harNr ? " " + std::to_string(nr) : "");
    if (f != facit && f != facit + "\n" && f != facit + "\r\n") ++felaktiga;
  }
  kolla(felaktiga == 0, "%d förvanskade datagram gick igenom utan att vara ett rätt skrivet bud", felaktiga);
  printf("  300 000 slumpade datagram: inget tolkades som ett bud. %d förvanskade bud: %d var fortfarande rätt skrivna bud\n"
         "  (ett annat nummer eller ett radslut), inget annat gick igenom.\n",
         provade, kvar);
}

void mottagaren() {
  printf("Del 3: dubbletter och spärren\n");
  {
    Mottagare m;
    kolla(tag(m, "lo1 klart 17", 1000) == Sort::klart, "det första budet gick inte igenom");
    kolla(tag(m, "lo1 klart 17", 1060) == Sort::ingen, "kopian 60 ms senare räknades en gång till");
    kolla(tag(m, "lo1 klart 17", 3900) == Sort::ingen, "kopian 2,9 s senare räknades en gång till");
    kolla(tag(m, "lo1 klart 17", 4000) == Sort::klart, "samma nummer 3 s senare räknades inte som ett nytt bud");
    kolla(tag(m, "lo1 klart 18", 4010) == Sort::klart, "ett nytt nummer räknades som en dubblett");
    kolla(tag(m, "lo1 bra 18", 4020) == Sort::bra, "ett annat ord med samma nummer räknades som en dubblett");
    kolla(tag(m, "lo1 bra", 4030) == Sort::bra && tag(m, "lo1 bra", 4040) == Sort::bra, "bud utan nummer räknades som dubbletter");
    kolla(tag(m, "skräp", 4050) == Sort::ingen, "skräp gick igenom");
    kolla(m.godkanda() == 6 && m.dubbletter() == 2 && m.ogiltiga() == 1 && m.sparrade() == 0,
          "räknarna: %u godkända, %u dubbletter, %u ogiltiga, %u spärrade", static_cast<unsigned>(m.godkanda()),
          static_cast<unsigned>(m.dubbletter()), static_cast<unsigned>(m.ogiltiga()), static_cast<unsigned>(m.sparrade()));
  }
  // Spärren: åtta i följd, sedan ett var fjärde sekund.
  for (uint32_t bas : {0u, 123456u, 0xFFFFFFFFu - 9000u}) {
    Mottagare m;
    int igenom = 0;
    for (int i = 0; i < 20; ++i)
      if (tag(m, "lo1 klart", bas + static_cast<uint32_t>(i) * 10) != Sort::ingen) ++igenom;
    kolla(igenom == 8 && m.sparrade() == 12, "20 bud på 0,2 s: %d gick igenom, väntat 8", igenom);
    kolla(tag(m, "lo1 klart", bas + 3900) == Sort::ingen, "ett bud gick igenom före 4 s");
    kolla(tag(m, "lo1 klart", bas + 4100) == Sort::klart, "inget bud gick igenom efter 4 s");
    kolla(tag(m, "lo1 klart", bas + 4200) == Sort::ingen, "två bud gick igenom efter 4 s");
    // En minut med tio bud per sekund: 15 till går igenom.
    igenom = 0;
    for (int i = 0; i < 600; ++i)
      if (tag(m, "lo1 klart", bas + 4200 + static_cast<uint32_t>(i) * 100) != Sort::ingen) ++igenom;
    kolla(igenom >= 14 && igenom <= 15, "en minut med tio bud per sekund: %d gick igenom, väntat 15", igenom);
    // Efter en lång paus är spärren full igen, men inte mer än full.
    igenom = 0;
    for (int i = 0; i < 20; ++i)
      if (tag(m, "lo1 klart", bas + 4000000u + static_cast<uint32_t>(i)) != Sort::ingen) ++igenom;
    kolla(igenom == 8, "efter en timmes paus: %d bud i följd gick igenom, väntat 8", igenom);
  }
  {
    // Ett bud var femte sekund går alltid igenom.
    Mottagare m;
    int igenom = 0;
    for (int i = 0; i < 1000; ++i)
      if (tag(m, "lo1 fraga " + std::to_string(i), static_cast<uint32_t>(i) * 5000u) == Sort::fraga) ++igenom;
    kolla(igenom == 1000 && m.sparrade() == 0, "ett bud var femte sekund: %d av 1000 gick igenom", igenom);
  }
  {
    // Skräp och dubbletter kostar inget: efter tusen av varje går åtta bud igenom.
    Mottagare m;
    tag(m, "lo1 svar 5", 0);
    for (int i = 0; i < 1000; ++i) {
      tag(m, "lo9 skräp", 1);
      tag(m, "lo1 svar 5", 2);
    }
    int igenom = 0;
    for (int i = 0; i < 20; ++i)
      if (tag(m, "lo1 bra", 3) != Sort::ingen) ++igenom;
    kolla(igenom == 7, "efter skräp och dubbletter: %d bud gick igenom, väntat 7 (ett var redan använt)", igenom);
  }
  {
    // Slumpad ström: antalet godkända håller sig under spärrens tak.
    Mottagare m;
    uint32_t nu = 5000;
    const uint32_t start = nu;
    for (int i = 0; i < 200000; ++i) {
      nu += nasta() % 300;
      std::string d = nasta() % 5 == 0 ? "skräp" : std::string("lo1 ") + bud::ord(ALLA[nasta() % 7]) + " " + std::to_string(nasta() % 4);
      tag(m, d, nu);
    }
    uint32_t tak = 8 + (nu - start) / 4000 + 1;
    kolla(m.godkanda() <= tak && m.godkanda() + 20 >= tak, "slumpad ström: %u godkända, taket är %u",
          static_cast<unsigned>(m.godkanda()), static_cast<unsigned>(tak));
    kolla(m.godkanda() + m.dubbletter() + m.sparrade() + m.ogiltiga() == 200000, "räknarna summerar inte till antalet datagram");
    printf("  Slumpad ström, 200 000 datagram på %u s: %u godkända (taket %u), %u dubbletter, %u spärrade, %u ogiltiga.\n",
           static_cast<unsigned>((nu - start) / 1000), static_cast<unsigned>(m.godkanda()), static_cast<unsigned>(tak),
           static_cast<unsigned>(m.dubbletter()), static_cast<unsigned>(m.sparrade()), static_cast<unsigned>(m.ogiltiga()));
  }
}

void tillBeteendet() {
  printf("Del 4: bud som blir händelser\n");
  beteende::Handelse h = beteende::KLAPP;
  kolla(bud::tillBeteende(Sort::fraga, &h) && h == beteende::FRAGA, "fraga blev inte FRAGA");
  kolla(bud::tillBeteende(Sort::svar, &h) && h == beteende::SVAR, "svar blev inte SVAR");
  kolla(bud::tillBeteende(Sort::klart, &h) && h == beteende::KLART, "klart blev inte KLART");
  kolla(bud::tillBeteende(Sort::bra, &h) && h == beteende::BRA, "bra blev inte BRA");
  kolla(bud::tillBeteende(Sort::illa, &h) && h == beteende::ILLA, "illa blev inte ILLA");
  h = beteende::KLAPP;
  kolla(!bud::tillBeteende(Sort::slack, &h) && !bud::tillBeteende(Sort::tand, &h) && !bud::tillBeteende(Sort::ingen, &h) &&
            h == beteende::KLAPP,
        "slack, tand eller ingen blev en händelse i beteendet");
  kolla(bud::tillBeteende(Sort::klart, nullptr), "tillBeteende tål inte nullptr");
}

}  // namespace

int main(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "--tolka") == 0) {
    uint8_t d[256];
    size_t n = fread(d, 1, sizeof(d), stdin);
    bool harNr = false;
    uint16_t nr = 0;
    Sort s = bud::tolka(d, static_cast<int>(n), &harNr, &nr);
    if (s == Sort::ingen) printf("ingen\n");
    else if (harNr) printf("%s %u\n", bud::ord(s), static_cast<unsigned>(nr));
    else printf("%s\n", bud::ord(s));
    return 0;
  }
  kanda();
  slumpade();
  mottagaren();
  tillBeteendet();
  if (fel == 0) printf("\nbud: alla prov godkända, %ld kontroller.\n", kontroller);
  else printf("\nbud: %d FEL av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
