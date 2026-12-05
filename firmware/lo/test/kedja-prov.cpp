// Prov av hela kedjan: konstgjorda sensor- och pekförlopp in i sinnen,
// händelserna in i beteendet och uttrycket ut.
//
// Allt går genom samma kod som på kortet: uppfattning, sinnen,
// sensorlasning, koppling, beteende och ansikte, i den takt och med de
// ojämna tidssteg som slingan i main.cpp har (varld.h). Sensorn läses
// byte för byte, så halvlästa värden förekommer. Huvudet går som i main.cpp
// (huvud, rorelse och servo), och sensorn får flaggan i B15 när servona rör
// sig.
//
// Bygg och kör: make kedja (i den här mappen).

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "servo.h"
#include "varld.h"

using namespace varld;

namespace {

// Vad ansiktet visade, bild för bild.
struct Bild {
  double sek;
  std::string visat;   // beteende::visatNamn, eller "Förvånad hopp" när Lo hoppar till
  beteende::Uttryck uttryck;
};

struct Logg {
  std::vector<Bild> bilder;
  float oroMax = 0, humorMin = 0, humorMax = 0, nyfikenMax = 0;
  long liggande = 0, pulsLiggande = 0, medPuls = 0;   // bilder: Lo ligger, puls medan Lo ligger, puls alls

  void folj(Sim &s) {
    s.vidBild = [this](Sim &sim, float t) {
      beteende::Uttryck u = koppling::uttryck();
      std::string v = ansikte::hoppar(t) ? "Förvånad hopp" : beteende::visatNamn(u);
      bilder.push_back({sim.sek(), v, u});
      const beteende::Tillstand &b = beteende::tillstand();
      if (b.oro > oroMax) oroMax = b.oro;
      if (b.humor < humorMin) humorMin = b.humor;
      if (b.humor > humorMax) humorMax = b.humor;
      if (b.nyfiken > nyfikenMax) nyfikenMax = b.nyfiken;
      bool puls = servo::lage(servo::VRID).steg != 0 || servo::lage(servo::LUT).steg != 0;
      if (puls) ++medPuls;
      if (b.valt) {
        ++liggande;
        if (puls || huvud::ror()) ++pulsLiggande;
      }
    };
  }

  // Visades uttrycket någon gång mellan fran och till sekunder?
  bool sag(const char *visat, double fran, double till = 1e9) const {
    for (const Bild &b : bilder)
      if (b.sek >= fran && b.sek <= till && b.visat == visat) return true;
    return false;
  }

