// Prov av minne på datorn: det Lo minns över tid (B41).
//
// Del 1: posten. Packas och tolkas, och varje ändrad bit upptäcks.
// Del 2: reglerna mot modellen. Hårdhänt knuff och tjat ska vara samma sak
//        här som i beteende.cpp.
// Del 3: tryggheten: klappar, skakningar, vält, glömskan och gränserna.
// Del 4: sparandet: hur ofta, efter omstart, trasig lagring, fel vid
//        skrivning, utan lagring och när millis slår runt.
// Del 5: dagarna.
// Del 6: ett år med vardag. Hur många skrivningar blir det?
//
// Bygg och kör: make minne (i den här mappen).

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <cmath>
#include <vector>

#include "../src/beteende.h"
#include "../src/minne.h"

using minne::Installningar;
using minne::Minne;
using minne::Post;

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

bool nara(float a, float b, float tol = 1e-4f) { return std::fabs(a - b) <= tol; }

uint32_t fro = 12345u;
uint32_t slumptal() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return fro;
}
float slump() { return static_cast<float>(slumptal() >> 8) * (1.0f / 16777216.0f); }

// Lagring i vanligt minne, som räknar och kan fås att gå sönder.
class Lada : public minne::Lagring {
 public:
  std::vector<uint8_t> data;
  int lasningar = 0, skrivningar = 0;
  bool trasig = false;   // skrivningar misslyckas

  int las(uint8_t *ut, int storlek) override {
    ++lasningar;
    int n = static_cast<int>(data.size()) < storlek ? static_cast<int>(data.size()) : storlek;
    if (n > 0) memcpy(ut, data.data(), static_cast<size_t>(n));
    return n;
  }
  bool skriv(const uint8_t *d, int langd) override {
    if (trasig) return false;
    ++skrivningar;
    data.assign(d, d + langd);
    return true;
  }
};

beteende::Tillstand lugn() {
  beteende::nollstall();
  return beteende::tillstand();
}

