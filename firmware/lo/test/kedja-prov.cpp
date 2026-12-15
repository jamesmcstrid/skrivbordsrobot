// Prov av hela kedjan: konstgjorda sensor- och pekförlopp in i sinnen,
// händelserna in i beteendet och uttrycket ut.
//
// Allt går genom samma kod som på kortet: uppfattning, sinnen,
// sensorlasning, koppling, beteende och ansikte, i den takt och med de
// ojämna tidssteg som slingan i main.cpp har (varld.h). Sensorn läses
// byte för byte, så halvlästa värden förekommer. Huvudet går som i main.cpp
// (huvud, rorelse och servo), och sensorn får flaggan i B15 när servona rör
// sig. Livet går också som i main.cpp (liv): bud utifrån, dygnet och minnet.
//
// Bygg och kör: make kedja (i den här mappen).

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "liv.h"
#include "servo.h"
#include "slackt.h"
#include "varld.h"

using namespace varld;

namespace {

// Vad ansiktet visade, bild för bild.
struct Bild {
  double sek;
  std::string visat;   // beteende::visatNamn, eller "Förvånad hopp" när Lo hoppar till
  beteende::Uttryck uttryck;
  float bx, by;        // vart blicken är på väg
};

struct Logg {
  std::vector<Bild> bilder;
  float oroMax = 0, humorMin = 0, humorMax = 0, nyfikenMax = 0;
  long liggande = 0, pulsLiggande = 0, medPuls = 0;   // bilder: Lo ligger, puls medan Lo ligger, puls alls

