// Prov av liv på datorn: buden, dygnet, scenerna och minnet genom samma kod
// som på kortet (B40, B41).
//
// Slingan här är den lätta delen av main.cpp: ansiktets klocka, liv::bild och
// koppling::bild. Sinnena, huvudet och ritningen är inte med, så att hela
// dygn går att köra. Kedjan (kedja-prov.cpp) provar samma sak genom hela
// slingan, i kortare förlopp.
//
// Del 1: buden. Varje ord blir rätt händelse, en gång, och släcker och tänder.
// Del 2: dygnet. Väckningar på dagen, inga på natten, morgonen, och låtsad natt.
// Del 3: scenerna. Vilken scen som väljs, vad den gör, och att den avbryts.
// Del 4: minnet. Bara sinnen räknas, och tryggheten finns kvar efter omstart.
//
// Bygg och kör: make liv (i den här mappen).

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <cmath>
#include <string>
#include <vector>

#include "../src/ansikte.h"
#include "../src/beteende.h"
#include "../src/koppling.h"
#include "../src/liv.h"
#include "../src/slackt.h"

namespace {

int fel = 0;
long kontroller = 0;

void kolla(bool villkor, const char *format, ...) __attribute__((format(printf, 2, 3)));

void kolla(bool villkor, const char *format, ...) {
  ++kontroller;
  if (villkor) return;
  ++fel;
  if (fel > 25) return;
  va_list ap;
  va_start(ap, format);
  printf("  FEL: ");
  vprintf(format, ap);
  printf("\n");
  va_end(ap);
}

bool nara(float a, float b, float tol = 1e-3f) { return std::fabs(a - b) <= tol; }

// Lagring i vanligt minne.
class Lada : public minne::Lagring {
 public:
  std::vector<uint8_t> data;
  int skrivningar = 0;
  int las(uint8_t *ut, int storlek) override {
    int n = static_cast<int>(data.size()) < storlek ? static_cast<int>(data.size()) : storlek;
    if (n > 0) memcpy(ut, data.data(), static_cast<size_t>(n));
    return n;
  }
  bool skriv(const uint8_t *d, int langd) override {
    ++skrivningar;
    data.assign(d, d + langd);
    return true;
  }
};

struct Hande {
  beteende::Handelse h;
  std::string kalla;   // "utifrån", "dygnet" eller "tangent"
  double klocka;       // klockslaget i sekunder, eller -1
  bool sovFore;
};

// Den lätta slingan.
struct Varld {
  float t = 0.0f;          // ansiktets klocka
  double gatt = 0.0;       // sekunder sedan start
  double klocka = -1.0;    // sekunder sedan midnatt när världen började, under 0 utan klocka
  uint32_t dag0 = 2026348u;
  bool sinnen = false;     // nästa händelse räknas som kommen från sinnen
  std::vector<Hande> fick;
  int vackningar = 0, sparningar = 0;
  liv::Scen scenVidVackning = liv::Scen::ingen;

  static Varld *&nu() {
    static Varld *v = nullptr;
    return v;
  }

  explicit Varld(uint32_t fro, minne::Lagring *lagring = nullptr) {
    nu() = this;
    ansikte::start(fro * 2654435761u + 7u);
    koppling::start(fro ^ 0x5A5A5A5Au);
    koppling::vidHandelse(&Varld::lyssna);
    slackt::start();
    fanns = liv::start(lagring, fro ^ 0xC3A5C85Cu, 0);
  }
  bool fanns = false;

  uint32_t ms() const { return static_cast<uint32_t>(gatt * 1000.0); }
  double klockslag() const { return klocka < 0.0 ? -1.0 : std::fmod(klocka + gatt, 86400.0); }
  double timme() const { return klockslag() / 3600.0; }