void posten() {
  printf("Del 1: posten\n");
  Post p;
  p.trygghet = 0.4321f;
  p.klappar = 123456789u;
  p.dagar = 4321;
  p.senasteDag = 2026348u;
  uint8_t d[minne::POST_LANGD];
  minne::packa(p, d);
  Post q;
  kolla(minne::tolka(d, minne::POST_LANGD, &q), "en packad post gick inte att tolka");
  kolla(nara(q.trygghet, p.trygghet, 6e-5f), "tryggheten kom tillbaka som %.5f, väntat %.5f", q.trygghet, p.trygghet);
  kolla(q.klappar == p.klappar && q.dagar == p.dagar && q.senasteDag == p.senasteDag, "räknarna kom inte tillbaka lika");
  kolla(minne::tolka(d, minne::POST_LANGD, nullptr), "tolka utan mål ska bara kontrollera");

  // Gränserna och avrundningen.
  for (float t : {-1.0f, -0.99995f, -0.5f, -0.00004f, 0.0f, 0.00004f, 0.00006f, 0.73f, 1.0f, 3.0f, -3.0f}) {
    Post a;
    a.trygghet = t;
    minne::packa(a, d);
    Post b;
    bool ok = minne::tolka(d, minne::POST_LANGD, &b);
    float vantat = t < -1.0f ? -1.0f : t > 1.0f ? 1.0f : t;
    kolla(ok && nara(b.trygghet, vantat, 5.1e-5f), "trygghet %.5f kom tillbaka som %.5f", t, b.trygghet);
  }

  // Varje ändrad bit ska upptäckas.
  minne::packa(p, d);
  int missade = 0;
  for (int i = 0; i < minne::POST_LANGD * 8; ++i) {
    uint8_t kopia[minne::POST_LANGD];
    memcpy(kopia, d, sizeof(kopia));
    kopia[i / 8] ^= static_cast<uint8_t>(1u << (i % 8));
    if (minne::tolka(kopia, minne::POST_LANGD, nullptr)) ++missade;
  }
  kolla(missade == 0, "%d ändrade bitar upptäcktes inte", missade);

  // Två byten som byter plats, fel längd, ingenting och skräp.
  int bytta = 0;
  for (int i = 0; i + 1 < minne::POST_LANGD; ++i) {
    if (d[i] == d[i + 1]) continue;
    uint8_t kopia[minne::POST_LANGD];
    memcpy(kopia, d, sizeof(kopia));
    kopia[i] = d[i + 1];
    kopia[i + 1] = d[i];
    if (minne::tolka(kopia, minne::POST_LANGD, nullptr)) ++bytta;
  }
  kolla(bytta == 0, "%d ombytta byte upptäcktes inte", bytta);
  kolla(!minne::tolka(d, minne::POST_LANGD - 1, nullptr), "en för kort post godkändes");
  kolla(!minne::tolka(d, minne::POST_LANGD + 1, nullptr), "en för lång post godkändes");
  kolla(!minne::tolka(d, 0, nullptr), "en tom post godkändes");
  kolla(!minne::tolka(nullptr, minne::POST_LANGD, nullptr), "ingen post alls godkändes");
  uint8_t nollor[minne::POST_LANGD] = {0};
  kolla(!minne::tolka(nollor, minne::POST_LANGD, nullptr), "sexton nollor godkändes");
  uint8_t ettor[minne::POST_LANGD];
  memset(ettor, 0xFF, sizeof(ettor));
  kolla(!minne::tolka(ettor, minne::POST_LANGD, nullptr), "ett raderat minne (bara ettor) godkändes");
  int skrap = 0;
  for (int n = 0; n < 200000; ++n) {
    uint8_t s[minne::POST_LANGD];
    for (uint8_t &b : s) b = static_cast<uint8_t>(slumptal() >> 11);
    if (n % 2 == 0) {   // rätt märke och version, så att kontrollsumman provas
      s[0] = d[0];
      s[1] = d[1];
    }
    if (minne::tolka(s, minne::POST_LANGD, nullptr)) ++skrap;
  }
  // Kontrollsumman är 16 bitar: av 100 000 poster med rätt märke väntas en eller två passera.
  kolla(skrap <= 8, "%d av 200 000 slumpade poster godkändes", skrap);
  printf("  %d av 200 000 slumpade poster godkändes (kontrollsumman är 16 bitar).\n", skrap);
}