  void folj(Sim &s) {
    s.vidBild = [this](Sim &sim, float t) {
      beteende::Uttryck u = koppling::uttryck();
      std::string v = ansikte::hoppar(t) ? "Förvånad hopp" : beteende::visatNamn(u);
      float bx = 0, by = 0;
      ansikte::blickensMal(&bx, &by);
      bilder.push_back({sim.sek(), v, u, bx, by});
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

  // Hur många gånger blicken vändes mot den som sitter framför, (0, -3), mellan fran och till.
  int sagPaDig(double fran, double till = 1e9) const {
    int n = 0;
    bool forra = false;
    for (const Bild &b : bilder) {
      if (b.sek < fran || b.sek > till) continue;
      bool nu = b.bx == 0.0f && b.by == -3.0f;
      if (nu && !forra) ++n;
      forra = nu;
    }
    return n;
  }

  // Blickens mål längst åt vänster och höger mellan fran och till.
  void blickSidor(double fran, double till, float *vanster, float *hoger) const {
    *vanster = *hoger = 0.0f;
    for (const Bild &b : bilder) {
      if (b.sek < fran || b.sek > till) continue;
      if (b.bx < *vanster) *vanster = b.bx;
      if (b.bx > *hoger) *hoger = b.bx;
    }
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

  // Släckt läge (B39). Trycken är 0,08 s långa med 0,07 s emellan. sinnen
  // väntar 0,12 s på ett släpp, så de tre trycken som släcker Lo blir där en
  // enda beröring: en petning, som når beteendet när Lo redan är släckt.
  p.push_back({"trippeltryck släcker Lo och tänder Lo igen (B39)", {"Peta", "Knuff", "Peta"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 auto trippel = [&s]() {
                   for (int i = 0; i < 3; ++i) {
                     s.petning(200.0f, 210.0f, 0.08f);
                     s.vila(0.07f);
                   }
                 };
                 s.borja();
                 s.vantaPaStilla();
                 if (huvud::lage() != huvud::Lage::gar) fel.push_back("servona hade inte startat före trippeltrycket");
                 trippel();
                 s.vila(0.5f);
                 if (!slackt::ar() || s.slacktByten != 1) fel.push_back("Lo släcktes inte av tre snabba tryck");
                 if (huvud::lage() != huvud::Lage::sparrat) fel.push_back("servona var inte spärrade medan Lo var släckt");
                 long pulsFore = l.medPuls;
                 // Släckt: ett drag, en petning och ett knack i bordet. Fingret känns inte, knacket gör det.
                 s.fingerSom([](float tau, bool &nere, float &x, float &y) {
                   x = 80.0f + 300.0f * tau;
                   y = 220.0f;
                   nere = tau < 0.8f;
                 });
                 s.vila(1.0f);
                 s.finger(false, 0, 0);
                 s.vila(0.6f);
                 s.petning(200.0f, 200.0f);
                 s.vila(1.5f);
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(2.0f);
                 if (!slackt::ar()) fel.push_back("Lo tändes av ett drag, en petning eller ett knack");
                 if (l.medPuls != pulsFore) fel.push_back("servona fick puls medan Lo var släckt");
                 if (huvud::ror()) fel.push_back("huvudet rörde sig medan Lo var släckt");
                 trippel();
                 s.vila(0.5f);
                 if (slackt::ar() || s.slacktByten != 2) fel.push_back("Lo tändes inte av tre snabba tryck");
                 if (huvud::lage() != huvud::Lage::gar) fel.push_back("servona kom inte tillbaka när Lo tändes");
                 s.vila(1.0f);
                 s.petning(200.0f, 200.0f);
                 s.vila(1.0f);
                 if (slackt::ar() || s.slacktByten != 2) fel.push_back("en petning efteråt bytte läget");
               }});

  // ---- Livet: bud utifrån, dygnet och minnet (B40, B41) ----
  //
  // De två första förloppen är långa, sex och femton minuter, och Lo står
  // still hela tiden. De går utan rörelsesensor. Skälet: i den här världen
  // ligger en axel med flit på en gräns mellan två höga byte, och en
  // stillastående Lo får då en knuff av ett halvläst värde som lagningen
  // inte tar, ungefär en gång per tio timmar (mätt 2026-12-14, se README.md,
  // Gissat och okänt). Det hör till sensorlasning och provas inte här.

  p.push_back({"bud: någon väntar, Lo ser på dig tills du svarat (B40)", {}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.sensorFinns = false;   // långt förlopp utan rörelse, se ovan
                 s.borja();
                 s.bud("lo1 fraga 17");
                 s.bud("lo1 fraga 17");   // verktyg/bud.py skickar varje bud två gånger
                 s.vila(1.5f);
                 if (s.annat.size() != 1 || s.annat[0].namn != "Någon väntar (utifrån)") {
                   fel.push_back("budet gav inte exakt en händelse, Någon väntar (utifrån)");
                   return;
                 }
                 double kom = s.annat[0].sek;
                 if (!beteende::tillstand().vantar) fel.push_back("Lo väntar inte efter budet");
                 if (!l.sag("Nyfiken", kom, kom + 2.0)) fel.push_back("Lo blev inte nyfiken inom 2 s efter budet");
                 s.vila(30.0f);
                 int ganger = l.sagPaDig(kom, kom + 31.5);
                 if (ganger < 3) fel.push_back("Lo såg på dig " + std::to_string(ganger) + " gånger på en halv minut, väntat minst 3");
                 s.vila(180.0f);
                 if (koppling::uttryck() == beteende::SOVER || !beteende::tillstand().vantar)
                   fel.push_back("Lo somnade eller slutade vänta inom tre och en halv minut");
                 s.bud("lo1 svar 18");
                 s.vila(1.0f);
                 if (beteende::tillstand().vantar || s.annat.size() != 2 || s.annat[1].namn != "Svarat (utifrån)")
                   fel.push_back("Lo slutade inte vänta när svaret kom");
                 s.vila(180.0f);
                 if (koppling::uttryck() != beteende::SOVER) fel.push_back("Lo somnade inte tre minuter efter svaret");
                 printf("      Lo såg på dig %d gånger den första halva minuten\n", ganger);
               }});

  p.push_back({"morgon: dygnet väcker Lo, som ser på dig, ser sig om och somnar om (B41)", {}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 s.sensorFinns = false;   // långt förlopp utan rörelse, se ovan
                 s.klockaStart = 6.0 * 3600.0 + 40.0 * 60.0;   // 06.40: fem minuter kvar av natten
                 s.borja();
                 s.vila(120.0f);
                 if (koppling::uttryck() != beteende::SOVER) fel.push_back("Lo somnade inte inom två minuter på natten");
                 if (s.vackningar != 0) fel.push_back("dygnet väckte Lo på natten");
                 // Natten är slut 06.45, och den första väckningen kommer inom tio minuter efter det.
                 float gatt = 0.0f;
                 while (s.vackningar == 0 && gatt < 14.0f * 60.0f) {
                   s.vila(0.5f);
                   gatt += 0.5f;
                 }
                 if (s.vackningar != 1 || s.annat.empty() || s.annat.back().namn != "Vaknar till (dygnet)") {
                   fel.push_back("dygnet väckte inte Lo inom tio minuter efter nattens slut");
                   return;
                 }
                 double vack = s.annat.back().sek;
                 double klockan = (s.klockaStart + vack) / 3600.0;
                 if (klockan < 6.74 || klockan > 6.93) fel.push_back("väckningen kom inte mellan 06.45 och 06.55");
                 if (koppling::uttryck() == beteende::SOVER) fel.push_back("Lo sov direkt efter väckningen");
                 if (liv::scen() != liv::Scen::morgon) fel.push_back("scenen efter morgonens väckning var inte morgon");
                 s.vila(9.0f);
                 float vanster = 0, hoger = 0;
                 l.blickSidor(vack, vack + 9.0, &vanster, &hoger);
                 if (l.sagPaDig(vack, vack + 9.0) < 2) fel.push_back("Lo såg inte på dig två gånger i morgonscenen");
                 if (vanster > -13.0f || hoger < 13.0f) fel.push_back("Lo såg sig inte om åt båda håll i morgonscenen");
                 if (liv::scen() != liv::Scen::ingen) fel.push_back("scenen tog inte slut");
                 s.vila(100.0f);
                 if (koppling::uttryck() != beteende::SOVER) fel.push_back("Lo somnade inte om inom två minuter");
                 if (s.vackningar != 1) fel.push_back("dygnet väckte Lo igen inom två minuter");
                 printf("      väckt %02d.%02d, %.0f s efter nattens slut\n", static_cast<int>(klockan), static_cast<int>(klockan * 60.0) % 60,
                        (klockan - 6.75) * 3600.0);
               }});

  p.push_back({"bud släcker och tänder, men den som släckt själv bestämmer (B40)", {"Peta"}, [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 auto trippel = [&s]() {
                   for (int i = 0; i < 3; ++i) {
                     s.petning(200.0f, 210.0f, 0.08f);
                     s.vila(0.07f);
                   }
                 };
                 s.borja();
                 s.vantaPaStilla();
                 s.bud("lo1 slack 1");
                 s.bud("lo1 slack 1");
                 s.vila(0.5f);
                 if (!slackt::ar() || !slackt::avBud() || s.slacktBud != 1) fel.push_back("budet slack släckte inte Lo en gång");
                 if (huvud::lage() != huvud::Lage::sparrat) fel.push_back("servona var inte spärrade medan Lo var släckt av ett bud");
                 long pulsFore = l.medPuls;
                 s.vila(8.0f);
                 if (l.medPuls != pulsFore || huvud::ror()) fel.push_back("servona fick puls medan Lo var släckt av ett bud");
                 s.bud("lo1 tand 2");
                 s.vila(0.5f);
                 if (slackt::ar() || s.slacktBud != 2) fel.push_back("budet tand tände inte Lo");
                 if (huvud::lage() != huvud::Lage::gar) fel.push_back("servona kom inte tillbaka när budet tände Lo");
                 // Släckt för hand: ett bud tänder inte.
                 trippel();
                 s.vila(0.5f);
                 if (!slackt::ar() || slackt::avBud()) fel.push_back("trippeltrycket släckte inte Lo");
                 s.bud("lo1 tand 3");
                 s.bud("lo1 slack 4");
                 s.vila(0.5f);
                 if (!slackt::ar() || s.slacktBud != 2) fel.push_back("ett bud bytte läget på en Lo som var släckt för hand");
                 trippel();
                 s.vila(0.5f);
                 if (slackt::ar()) fel.push_back("trippeltrycket tände inte Lo");
                 if (!s.annat.empty()) fel.push_back("slack och tand gav händelser i beteendet");
               }});

  p.push_back({"minnet: en trygg Lo blir bara orolig av ett lyft, en skygg svettas (B41)", {"Lyft", "Ställ ner", "Lyft", "Ställ ner"},
               [](Sim &s, Logg &l, std::vector<std::string> &fel) {
                 auto lyft = [&s]() {
                   s.vantaPaStilla();
                   s.hissa(0.25f, 0.3f);
                   s.baras(4.0f);
                   s.hissa(-0.2f, 0.25f);
                   s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                   s.vila(15.0f);
                 };
                 s.borja();
                 liv::andraTrygghet(1.0f);
                 lyft();
                 double upp = tidFor(s, "Lyft"), ner = tidFor(s, "Ställ ner");
                 if (upp < 0 || ner < 0) return;
                 if (l.sag("Svettas", upp, ner)) fel.push_back("en trygg Lo svettades i luften");
                 if (!l.sag("Orolig", upp, ner)) fel.push_back("en trygg Lo blev inte orolig i luften");
                 liv::andraTrygghet(-2.0f);
                 lyft();
                 upp = tidFor(s, "Lyft", 1);
                 ner = tidFor(s, "Ställ ner", 1);
                 if (upp < 0 || ner < 0) return;
                 if (!l.sag("Svettas", upp, ner)) fel.push_back("en skygg Lo svettades inte i luften");
               }});

  p.push_back({"minnet: en skakning från sinnen sänker tryggheten, en tangent gör det inte (B41)", {"Lyft", "Skaka", "Ställ ner"},
               [](Sim &s, Logg &, std::vector<std::string> &fel) {
                 s.borja();
                 koppling::handelse(beteende::SKAKA, s.ansiktsTid());   // som tangenten 5
                 koppling::handelse(beteende::KLAPP, s.ansiktsTid());   // som tangenten 1
                 if (liv::minnet().trygghet() != 0.0f || liv::minnet().klappar() != 0) fel.push_back("tangenterna ändrade minnet");
                 if (s.annat.size() != 2 || s.annat[0].namn != "Skaka (tangent)") fel.push_back("tangenternas händelser räknades inte som tangent");
                 s.vila(20.0f);
                 s.vantaPaStilla();
                 s.hissa(0.25f, 0.3f);
                 s.baras(0.6f, 5.0f, 0.8f);
                 s.skakas(1.5f, 1.5f, 5.0f, 9.0f);
                 s.baras(1.0f, 5.0f, 1.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.vila(5.0f);
                 float vantat = liv::minnet().installningar().skaka;
                 if (std::fabs(liv::minnet().trygghet() - vantat) > 1e-4f)
                   fel.push_back("tryggheten efter skakningen var " + std::to_string(liv::minnet().trygghet()) + ", väntat " + std::to_string(vantat));
                 if (std::fabs(static_cast<float>(beteende::tillstand().trygg) - vantat) > 1e-4f) fel.push_back("tryggheten nådde inte beteendet");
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
    std::string a;
    for (const Handelse &e : s.annat) {
      char t[96];
      snprintf(t, sizeof(t), "%s%.2f %s", a.empty() ? "" : ", ", e.sek, e.namn.c_str());
      a += t;
    }
    if (!a.empty()) printf("      inte från sinnen (s): %s\n", a.c_str());
    printf("      ansiktet (s): %s\n", l.forlopp(2.5).c_str());
    if (!l.bilder.empty())
      printf("      servona: puls i %.0f %% av bilderna, %s\n", 100.0 * l.medPuls / l.bilder.size(), huvud::namn(huvud::lage()));
    for (const std::string &f : fel) printf("      %s\n", f.c_str());
  }
  printf("\n%d av %d prov av kedjan godkända.\n", godkanda, totalt);
  return godkanda == totalt ? 0 : 1;
}