  static void lyssna(beteende::Handelse h, const beteende::Svar &) {
    Varld *v = nu();
    liv::vidHandelse(h, v->sinnen);
    v->fick.push_back({h, liv::kalla() != nullptr ? liv::kalla() : "tangent", v->klockslag(), v->sovFore});
  }

  // En händelse som om den kom från sinnen, eller från en tangent.
  void hand(beteende::Handelse h, bool franSinnen) {
    sinnen = franSinnen;
    sovFore = beteende::tillstand().sover;
    koppling::handelse(h, t);
    sinnen = false;
  }
  bool sovFore = false;

  liv::Ut steg(float dt = 1.0f / 30.0f) {
    t = ansikte::framat(t, dt);
    gatt += dt;
    liv::Klocka k;
    if (klocka >= 0.0) {
      double sek = klocka + gatt;
      k.sekunder = static_cast<float>(std::fmod(sek, 86400.0));
      k.dag = dag0 + static_cast<uint32_t>(sek / 86400.0);
    }
    sovFore = beteende::tillstand().sover;
    liv::Ut ut = liv::bild(t, dt, k, ms());
    if (ut.vaknade) {
      ++vackningar;
      scenVidVackning = liv::scen();
    }
    if (ut.sparade) ++sparningar;
    koppling::bild(t, dt);
    return ut;
  }
  void ga(double sek, float dt = 1.0f / 30.0f) {
    double slut = gatt + sek;
    while (gatt < slut) steg(dt);
  }
  // Går tills klockan är timme (0 till 24), i steg om dt.
  void gaTill(double timmeMal, float dt = 0.1f) {
    double kvar = std::fmod(timmeMal * 3600.0 - klockslag() + 86400.0, 86400.0);
    ga(kvar, dt);
  }