void reglerna() {
  printf("Del 2: reglerna mot modellen\n");
  // Knuffar tätt: modellen säger Hårdhänt i texten precis när minnet räknar knuffen som hård.
  int harda = 0, mjuka = 0, tjatiga = 0, lugna = 0;
  for (int varv = 0; varv < 400; ++varv) {
    beteende::nollstall();
    beteende::sattTrygg(varv % 4 == 0 ? 0.0f : slump() * 2.0f - 1.0f);
    for (int steg = 0; steg < 60; ++steg) {
      beteende::tiden(slump() < 0.5f ? slump() * 2.0f : slump() * 25.0f);
      bool sov = beteende::tillstand().sover;
      if (slump() < 0.5f) {
        beteende::Svar r = beteende::handelse(beteende::KNUFF);
        bool hard = strncmp(r.text, "Hårdhänt", strlen("Hårdhänt")) == 0;
        kolla(Minne::hardKnuff(beteende::tillstand()) == hard, "knuff med tålamod %.3f efteråt: modellen säger %s, minnet %s",
              static_cast<double>(beteende::tillstand().talamod), hard ? "hårdhänt" : "inte hårdhänt",
              Minne::hardKnuff(beteende::tillstand()) ? "hårdhänt" : "inte");
        (hard ? harda : mjuka) += 1;
      } else {
        beteende::Svar r = beteende::handelse(beteende::PETA);
        bool slut = strncmp(r.text, "Tålamodet är slut", strlen("Tålamodet är slut")) == 0;
        // En sovande Lo får en annan text. Då provas bara talet.
        if (!sov)
          kolla(Minne::tjat(beteende::tillstand()) == slut, "petning med tålamod %.3f efteråt: modellen säger %s, minnet %s",
                static_cast<double>(beteende::tillstand().talamod), slut ? "slut" : "inte slut",
                Minne::tjat(beteende::tillstand()) ? "tjat" : "inte");
        (Minne::tjat(beteende::tillstand()) ? tjatiga : lugna) += 1;
      }
    }
  }
  kolla(harda > 500 && mjuka > 500 && tjatiga > 500 && lugna > 500, "provet täckte inte alla fall: %d hårda, %d mjuka, %d tjat, %d lugna",
        harda, mjuka, tjatiga, lugna);
  printf("  %d hårda och %d mjuka knuffar, %d petningar som var tjat och %d som inte var det.\n", harda, mjuka, tjatiga, lugna);

  // En ensam knuff och en ensam petning ändrar ingenting i minnet.
  Minne m;
  m.start(nullptr, 0);
  beteende::nollstall();
  beteende::handelse(beteende::KNUFF);
  m.handelse(beteende::KNUFF, beteende::tillstand());
  beteende::nollstall();
  beteende::handelse(beteende::PETA);
  m.handelse(beteende::PETA, beteende::tillstand());
  kolla(m.trygghet() == 0.0f, "en ensam knuff och en ensam petning ändrade tryggheten till %.4f", m.trygghet());

  // Tre knuffar tätt: den tredje är hårdhänt (tålamod 1, 0,7, 0,4).
  beteende::nollstall();
  for (int i = 0; i < 3; ++i) {
    beteende::handelse(beteende::KNUFF);
    m.handelse(beteende::KNUFF, beteende::tillstand());
    kolla((m.trygghet() < 0.0f) == (i == 2), "efter knuff %d var tryggheten %.4f", i + 1, m.trygghet());
  }
  kolla(nara(m.trygghet(), m.installningar().hard), "en hårdhänt knuff gav %.4f, väntat %.4f", m.trygghet(), m.installningar().hard);

  // Petningar tätt: den fjärde tar slut på tålamodet (0,78, 0,56, 0,34, 0,12).
  m.start(nullptr, 0);
  beteende::nollstall();
  for (int i = 0; i < 5; ++i) {
    beteende::handelse(beteende::PETA);
    m.handelse(beteende::PETA, beteende::tillstand());
    kolla((m.trygghet() < 0.0f) == (i >= 3), "efter petning %d var tryggheten %.4f", i + 1, m.trygghet());
  }
  kolla(nara(m.trygghet(), 2.0f * m.installningar().tjat), "fem petningar tätt gav %.4f, väntat %.4f", m.trygghet(),
        2.0f * m.installningar().tjat);

  // Händelser som inte hör hit ändrar ingenting.
  m.start(nullptr, 0);
  for (int h = 0; h < beteende::ANTAL_HANDELSER; ++h) {
    if (h == beteende::KLAPP || h == beteende::PETA || h == beteende::KNUFF || h == beteende::SKAKA || h == beteende::VALT) continue;
    beteende::nollstall();
    beteende::handelse(static_cast<beteende::Handelse>(h));
    m.handelse(static_cast<beteende::Handelse>(h), beteende::tillstand());
    kolla(m.trygghet() == 0.0f && m.klappar() == 0, "%s ändrade minnet", beteende::namn(static_cast<beteende::Handelse>(h)));
  }
}