  // Uttrycken i ordning, utan upprepningar, för utskriften.
  std::string forlopp(double fran = 0) const {
    std::string s, forra;
    for (const Bild &b : bilder) {
      if (b.sek < fran || b.visat == forra) continue;
      char t[64];
      snprintf(t, sizeof(t), "%s%.1f %s", s.empty() ? "" : ", ", b.sek, b.visat.c_str());
      s += t;
      forra = b.visat;
    }
    return s;
  }
};

double tidFor(const Sim &s, const char *namn, int nr = 0) {
  int n = 0;
  for (const Handelse &h : s.fick)
    if (h.namn == namn && n++ == nr) return h.sek;
  return -1;
}

struct Prov {
  const char *namn;
  std::vector<std::string> vantat;
  std::function<void(Sim &, Logg &, std::vector<std::string> &fel)> kor;
};

std::vector<Prov> allaProv() {
  std::vector<Prov> p;

  p.push_back({"skakning ger Svettas", {"Lyft", "Skaka", "Ställ ner"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 s.vantaPaStilla();
                 s.hissa(0.25f, 0.3f);
                 s.baras(0.6f, 5.0f, 0.8f);
                 s.skakas(1.5f, 1.5f, 5.0f, 9.0f);
                 s.baras(1.0f, 5.0f, 1.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.vila(5.0f);
                 double t = tidFor(s, "Skaka");
                 if (t < 0 || !l.sag("Svettas", t, t + 1.5)) fel.push_back("Svettas syntes inte inom 1,5 s efter skakningen");
               }});

  p.push_back({"vält ger Förvånad, och ledsen efter upp", {"Välter", "Res upp"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 if (huvud::lage() != huvud::Lage::gar) fel.push_back("servona hade inte startat före välten");
                 s.vrida(SIDAXEL, 90.0f, 0.4f);
                 s.stot(UPP, 0.5f, 30.0f, 0.04f, 0.2f, 20.0f);
                 s.vila(3.0f);
                 bool forvanad = koppling::uttryck() == beteende::FORVANAD && beteende::tillstand().valt;
                 if (!forvanad) fel.push_back("Lo såg inte förvånad ut medan den låg");
                 s.vrida(SIDAXEL, -90.0f, 1.0f, 0.02f);
                 s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 s.vila(4.0f);
                 double upp = tidFor(s, "Res upp");
                 if (upp < 0 || !(l.sag("Ledsen", upp, upp + 2.0) || l.sag("Gråter", upp, upp + 2.0)))
                   fel.push_back("Lo blev inte ledsen inom 2 s efter att den rests upp");
                 if (l.liggande < 30 || l.pulsLiggande != 0) fel.push_back("servona hade puls eller rörde sig medan Lo låg");
               }});

  // Provat på kortet 2026-12-05: Lo lyfts och läggs på sidan. Sinnena skickar
  // ingen Ställ ner när Lo välter i luften, så vältet ska avsluta lyftet.
  p.push_back({"lyft och vält i luften: ledsen efter upp, oron lägger sig", {"Lyft", "Välter", "Res upp"},
               [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 s.vantaPaStilla();
                 s.hissa(0.25f, 0.3f);
                 s.baras(1.5f);
                 s.vrida(SIDAXEL, 90.0f, 0.6f, 0.02f);
                 s.stot(UPP, 0.3f, 25.0f, 0.03f, 0.2f, 10.0f);
                 s.vila(3.0f);
                 s.vrida(SIDAXEL, -90.0f, 1.0f, 0.02f);
                 s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 s.vila(15.0f);
                 double upp = tidFor(s, "Res upp");
                 if (upp < 0 || !(l.sag("Ledsen", upp, upp + 2.0) || l.sag("Gråter", upp, upp + 2.0)))
                   fel.push_back("Lo blev inte ledsen inom 2 s efter att den rests upp");
                 if (upp >= 0 && l.sag("Svettas", upp + 1.0)) fel.push_back("Lo svettades efter att den rests upp");
                 if (beteende::tillstand().lyft) fel.push_back("beteendet räknar fortfarande Lo som lyft");
                 if (beteende::tillstand().oro > 0.3f) fel.push_back("oron hade inte lagt sig 15 s efter att Lo rests upp");
               }});

  p.push_back({"lyft och ner: orolig i luften, lugn efteråt", {"Lyft", "Ställ ner"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 s.vantaPaStilla();
                 s.hissa(0.25f, 0.3f);
                 s.baras(4.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 s.vila(15.0f);
                 double lyft = tidFor(s, "Lyft"), ner = tidFor(s, "Ställ ner");
                 if (lyft < 0 || !(l.sag("Svettas", lyft, ner) || l.sag("Orolig", lyft, ner)))
                   fel.push_back("Lo blev inte orolig medan den var i luften");
                 if (beteende::tillstand().oro > 0.3f) fel.push_back("oron hade inte lagt sig 15 s efter att Lo ställts ner");
               }});

  p.push_back({"knack i bordet ger knuff och Lo hoppar till", {"Knuff"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 s.vantaPaStilla();
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(2.0f);
                 double t = tidFor(s, "Knuff");
                 if (t < 0 || !l.sag("Förvånad hopp", t, t + 0.5)) fel.push_back("Lo hoppade inte till efter knuffen");
               }});

  p.push_back({"knack medan huvudet rör sig ger ingen knuff (B15)", {}, [](Sim &s, Logg &, std::vector<std::string> &fel) {
                 s.borja();
                 // Blicken hoppar av sig själv, och huvudet följer den då och då. Vänta på en rörelse.
                 float vantat = 0.0f;
                 while (!huvud::ror() && vantat < 60.0f) {
                   s.vila(0.02f);
                   vantat += 0.02f;
                 }
                 if (!huvud::ror()) fel.push_back("huvudet rörde sig inte på en minut");
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(2.0f);
               }});

  p.push_back({"tre snabba petningar", {"Peta", "Peta", "Peta"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 for (int i = 0; i < 3; ++i) {
                   s.petning(180.0f + 20.0f * i, 220.0f);
                   s.vila(0.4f);
                 }
                 s.vila(1.0f);
                 if (!l.sag("Nyfiken", tidFor(s, "Peta"))) fel.push_back("Lo blev inte nyfiken av petningarna");
               }});

  p.push_back({"långt drag fram och tillbaka ger klapp", {"Klapp", "Klapp", "Klapp", "Klapp"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.borja();
                 // 900 bildpunkter fram och tillbaka mellan x = 80 och 330, 300 bildpunkter per sekund.
                 s.fingerSom([](float tau, bool &nere, float &x, float &y) {
                   float vag = 300.0f * tau;
                   float k = std::fmod(vag, 500.0f);
                   x = k < 250.0f ? 80.0f + k : 580.0f - k;
                   y = 220.0f;
                   nere = vag < 900.0f;
                 });
                 s.vila(3.2f);
                 s.finger(false, 0, 0);
                 s.vila(1.0f);
                 if (!l.sag("Glad", tidFor(s, "Klapp"))) fel.push_back("Lo blev inte glad av klapparna");
               }});

  p.push_back({"stilla i fem minuter: inga händelser, Lo somnar", {}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.vila(300.0f);
                 if (koppling::uttryck() != beteende::SOVER) fel.push_back("Lo sov inte efter fem minuter");
                 if (l.oroMax > 0.0f || l.humorMin < 0.0f || l.humorMax > 0.0f || l.nyfikenMax > 0.0f)
                   fel.push_back("oro, humör eller nyfikenhet rörde sig utan händelser");
                 const sensorlasning::Matning &m = uppfattning::matning();
                 printf("      %lu läsningar, %lu omläsningar, %lu lagade värden\n", static_cast<unsigned long>(m.prov),
                        static_cast<unsigned long>(m.omlasningar), static_cast<unsigned long>(m.lagade));
               }});

  p.push_back({"petning som stöter till kortet ger ingen knuff", {"Peta"}, [](Sim &s, Logg &, std::vector<std::string> &) {
                 s.borja();
                 s.finger(true, 206, 206);
                 s.stot(SIDAXEL, 0.08f, 20.0f, 0.03f, 0.2f, 4.0f);
                 s.finger(false, 0, 0);
                 s.vila(2.0f);
               }});

  p.push_back({"utan sensor: petning fungerar, knack märks inte", {"Peta"}, [](Sim &s, Logg &, std::vector<std::string> &fel) {
                 s.sensorFinns = false;
                 s.borja();
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(1.0f);
                 s.petning(200.0f, 200.0f);
                 s.vila(1.0f);
                 if (s.lasningar != 0) fel.push_back("sensorn lästes fast den saknas");
               }});

  p.push_back({"sensorn slutar svara: sagt en gång, petning fungerar", {"Peta"}, [](Sim &s, Logg &, std::vector<std::string> &fel) {
                 s.borja();
                 s.sensorSvarar = false;
                 s.vila(5.0f);
                 s.petning(200.0f, 200.0f);
                 s.vila(1.0f);
                 if (s.tappadeRader != 1) fel.push_back("att sensorn är borta sades inte exakt en gång");
                 if (uppfattning::sensorFinns()) fel.push_back("sensorn räknas fortfarande som funnen");
               }});

  p.push_back({"micros() slår runt: knuff, lyft och ner som vanligt", {"Knuff", "Lyft", "Ställ ner"}, [](Sim &s, Logg &, std::vector<std::string> &) {
                 s.borja();   // micros() slår runt efter två sekunder, se main()
                 s.vila(2.0f);
                 s.vantaPaStilla();
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(2.0f);
                 s.vantaPaStilla();
                 s.hissa(0.25f, 0.3f);
                 s.baras(3.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.vila(3.0f);
               }});

  return p;
}

}  // namespace

int main(int argc, char **argv) {
  uint32_t grund = argc > 1 ? static_cast<uint32_t>(strtoul(argv[1], nullptr, 10)) : 1u;
  int godkanda = 0, totalt = 0;
  for (const Prov &p : allaProv()) {
    uint32_t fro = grund * 15485863u + static_cast<uint32_t>(totalt) * 7919u + 3u;
    uint32_t mikrosStart = strncmp(p.namn, "micros", 6) == 0 ? 0xFFFFFFFFu - 2000000u : 0u;
    Sim s(fro, Lasning::lo, mikrosStart, fro % 33333u);
    s.huvudPa = true;   // som på kortet
    Logg l;
    l.folj(s);
    std::vector<std::string> fel;
    p.kor(s, l, fel);
    bool ok = s.namnen() == p.vantat && fel.empty();
    ++totalt;
    if (ok) ++godkanda;
    printf("%s  %s\n", ok ? "ok  " : "FEL ", p.namn);
    printf("      väntat: %s\n", lista(p.vantat).c_str());
    if (s.namnen() != p.vantat) printf("      fick:   %s\n", lista(s.namnen()).c_str());
    std::string h;
    for (const Handelse &e : s.fick) {
      char t[64];
      snprintf(t, sizeof(t), "%s%.2f %s", h.empty() ? "" : ", ", e.sek, e.namn.c_str());
      h += t;
    }
    if (!h.empty()) printf("      händelser (s): %s\n", h.c_str());
    printf("      ansiktet (s): %s\n", l.forlopp(2.5).c_str());
    if (!l.bilder.empty())
      printf("      servona: puls i %.0f %% av bilderna, %s\n", 100.0 * l.medPuls / l.bilder.size(), huvud::namn(huvud::lage()));
    for (const std::string &f : fel) printf("      %s\n", f.c_str());
  }
  printf("\n%d av %d prov av kedjan godkända.\n", godkanda, totalt);
  return godkanda == totalt ? 0 : 1;
}