  liv::Kom bud(const char *text) {
    sovFore = beteende::tillstand().sover;
    return liv::datagram(reinterpret_cast<const uint8_t *>(text), static_cast<int>(strlen(text)), ms(), t);
  }
};

void buden() {
  printf("Del 1: buden\n");
  struct {
    const char *ord;
    beteende::Handelse h;
  } par[] = {{"fraga", beteende::FRAGA}, {"svar", beteende::SVAR}, {"klart", beteende::KLART},
             {"bra", beteende::BRA},     {"illa", beteende::ILLA}};
  int nr = 100;
  for (auto &p : par) {
    Varld v(11);
    v.ga(1.0);
    char text[32];
    snprintf(text, sizeof(text), "lo1 %s %d", p.ord, nr++);
    liv::Kom k = v.bud(text);
    kolla(v.fick.size() == 1 && v.fick[0].h == p.h && v.fick[0].kalla == "utifrån", "%s gav inte händelsen %s utifrån", p.ord,
          beteende::namn(p.h));
    kolla(!k.slacktBytt && bud::ord(k.sort) == std::string(p.ord), "%s: fel svar från liv::datagram", p.ord);
    // Samma datagram en gång till, som verktyg/bud.py skickar: räknas en gång.
    v.ga(0.06);
    v.bud(text);
    kolla(v.fick.size() == 1, "%s räknades %zu gånger", p.ord, v.fick.size());
    kolla(liv::kalla() == nullptr, "källan stod kvar efter budet");
    kolla(nara(liv::minnet().trygghet(), 0.0f), "budet %s ändrade tryggheten", p.ord);
  }

  // Någon väntar tills svaret kommer. Under tiden somnar Lo inte.
  {
    Varld v(12);
    v.ga(1.0);
    v.bud("lo1 fraga 1");
    kolla(beteende::tillstand().vantar, "Lo väntar inte efter fraga");
    v.ga(300.0);
    kolla(beteende::tillstand().vantar && !beteende::tillstand().sover, "Lo somnade medan någon väntade");
    v.bud("lo1 svar 2");
    kolla(!beteende::tillstand().vantar, "Lo väntar fortfarande efter svar");
    v.ga(200.0);
    kolla(beteende::tillstand().sover, "Lo somnade inte efter svaret");
  }

  // Ett bud väcker en sovande Lo.
  {
    Varld v(13);
    v.ga(200.0);
    kolla(beteende::tillstand().sover, "Lo sov inte efter 200 s");
    v.bud("lo1 klart 9");
    kolla(!beteende::tillstand().sover, "klart väckte inte Lo");
  }

  // Två ord i ett anrop av verktyg/bud.py: varje ord två gånger innan nästa. Räknas en gång var.
  {
    Varld v(16);
    v.ga(1.0);
    v.bud("lo1 fraga 3");
    v.ga(2.0);
    for (const char *d : {"lo1 svar 500", "lo1 svar 500", "lo1 klart 501", "lo1 klart 501"}) {
      v.bud(d);
      v.ga(0.06);
    }
    kolla(v.fick.size() == 3 && v.fick[1].h == beteende::SVAR && v.fick[2].h == beteende::KLART, "svar och klart i ett anrop gav %zu händelser, väntat 3 med frågan",
          v.fick.size());
    kolla(!beteende::tillstand().vantar, "Lo väntar fortfarande efter svar och klart");
  }

  // Släck och tänd. Den som har släckt själv får ha Lo släckt.
  {
    Varld v(14);
    liv::Kom k = v.bud("lo1 slack 1");
    kolla(k.slacktBytt && slackt::ar() && slackt::avBud(), "slack släckte inte Lo");
    v.ga(4.0);
    k = v.bud("lo1 slack 2");
    kolla(!k.slacktBytt && k.sort == bud::Sort::slack && slackt::ar(), "ett andra slack bytte läget");
    v.ga(4.0);
    k = v.bud("lo1 tand 3");
    kolla(k.slacktBytt && !slackt::ar(), "tand tände inte Lo");
    v.ga(4.0);
    k = v.bud("lo1 tand 4");
    kolla(!k.slacktBytt && !slackt::ar(), "tand på en tänd Lo bytte läget");
    slackt::satt(true);   // släckt för hand, med tangent eller trippeltryck
    v.ga(4.0);
    k = v.bud("lo1 tand 5");
    kolla(!k.slacktBytt && slackt::ar(), "ett bud tände en Lo som var släckt för hand");
    kolla(v.fick.empty(), "slack och tand gav händelser i beteendet");
    // Släckt går beteendet som vanligt: ett bud når fram.
    v.ga(4.0);
    v.bud("lo1 bra 6");
    kolla(v.fick.size() == 1 && slackt::ar(), "ett bud nådde inte beteendet medan Lo var släckt");
  }

  // Skräp ger ingenting, och många bud stoppas av spärren.
  {
    Varld v(15);
    for (const char *s : {"", "lo1", "lo1 ", "lo2 fraga", "LO1 FRAGA", "lo1 fraga extra 7", "lo1 fraga 70000", "hej", "lo1 fraga\n\n",
                          "lo1 klartttttttttttttttttttttttttttttttt"})
      v.bud(s);
    kolla(v.fick.empty() && !slackt::ar(), "skräp gav %zu händelser", v.fick.size());
    for (int i = 0; i < 300; ++i) {
      char text[32];
      snprintf(text, sizeof(text), "lo1 illa %d", i);
      v.bud(text);
      v.steg();
    }
    kolla(v.fick.size() >= 8 && v.fick.size() <= 11, "300 bud på tio sekunder gav %zu händelser, väntat 8 till 11", v.fick.size());
    printf("  300 bud på tio sekunder: %zu når beteendet, resten stoppas av spärren.\n", v.fick.size());
  }
}

void dygnet() {
  printf("Del 2: dygnet\n");
  // Utan klocka: Lo somnar och sover tills något händer.
  {
    Varld v(21);
    v.ga(2.0 * 3600.0, 0.1f);
    kolla(beteende::tillstand().sover && v.vackningar == 0 && v.fick.empty(), "utan klocka: %d väckningar", v.vackningar);
    kolla(beteende::tillstand().natt == 0, "utan klocka var natten %.2f", static_cast<double>(beteende::tillstand().natt));
  }

  // Ett dygn från klockan 10.
  Varld v(22);
  v.klocka = 10.0 * 3600.0;
  v.gaTill(23.5);
  int dag = 0, kvall = 0, fel1 = 0;
  for (const Hande &h : v.fick) {
    if (h.h != beteende::VAKNA || h.kalla != "dygnet" || !h.sovFore) ++fel1;
    if (h.klocka / 3600.0 < 19.0) ++dag;
    else ++kvall;
  }
  kolla(fel1 == 0, "%d händelser var inte väckningar av dygnet på en sovande Lo", fel1);
  kolla(dag >= 8 && dag <= 30, "%d väckningar mellan 10 och 19, väntat ungefär 17", dag);
  kolla(kvall >= 1 && kvall <= 9, "%d väckningar mellan 19 och 22.30, väntat ungefär 3", kvall);
  kolla(v.vackningar == static_cast<int>(v.fick.size()), "liv::Ut räknade %d väckningar, händelserna %zu", v.vackningar, v.fick.size());
  kolla(beteende::tillstand().natt == 1 && beteende::tillstand().sover, "klockan 23.30 var natten %.2f",
        static_cast<double>(beteende::tillstand().natt));
  printf("  Från 10.00: %d väckningar till 19.00, %d på kvällen.\n", dag, kvall);

  // Efter varje väckning är Lo vaken, en scen spelas, och Lo somnar om efter drygt en minut.
  {
    Varld w(23);
    w.klocka = 9.0 * 3600.0;
    int provade = 0, utanScen = 0;
    double kortast = 1e9, langst = 0;
    for (int n = 0; n < 12; ++n) {
      int fore = w.vackningar;
      while (w.vackningar == fore && w.gatt < 20.0 * 3600.0) w.steg(0.1f);
      if (w.vackningar == fore) break;
      ++provade;
      if (w.scenVidVackning == liv::Scen::ingen) ++utanScen;
      kolla(!beteende::tillstand().sover, "Lo sov direkt efter väckningen");
      double vaknade = w.gatt;
      while (!beteende::tillstand().sover && w.gatt < vaknade + 600.0) w.steg();
      double vaken = w.gatt - vaknade;
      if (vaken < kortast) kortast = vaken;
      if (vaken > langst) langst = vaken;
    }
    kolla(provade == 12 && utanScen == 0, "%d väckningar provade, %d utan scen", provade, utanScen);
    kolla(kortast > 70.0 && langst < 100.0, "Lo var vaken %.0f till %.0f s efter en väckning, väntat cirka 84", kortast, langst);
    printf("  Efter en väckning är Lo vaken %.0f till %.0f s och somnar sedan om.\n", kortast, langst);
  }

  // Natten: inga väckningar. En petning klockan tre väcker Lo, som somnar om fort.
  size_t fore = v.fick.size();
  v.gaTill(3.0);
  kolla(v.fick.size() == fore, "%zu väckningar mellan 23.30 och 03.00", v.fick.size() - fore);
  v.hand(beteende::PETA, false);
  kolla(!beteende::tillstand().sover, "petningen väckte inte Lo på natten");
  double vaknade = v.gatt;
  while (!beteende::tillstand().sover && v.gatt < vaknade + 300.0) v.steg();
  double vakenNatt = v.gatt - vaknade;
  kolla(vakenNatt > 5.0 && vakenNatt < 30.0, "på natten var Lo vaken %.1f s efter en petning, väntat cirka 16", vakenNatt);
  fore = v.fick.size();
  v.gaTill(6.7);
  kolla(v.fick.size() == fore, "%zu väckningar mellan 03.00 och 06.42", v.fick.size() - fore);

  // Morgonen: första väckningen inom tio minuter efter 06.45, med scenen morgon.
  int foreVack = v.vackningar;
  while (v.vackningar == foreVack && v.timme() < 8.0) v.steg(0.1f);
  kolla(v.vackningar == foreVack + 1 && v.timme() >= 6.74 && v.timme() <= 6.93, "morgonens första väckning kom %.2f, väntat 06.45 till 06.55",
        v.timme());
  kolla(v.scenVidVackning == liv::Scen::morgon, "morgonens scen var %s", liv::namn(v.scenVidVackning));
  printf("  På natten är Lo vaken %.0f s efter en petning. Morgonens första väckning %02d.%02d, scenen %s.\n", vakenNatt,
         static_cast<int>(v.timme()), static_cast<int>(v.timme() * 60.0) % 60, liv::namn(v.scenVidVackning));

  // Låtsad natt mitt på dagen, och morgon när den släpps.
  {
    Varld w(24);
    w.klocka = 12.0 * 3600.0;
    liv::lataNatt(true);
    kolla(liv::latsasNatt(), "lataNatt slogs inte på");
    w.ga(3.0 * 3600.0, 0.1f);
    kolla(w.vackningar == 0 && beteende::tillstand().natt == 1, "låtsad natt: %d väckningar, natt %.2f", w.vackningar,
          static_cast<double>(beteende::tillstand().natt));
    liv::lataNatt(false);
    w.ga(11.0 * 60.0, 0.1f);
    kolla(w.vackningar == 1 && w.scenVidVackning == liv::Scen::morgon, "efter låtsad natt: %d väckningar inom elva minuter", w.vackningar);
    kolla(beteende::tillstand().natt == 0, "natten stod kvar efter låtsad natt");
    Varld x(25);
    kolla(!liv::latsasNatt(), "låtsad natt stod kvar efter liv::start");
  }

  // Natten och tryggheten sätts igen efter börja om.
  {
    Varld w(26);
    w.klocka = 2.0 * 3600.0;
    liv::andraTrygghet(0.5f);
    w.ga(1.0);
    kolla(beteende::tillstand().natt == 1 && nara(static_cast<float>(beteende::tillstand().trygg), 0.5f), "natt och trygghet nådde inte beteendet");
    koppling::borjaOm();
    kolla(beteende::tillstand().natt == 0 && beteende::tillstand().trygg == 0, "börja om nollade inte modellen");
    w.steg();
    kolla(beteende::tillstand().natt == 1 && nara(static_cast<float>(beteende::tillstand().trygg), 0.5f), "natt och trygghet kom inte tillbaka efter börja om");
  }
}

// Spelar en scen och antecknar varje gång liv flyttar blickens mål.
struct Flytt {
  float vid, x, y;
};

std::vector<Flytt> spela(Varld &v, double sek) {
  std::vector<Flytt> ut;
  double start = v.gatt;
  while (v.gatt < start + sek) {
    // Som Varld::steg, men blickens mål läses före och efter liv::bild.
    const float dt = 1.0f / 30.0f;
    v.t = ansikte::framat(v.t, dt);
    v.gatt += dt;
    float x0, y0, x1, y1;
    ansikte::blickensMal(&x0, &y0);
    liv::bild(v.t, dt, liv::Klocka(), v.ms());
    ansikte::blickensMal(&x1, &y1);
    if (x0 != x1 || y0 != y1) ut.push_back({static_cast<float>(v.gatt - start), x1, y1});
    koppling::bild(v.t, dt);
  }
  return ut;
}

void scenerna() {
  printf("Del 3: scenerna\n");
  // Vilken scen som väljs.
  struct {
    float trygg;
    const char *namn;
  } band[] = {{-0.8f, "skygg"}, {0.0f, "varken eller"}, {0.8f, "trygg"}};
  for (auto &b : band) {
    Varld v(31);
    liv::andraTrygghet(b.trygg);
    int antal[5] = {0, 0, 0, 0, 0}, morgon[5] = {0, 0, 0, 0, 0};
    for (int i = 0; i < 1000; ++i) {
      liv::vackNu(v.t, false);
      ++antal[static_cast<int>(liv::scen())];
      liv::vackNu(v.t, true);
      ++morgon[static_cast<int>(liv::scen())];
    }
    int om = antal[static_cast<int>(liv::Scen::serSigOm)], dig = antal[static_cast<int>(liv::Scen::serPaDig)],
        span = antal[static_cast<int>(liv::Scen::spanar)];
    printf("  %-13s ser sig om %d, ser på dig %d, spanar %d av 1000. På morgonen: morgon %d, spanar %d.\n", b.namn, om, dig, span,
           morgon[static_cast<int>(liv::Scen::morgon)], morgon[static_cast<int>(liv::Scen::spanar)]);
    kolla(antal[0] == 0 && antal[static_cast<int>(liv::Scen::morgon)] == 0, "%s: en vanlig väckning gav ingen scen eller morgon", b.namn);
    if (b.trygg < -0.3f) {
      kolla(dig == 0 && span > 630 && span < 770, "skygg: ser på dig %d, spanar %d", dig, span);
      kolla(morgon[static_cast<int>(liv::Scen::morgon)] == 0 && morgon[static_cast<int>(liv::Scen::serPaDig)] == 0,
            "en skygg Lo såg på dig på morgonen");
    } else {
      kolla(span == 0, "%s: spanar %d gånger", b.namn, span);
      kolla(morgon[static_cast<int>(liv::Scen::morgon)] == 1000, "%s: morgon %d av 1000", b.namn, morgon[static_cast<int>(liv::Scen::morgon)]);
      if (b.trygg > 0.4f) kolla(dig > 530 && dig < 670, "trygg: ser på dig %d av 1000, väntat cirka 600", dig);
      else kolla(dig > 190 && dig < 310, "varken eller: ser på dig %d av 1000, väntat cirka 250", dig);
    }
  }

  // Vad varje scen gör: blickens mål vid rätt tid, åt båda håll.
  struct Vantat {
    liv::Scen scen;
    float trygg;
    bool morgon;
    std::vector<Flytt> flytt;   // x för den ospeglade scenen
    float langd;
  } manus[] = {
      {liv::Scen::serSigOm, 0.0f, false, {{0.9f, -15, -1}, {2.5f, 15, -2}, {4.1f, 0, 0}}, 4.1f},
      {liv::Scen::serPaDig, 0.8f, false, {{1.0f, 0, -3}}, 2.0f},
      {liv::Scen::spanar, -0.8f, false, {{0.6f, -17, 0}, {1.3f, 17, 0}, {2.0f, -10, 3}, {2.9f, 0, 2}}, 2.9f},
      {liv::Scen::morgon, 0.0f, true, {{1.2f, 0, -3}, {4.4f, -14, -1}, {6.0f, 14, -2}, {7.6f, 0, -3}}, 7.6f},
  };
  for (auto &m : manus) {
    int vanster = 0, hoger = 0, spelade = 0;
    for (uint32_t fro = 1; fro <= 60 && spelade < 12; ++fro) {
      Varld v(3100 + fro);
      liv::andraTrygghet(m.trygg);
      v.ga(2.0);
      liv::vackNu(v.t, m.morgon);
      if (liv::scen() != m.scen) continue;
      ++spelade;
      std::vector<Flytt> f = spela(v, m.langd + 1.0);
      kolla(liv::scen() == liv::Scen::ingen, "%s tog inte slut efter %.1f s", liv::namn(m.scen), m.langd + 1.0);
      kolla(f.size() == m.flytt.size(), "%s flyttade blicken %zu gånger, väntat %zu", liv::namn(m.scen), f.size(), m.flytt.size());
      if (f.size() != m.flytt.size()) continue;
      float spegel = 1.0f;
      for (size_t i = 0; i < f.size(); ++i)
        if (m.flytt[i].x != 0.0f) {
          spegel = f[i].x * m.flytt[i].x < 0.0f ? -1.0f : 1.0f;
          break;
        }
      (spegel < 0.0f ? vanster : hoger) += 1;
      for (size_t i = 0; i < f.size(); ++i)
        kolla(nara(f[i].vid, m.flytt[i].vid, 0.04f) && nara(f[i].x, m.flytt[i].x * spegel, 0.01f) && nara(f[i].y, m.flytt[i].y, 0.01f),
              "%s steg %zu: %.2f s till (%.1f, %.1f), väntat %.2f s till (%.1f, %.1f)", liv::namn(m.scen), i + 1, f[i].vid, f[i].x, f[i].y,
              m.flytt[i].vid, m.flytt[i].x * spegel, m.flytt[i].y);
    }
    kolla(spelade == 12, "%s spelades %d gånger, väntat 12", liv::namn(m.scen), spelade);
    if (m.scen != liv::Scen::serPaDig) kolla(vanster >= 1 && hoger >= 1, "%s spelades aldrig spegelvänd (%d och %d)", liv::namn(m.scen), vanster, hoger);
  }

  // En händelse avbryter scenen.
  {
    Varld v(32);
    v.ga(2.0);
    liv::vackNu(v.t, true);
    kolla(liv::scen() == liv::Scen::morgon, "morgonscenen började inte");
    spela(v, 1.5);
    v.hand(beteende::PETA, false);
    kolla(liv::scen() == liv::Scen::ingen, "en petning avbröt inte scenen");
    std::vector<Flytt> f = spela(v, 8.0);
    kolla(f.empty(), "scenen flyttade blicken %zu gånger efter att den avbrutits", f.size());
  }
  // Ett bud avbryter också.
  {
    Varld v(33);
    v.ga(2.0);
    liv::vackNu(v.t, true);
    spela(v, 1.5);
    v.bud("lo1 klart 4");
    kolla(liv::scen() == liv::Scen::ingen, "ett bud avbröt inte scenen");
  }
  // Somnar Lo om mitt i scenen tar scenen slut.
  {
    Varld v(34);
    v.ga(2.0);
    liv::vackNu(v.t, true);
    koppling::sattFort(true);   // tiden går 30 gånger fortare tills Lo sover
    int flyttSovande = 0;
    for (int i = 0; i < 300; ++i) {
      bool sov = beteende::tillstand().sover;
      std::vector<Flytt> f = spela(v, 1.0 / 30.0);
      if (sov && !f.empty()) ++flyttSovande;
    }
    kolla(beteende::tillstand().sover && liv::scen() == liv::Scen::ingen && flyttSovande == 0, "scenen fortsatte på en sovande Lo");
  }
  // Scenen håller när ansiktets klocka går ett varv.
  {
    Varld v(35);
    liv::andraTrygghet(-0.8f);
    while (v.t < ansikte::KLOCKVARV - 1.5f || liv::scen() != liv::Scen::ingen) v.steg();
    uint32_t forsok = 0;
    do liv::vackNu(v.t, false);
    while (liv::scen() != liv::Scen::spanar && ++forsok < 50);
    float fore = v.t;
    std::vector<Flytt> f = spela(v, 4.0);
    kolla(v.t < fore, "klockan gick inte ett varv i provet");
    kolla(f.size() == 4 && nara(f[3].vid, 2.9f, 0.04f), "över klockans varv flyttades blicken %zu gånger", f.size());
  }
}

void minnet() {
  printf("Del 4: minnet\n");
  // Tangenter och bud räknas inte. Sinnen räknas.
  {
    Varld v(41);
    for (int i = 0; i < 50; ++i) {
      v.hand(beteende::KLAPP, false);
      v.ga(1.0);
    }
    for (int i = 0; i < 5; ++i) v.hand(beteende::SKAKA, false);
    kolla(liv::minnet().trygghet() == 0.0f && liv::minnet().klappar() == 0, "tangenter ändrade minnet: trygghet %.4f", liv::minnet().trygghet());
    v.ga(60.0);
    v.hand(beteende::KLAPP, true);
    float klapp = liv::minnet().installningar().klapp;
    kolla(nara(liv::minnet().trygghet(), klapp, 1e-5f) && liv::minnet().klappar() == 1, "en klapp från sinnen gav %.4f", liv::minnet().trygghet());
    v.steg();
    kolla(nara(static_cast<float>(beteende::tillstand().trygg), klapp, 1e-5f), "tryggheten nådde inte beteendet");
    v.hand(beteende::SKAKA, true);
    kolla(nara(liv::minnet().trygghet(), klapp + liv::minnet().installningar().skaka, 1e-5f), "en skakning från sinnen gav %.4f", liv::minnet().trygghet());
  }

  // Sparas, och finns kvar efter omstart.
  {
    Lada l;
    float sparat = 0.0f;
    {
      Varld v(42, &l);
      kolla(!v.fanns, "en tom lagring gav ett minne");
      v.klocka = 14.0 * 3600.0;
      v.ga(30.0);
      v.hand(beteende::KLAPP, true);
      v.ga(9.0 * 60.0);
      kolla(v.sparningar == 0 && l.skrivningar == 0, "minnet sparades före tio minuter");
      v.ga(2.0 * 60.0);
      kolla(v.sparningar == 1 && l.skrivningar == 1, "minnet sparades %d gånger, väntat 1", l.skrivningar);
      kolla(liv::minnet().dagar() == 1, "dagen räknades inte: %u", static_cast<unsigned>(liv::minnet().dagar()));
      // En skakning strax före en omstart: sparas med liv::spara.
      v.hand(beteende::SKAKA, true);
      kolla(liv::spara(v.ms()) && l.skrivningar == 2, "liv::spara skrev inte");
      sparat = liv::minnet().trygghet();
    }
    Varld v(43, &l);
    kolla(v.fanns, "minnet fanns inte efter omstart");
    kolla(nara(liv::minnet().trygghet(), sparat, 1e-4f) && liv::minnet().klappar() == 1 && liv::minnet().dagar() == 1,
          "efter omstart: trygghet %.4f mot %.4f, %u klappar", liv::minnet().trygghet(), sparat, static_cast<unsigned>(liv::minnet().klappar()));
    v.steg();
    kolla(nara(static_cast<float>(beteende::tillstand().trygg), sparat, 1e-4f), "det sparade nådde inte beteendet efter omstart");
    printf("  En klapp och en skakning: trygghet %.3f, sparad och läst tillbaka efter omstart.\n", liv::minnet().trygghet());
  }

  // Tryggheten ändrar scenen: en Lo som skakats ofta spanar.
  {
    Varld v(44);
    for (int i = 0; i < 6; ++i) v.hand(beteende::SKAKA, true);
    kolla(liv::minnet().trygghet() < liv::installningar().skyggUnder, "sex skakningar gjorde inte Lo skygg: %.3f", liv::minnet().trygghet());
    int span = 0;
    for (int i = 0; i < 200; ++i) {
      liv::vackNu(v.t, true);
      if (liv::scen() == liv::Scen::spanar) ++span;
    }
    kolla(span > 100, "en Lo som skakats sex gånger spanar %d av 200 gånger", span);
  }
}

}  // namespace

int main() {
  buden();
  dygnet();
  scenerna();
  minnet();
  if (fel == 0) {
    printf("liv: alla prov godkända, %ld kontroller.\n", kontroller);
    return 0;
  }
  printf("liv: %d FEL av %ld kontroller.\n", fel, kontroller);
  return 1;
}