void tryggheten() {
  printf("Del 3: tryggheten\n");
  Installningar s;
  beteende::Tillstand t = lugn();

  // Klappar med vila emellan räknas alla. Ett drag över skärmen, flera klappar tätt, räknas som en.
  Minne m;
  m.start(nullptr, 0);
  for (int i = 0; i < 10; ++i) {
    m.handelse(beteende::KLAPP, t);
    for (int b = 0; b < 360 * 30; ++b) m.bild(1.0f / 30.0f, 0, 0);   // sex minuter
  }
  kolla(nara(m.trygghet(), 10 * s.klapp, 2e-4f), "tio klappar med sex minuter emellan gav %.4f, väntat %.4f", m.trygghet(), 10 * s.klapp);
  kolla(m.klappar() == 10, "räknaren visade %u klappar, väntat 10", static_cast<unsigned>(m.klappar()));

  m.start(nullptr, 0);
  for (int i = 0; i < 10; ++i) {
    m.handelse(beteende::KLAPP, t);
    for (int b = 0; b < 30; ++b) m.bild(1.0f / 30.0f, 0, 0);   // 1 s
  }
  kolla(nara(m.trygghet(), s.klapp), "tio klappar på tio sekunder gav %.4f, väntat %.4f", m.trygghet(), s.klapp);
  kolla(m.klappar() == 10, "räknaren visade %u klappar, väntat 10: alla räknas där", static_cast<unsigned>(m.klappar()));

  // Det går inte att klappa upp tryggheten fort: en timme med en klapp i sekunden.
  m.start(nullptr, 0);
  for (int sek = 0; sek < 3600; ++sek) {
    m.handelse(beteende::KLAPP, t);
    for (int b = 0; b < 30; ++b) m.bild(1.0f / 30.0f, 0, 0);
  }
  float perTimme = m.trygghet();
  kolla(perTimme > 0.0f && perTimme <= (3600.0f / s.klappVila + 1.0f) * s.klapp, "en timme med klappar gav %.3f", perTimme);
  kolla(perTimme < 0.1f, "en timme med klappar gav %.3f: det ska ta veckor att bli trygg, inte en kväll", perTimme);
  printf("  En klapp i sekunden i en timme ger %.3f: %d klappar räknas, en per %d sekunder.\n", perTimme,
         static_cast<int>(perTimme / s.klapp + 0.5f), static_cast<int>(s.klappVila));

  // Skakning och vält.
  m.start(nullptr, 0);
  m.handelse(beteende::SKAKA, t);
  kolla(nara(m.trygghet(), s.skaka), "en skakning gav %.4f", m.trygghet());
  m.handelse(beteende::VALT, t);
  kolla(nara(m.trygghet(), s.skaka + s.valt), "skakning och vält gav %.4f", m.trygghet());
  kolla(-s.skaka > 5.0f * s.klapp, "en skakning ska kosta mer än fem klappar ger");

  // Gränserna.
  m.start(nullptr, 0);
  for (int i = 0; i < 100; ++i) m.handelse(beteende::SKAKA, t);
  kolla(m.trygghet() == -1.0f, "hundra skakningar gav %.4f, väntat -1", m.trygghet());
  m.sattTrygghet(5.0f);
  kolla(m.trygghet() == 1.0f, "sattTrygghet(5) gav %.4f", m.trygghet());
  m.sattTrygghet(-5.0f);
  kolla(m.trygghet() == -1.0f, "sattTrygghet(-5) gav %.4f", m.trygghet());
  m.sattTrygghet(1.0f);
  for (int i = 0; i < 50; ++i) {
    m.handelse(beteende::KLAPP, t);
    m.bild(s.klappVila + 1.0f, 0, 0);
  }
  kolla(m.trygghet() <= 1.0f, "tryggheten gick över 1: %.4f", m.trygghet());

  // Glömskan: efter glomska sekunder är två tredjedelar borta. Stegen i bilder om 33 ms.
  for (float start : {0.8f, -0.6f}) {
    m.start(nullptr, 0);
    m.sattTrygghet(start);
    // Ett dygn i riktiga bilder, resten i steg om 10 s för att provet ska gå fort.
    for (long b = 0; b < 86400L * 30; ++b) m.bild(1.0f / 30.0f, 0, 0);
    float efterDygn = m.trygghet();
    kolla(nara(efterDygn, start * std::exp(-86400.0f / s.glomska), 2e-3f), "efter ett dygn: %.4f, väntat %.4f", efterDygn,
          start * std::exp(-86400.0f / s.glomska));
    for (long sek = 86400; sek < static_cast<long>(s.glomska); sek += 10) m.bild(10.0f, 0, 0);
    kolla(nara(m.trygghet(), start * std::exp(-1.0f), 5e-3f), "från %.1f efter %d dygn: %.4f, väntat %.4f", start,
          static_cast<int>(s.glomska / 86400.0f), m.trygghet(), start * std::exp(-1.0f));
    kolla(std::fabs(m.trygghet()) < std::fabs(start) && m.trygghet() * start > 0.0f, "glömskan gick åt fel håll");
  }
  printf("  Från 0,8 är tryggheten %.2f efter %d dygn utan klappar.\n", 0.8f * std::exp(-1.0f), static_cast<int>(s.glomska / 86400.0f));

  // Negativ tid och ingen tid alls gör ingenting.
  m.start(nullptr, 0);
  m.sattTrygghet(0.5f);
  m.bild(-10.0f, 0, 0);
  m.bild(0.0f, 0, 0);
  kolla(m.trygghet() == 0.5f, "negativ tid ändrade tryggheten");
}

void sparandet() {
  printf("Del 4: sparandet\n");
  Installningar s;
  beteende::Tillstand t = lugn();
  const float DT = 1.0f / 30.0f;
  uint32_t skrevVid = 0;      // när den senaste skrivningen kom
  uint32_t tatast = 0xFFFFFFFFu;   // kortaste tiden mellan två skrivningar
  bool harSkrivit = false;
  auto ga = [&](Minne &m, uint32_t &nu, float sek, uint32_t dag = 0) {
    int skrev = 0;
    for (long b = 0; b < static_cast<long>(sek * 30.0f); ++b) {
      nu += b % 3 == 0 ? 34 : 33;   // 100 ms på tre bilder
      if (!m.bild(DT, dag, nu)) continue;
      ++skrev;
      if (harSkrivit && nu - skrevVid < tatast) tatast = nu - skrevVid;
      skrevVid = nu;
      harSkrivit = true;
    }
    return skrev;
  };

  // Ingenting hänt: ingenting skrivs, hur länge det än går.
  {
    Lada l;
    Minne m;
    uint32_t nu = 1000;
    kolla(!m.start(&l, nu), "en tom lagring gav en post");
    kolla(!m.fannsPost() && m.trygghet() == 0.0f && m.klappar() == 0 && m.dagar() == 0, "Lo började inte från noll");
    ga(m, nu, 3600.0f);
    kolla(l.skrivningar == 0, "%d skrivningar utan att något hänt", l.skrivningar);
    kolla(l.lasningar == 1, "lagringen lästes %d gånger, väntat 1", l.lasningar);
  }

  // En klapp: skrivs, men först när tio minuter har gått sedan starten.
  {
    Lada l;
    Minne m;
    uint32_t nu = 5000;
    m.start(&l, nu);
    m.handelse(beteende::KLAPP, t);
    int tidigt = ga(m, nu, 9.5f * 60.0f);
    kolla(tidigt == 0 && l.skrivningar == 0, "posten skrevs före tio minuter");
    int sedan = ga(m, nu, 60.0f);
    kolla(sedan == 1 && l.skrivningar == 1, "posten skrevs %d gånger, väntat 1", l.skrivningar);
    kolla(static_cast<int>(l.data.size()) == minne::POST_LANGD, "posten är %d byte", static_cast<int>(l.data.size()));
    ga(m, nu, 3600.0f);
    kolla(l.skrivningar == 1, "posten skrevs igen utan ny ändring (%d)", l.skrivningar);

    // Efter omstart finns tryggheten och räknaren kvar.
    Minne m2;
    kolla(m2.start(&l, 77), "posten gick inte att läsa efter omstart");
    kolla(m2.fannsPost() && nara(m2.trygghet(), s.klapp, 6e-5f) && m2.klappar() == 1, "efter omstart: trygghet %.4f, klappar %u",
          m2.trygghet(), static_cast<unsigned>(m2.klappar()));
  }

  // Många klappar: högst en skrivning per tio minuter.
  {
    Lada l;
    Minne m;
    uint32_t nu = 0;
    m.start(&l, nu);
    harSkrivit = false;
    tatast = 0xFFFFFFFFu;
    for (int sek = 0; sek < 4 * 3600; ++sek) {
      if (sek % 25 == 0) m.handelse(beteende::KLAPP, t);
      ga(m, nu, 1.0f);
    }
    kolla(tatast >= s.sparaMellanMs, "två skrivningar kom med %u ms emellan, minst %u väntat", static_cast<unsigned>(tatast),
          static_cast<unsigned>(s.sparaMellanMs));
    kolla(l.skrivningar >= 20 && l.skrivningar <= 24, "%d skrivningar på fyra timmar med klappar, väntat högst 24", l.skrivningar);
  }

  // Glömskan ensam ger inte en skrivning var tionde minut: den sparas först
  // när den har ändrat tryggheten med sparaSteg.
  {
    Lada l;
    Minne m;
    uint32_t nu = 0;
    m.start(&l, nu);
    m.sattTrygghet(0.5f);
    ga(m, nu, 700.0f);
    kolla(l.skrivningar == 1, "sattTrygghet sparades inte");
    ga(m, nu, 6.0f * 3600.0f);
    kolla(l.skrivningar == 1, "glömskan gav %d skrivningar på sex timmar", l.skrivningar - 1);
    kolla(m.trygghet() < 0.5f, "glömskan gick inte");
    // spara() skriver ändå, till exempel före en omstart.
    kolla(m.spara(nu) && l.skrivningar == 2, "spara() skrev inte en liten ändring");
    kolla(!m.spara(nu) && l.skrivningar == 2, "spara() skrev utan ändring");
    // Från 0,5 tar det drygt två dygn för glömskan att nå sparaSteg.
    float fore = m.trygghet();
    int skrev = 0;
    long sek = 0;
    for (; sek < 5L * 86400 && skrev == 0; sek += 10) {
      nu += 10000;
      if (m.bild(10.0f, 0, nu)) ++skrev;
    }
    kolla(skrev == 1 && fore - m.trygghet() >= s.sparaSteg && fore - m.trygghet() < s.sparaSteg * 1.05f,
          "glömskan sparades efter en ändring på %.4f, väntat %.3f", fore - m.trygghet(), s.sparaSteg);
    printf("  Glömskan ensam sparas efter %.1f dygn från 0,5.\n", sek / 86400.0);
  }

  // Klappar som inte räknas i tryggheten: räknaren sparas var femte.
  {
    Lada l;
    Minne m;
    uint32_t nu = 0;
    m.start(&l, nu);
    m.handelse(beteende::KLAPP, t);
    ga(m, nu, 700.0f);
    kolla(l.skrivningar == 1, "den första klappen sparades inte");
    for (int i = 0; i < 4; ++i) m.handelse(beteende::KLAPP, t);   // inom klappVila: bara räknaren
    ga(m, nu, 100.0f);
    for (int i = 0; i < 4; ++i) m.handelse(beteende::KLAPP, t);
    ga(m, nu, 700.0f);
    Minne m2;
    m2.start(&l, 0);
    kolla(l.skrivningar == 2 && m2.klappar() == 9, "räknaren sparades inte: %d skrivningar, %u klappar", l.skrivningar,
          static_cast<unsigned>(m2.klappar()));
  }

  // Trasig lagring vid start: skräp, för kort, fel version.
  for (int fall = 0; fall < 4; ++fall) {
    Lada l;
    Post p;
    p.trygghet = 0.7f;
    p.klappar = 99;
    uint8_t d[minne::POST_LANGD];
    minne::packa(p, d);
    l.data.assign(d, d + minne::POST_LANGD);
    if (fall == 0) l.data[5] ^= 0x10;
    if (fall == 1) l.data.resize(9);
    if (fall == 2) l.data[1] = 2;        // en version som inte finns än
    if (fall == 3) l.data.assign(40, 0xAB);
    Minne m;
    uint32_t nu = 0;
    kolla(!m.start(&l, nu), "fall %d: en trasig post godkändes", fall);
    kolla(m.trygghet() == 0.0f && m.klappar() == 0, "fall %d: Lo började inte från noll", fall);
    m.handelse(beteende::KLAPP, t);
    ga(m, nu, 700.0f);
    Minne m2;
    kolla(l.skrivningar == 1 && m2.start(&l, 0) && m2.klappar() == 1, "fall %d: en ny giltig post skrevs inte över den trasiga", fall);
  }

  // Skrivningen misslyckas: felet syns, och nästa försök kommer först efter tio minuter.
  {
    Lada l;
    l.trasig = true;
    Minne m;
    uint32_t nu = 0;
    m.start(&l, nu);
    m.handelse(beteende::SKAKA, t);
    ga(m, nu, 601.0f);
    kolla(m.lagringsfel() && m.skrivningar() == 0, "felet vid skrivning syntes inte");
    l.trasig = false;
    int strax = ga(m, nu, 500.0f);
    kolla(strax == 0, "ett nytt försök kom före tio minuter");
    int sedan = ga(m, nu, 200.0f);
    kolla(sedan == 1 && !m.lagringsfel() && m.skrivningar() == 1, "posten skrevs inte när lagringen fungerade igen");
    kolla(nara(m.trygghet(), s.skaka, 2e-3f), "tryggheten ändrades av felet: %.4f", m.trygghet());
  }

  // Utan lagring: allt går, ingenting sparas.
  {
    Minne m;
    uint32_t nu = 0;
    kolla(!m.start(nullptr, nu), "utan lagring fanns en post");
    m.handelse(beteende::KLAPP, t);
    int skrev = ga(m, nu, 1300.0f);
    kolla(skrev == 0 && m.skrivningar() == 0 && !m.lagringsfel(), "utan lagring: %d skrivningar", skrev);
    kolla(!m.spara(nu), "spara() utan lagring svarade ja");
    kolla(nara(m.trygghet(), s.klapp, 1e-3f), "utan lagring gick tryggheten inte att ändra");
  }

  // millis slår runt efter 49 dygn.
  {
    Lada l;
    Minne m;
    uint32_t nu = 0xFFFFFFFFu - 5u * 60u * 1000u;   // fem minuter före
    m.start(&l, nu);
    m.handelse(beteende::KLAPP, t);
    ga(m, nu, 9.5f * 60.0f);
    kolla(l.skrivningar == 0, "skrevs för tidigt när millis slog runt");
    ga(m, nu, 60.0f);
    kolla(l.skrivningar == 1, "skrevs inte efter att millis slagit runt (%d)", l.skrivningar);
    // Den första skrivningen kom en halv minut in i den förra minuten.
    m.handelse(beteende::SKAKA, t);
    ga(m, nu, 9.0f * 60.0f);
    kolla(l.skrivningar == 1, "andra skrivningen kom för tidigt efter varvet");
    ga(m, nu, 60.0f);
    kolla(l.skrivningar == 2, "andra skrivningen kom inte efter varvet");
    kolla(nu < 0x80000000u, "provet nådde aldrig förbi varvet");
  }
}

void dagarna() {
  printf("Del 5: dagarna\n");
  Lada l;
  Minne m;
  uint32_t nu = 0;
  m.start(&l, nu);
  auto ga = [&](float sek, uint32_t dag) {
    for (long b = 0; b < static_cast<long>(sek); ++b) {
      nu += 1000;
      m.bild(1.0f, dag, nu);
    }
  };
  ga(3600.0f, 0);
  kolla(m.dagar() == 0 && l.skrivningar == 0, "utan klocka räknades %u dagar", static_cast<unsigned>(m.dagar()));
  ga(3600.0f, 2026348u);
  kolla(m.dagar() == 1, "första dagen: %u", static_cast<unsigned>(m.dagar()));
  kolla(l.skrivningar == 1, "den nya dagen sparades inte");
  ga(3600.0f, 0);   // klockan försvinner en stund
  ga(3600.0f, 2026348u);
  kolla(m.dagar() == 1, "samma dag räknades två gånger: %u", static_cast<unsigned>(m.dagar()));
  ga(3600.0f, 2026349u);
  kolla(m.dagar() == 2, "andra dagen: %u", static_cast<unsigned>(m.dagar()));

  // Omstart samma dag räknar inte dagen igen. En vecka avstängd räknas som en dag.
  Minne m2;
  m2.start(&l, 0);
  nu = 0;
  for (int b = 0; b < 700; ++b) {
    nu += 1000;
    m2.bild(1.0f, 2026349u, nu);
  }
  kolla(m2.dagar() == 2, "omstart samma dag: %u dagar", static_cast<unsigned>(m2.dagar()));
  for (int b = 0; b < 700; ++b) {
    nu += 1000;
    m2.bild(1.0f, 2026356u, nu);
  }
  kolla(m2.dagar() == 3, "efter en vecka avstängd: %u dagar, väntat 3", static_cast<unsigned>(m2.dagar()));

  // Räknarna stannar i taket i stället för att slå runt.
  Post p;
  p.dagar = 0xFFFF;
  p.klappar = 0xFFFFFFFFu;
  p.senasteDag = 5;
  uint8_t d[minne::POST_LANGD];
  minne::packa(p, d);
  l.data.assign(d, d + minne::POST_LANGD);
  Minne m3;
  m3.start(&l, 0);
  m3.bild(1.0f, 6, 1000);
  m3.handelse(beteende::KLAPP, lugn());
  kolla(m3.dagar() == 0xFFFF && m3.klappar() == 0xFFFFFFFFu, "räknarna slog runt");
}

void aret() {
  printf("Del 6: ett år med vardag\n");
  Lada l;
  Minne m;
  uint32_t nu = 0;
  m.start(&l, nu);
  beteende::Tillstand t = lugn();
  int mestPerDygn = 0;
  float hogst = 0.0f, efter30 = 0.0f;
  for (int dag = 0; dag < 365; ++dag) {
    int fore = l.skrivningar;
    bool hemma = dag % 7 < 5;   // fem dagar av sju
    for (int sek = 0; sek < 86400; sek += 2) {
      nu += 2000;
      // Åtta klappar utspridda över arbetsdagen, och en skakning var tjugonde dag.
      if (hemma && sek >= 8 * 3600 && sek < 16 * 3600 && sek % 3600 == 0) m.handelse(beteende::KLAPP, t);
      if (dag % 20 == 10 && sek == 12 * 3600) m.handelse(beteende::SKAKA, t);
      m.bild(2.0f, 2027000u + static_cast<uint32_t>(dag), nu);
    }
    if (l.skrivningar - fore > mestPerDygn) mestPerDygn = l.skrivningar - fore;
    if (m.trygghet() > hogst) hogst = m.trygghet();
    if (dag == 29) efter30 = m.trygghet();
    if (dag == 29 || dag == 89 || dag == 364)
      printf("  Dag %3d: trygghet %.2f, %u klappar, %d skrivningar hittills.\n", dag + 1, m.trygghet(),
             static_cast<unsigned>(m.klappar()), l.skrivningar);
  }
  kolla(m.dagar() == 365, "%u dagar räknade, väntat 365", static_cast<unsigned>(m.dagar()));
  kolla(m.klappar() == 8u * 261u, "%u klappar räknade, väntat %u", static_cast<unsigned>(m.klappar()), 8u * 261u);
  kolla(m.trygghet() > 0.5f && m.trygghet() <= 1.0f, "efter ett år med åtta klappar om dagen var tryggheten %.3f", m.trygghet());
  kolla(efter30 > 0.3f && efter30 < 0.8f, "efter 30 dagar var tryggheten %.3f: väntat ungefär halvvägs", efter30);
  kolla(mestPerDygn <= 10, "som mest %d skrivningar på ett dygn", mestPerDygn);
  kolla(l.skrivningar < 365 * 12, "%d skrivningar på ett år", l.skrivningar);
  printf("  %d skrivningar på ett år, som mest %d på ett dygn.\n", l.skrivningar, mestPerDygn);

  // Det som sparades sist är det som finns efter omstart, så när som på det sista som inte hunnit sparas.
  Minne m2;
  kolla(m2.start(&l, 0), "posten gick inte att läsa efter året");
  kolla(std::fabs(m2.trygghet() - m.trygghet()) <= m.installningar().sparaSteg + 1e-4f && m2.dagar() == m.dagar(), "efter omstart: trygghet %.3f mot %.3f",
        m2.trygghet(), m.trygghet());
}

}  // namespace

int main() {
  posten();
  reglerna();
  tryggheten();
  sparandet();
  dagarna();
  aret();
  if (fel == 0) {
    printf("minne: alla prov godkända, %ld kontroller.\n", kontroller);
    return 0;
  }
  printf("minne: %d FEL av %ld kontroller.\n", fel, kontroller);
  return 1;
}
