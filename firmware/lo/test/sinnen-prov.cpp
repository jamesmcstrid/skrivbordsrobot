// Prov av sinnen på datorn, med konstgjorda signaler.
//
// Varje prov bygger ett förlopp i 100 prov per sekund för rörelsesensorn och
// 50 per sekund för pekytan, med brus och en nollpunkt i gyrot som modulen
// själv måste lära sig. Provet säger vilka händelser som väntas och i vilken
// ordning, och jämför med det modulen gav.
//
// Proven kommer från firmware/sensor-test/test/prov.cpp. Nya här: tiderna som
// slår runt efter 24 dygn, och skälen som sinnen sparar för loggen.
//
// Bygg och kör: make sinnen (i den här mappen). Ett tal efter programnamnet
// byter brus.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <string>
#include <vector>

#include "sinnen.h"

using sinnen::Handelse;

namespace {

constexpr float PI = 3.14159265f;
constexpr uint32_t STEG_MS = 10;   // 100 prov per sekund
constexpr uint32_t DYGN25 = 25u * 24u * 3600u * 1000u;   // för proven av lång drift

struct V3 {
  float x, y, z;
};
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 kors(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 norm(V3 a) {
  float l = sqrtf(dot(a, a));
  return a * (1.0f / l);
}
// Vrider v runt axeln (enhetsvektor) med vinkeln i grader (Rodrigues).
V3 vrid(V3 v, V3 axel, float grader) {
  float t = grader * PI / 180.0f, c = cosf(t), s = sinf(t);
  return v * c + kors(axel, v) * s + axel * (dot(axel, v) * (1.0f - c));
}

// Upprätt läge i sensorns axlar. Medvetet snett, så att modulen måste lära sig det.
const V3 UPP = norm({0.15f, -0.96f, 0.22f});
const V3 LUTAXEL = norm(kors(UPP, {0.0f, 0.0f, 1.0f}));   // lutservots axel, vågrät
const V3 SIDAXEL = norm(kors(UPP, LUTAXEL));               // vält åt sidan
const V3 VRIDAXEL = UPP;                                   // vridservots axel, lodrät

uint32_t fro = 12345;   // startvärde för bruset. Ändras med ett tal efter programnamnet

// Med --logg skrivs alla prov till en fil i samma form som kortet skriver,
// med en markering före varje prov. Den används för att prova verktyg/las-logg.py.
FILE *loggFil = nullptr;
uint32_t loggTid = 1000;

// En konstgjord värld: Lo på bordet, ett finger och servona.
struct Varld {
  sinnen::Sinnen s;
  uint32_t tid = loggTid;
  V3 upp = UPP;                                  // vad accelerometern läser i vila
  V3 bias = {1.2f, -0.7f, 0.4f};                 // gyrots nollpunkt, grader/s
  uint32_t slump = fro;
  bool servo = false;
  bool fingerNere = false, tappaPek = false;
  float fx = 0, fy = 0;
  bool pekSenast = false;
  float pxSenast = 0, pySenast = 0;
  std::vector<std::string> fick;
  std::vector<std::string> fel;

  float brus() {   // normalfördelat, medel 0 och spridning 1
    auto lik = [this]() {
      slump = slump * 1664525u + 1013904223u;
      return ((slump >> 8) + 0.5f) / 16777216.0f;
    };
    float u1 = lik(), u2 = lik();
    return sqrtf(-2.0f * logf(u1)) * cosf(2.0f * PI * u2);
  }

  // Ett prov. extra är acceleration utöver tyngdkraften (g), w vridning (grader/s).
  void steg(V3 extra, V3 w) {
    if ((tid / STEG_MS) % 2 == 0) {   // pekytan läses varannan gång
      sinnen::Pekprov p{fingerNere && !tappaPek, fx, fy, tid};
      s.pek(p);
      pekSenast = p.nere;
      pxSenast = fx;
      pySenast = fy;
    }
    V3 a = upp + extra + V3{brus(), brus(), brus()} * 0.002f;
    V3 g = w + bias + V3{brus(), brus(), brus()} * 0.1f;
    sinnen::Sensorprov sp{a.x, a.y, a.z, g.x, g.y, g.z, tid};
    s.sensor(sp, servo);
    if (loggFil)
      fprintf(loggFil, "%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%d,%u,%u,%d\n", (unsigned long)tid, a.x, a.y, a.z, g.x, g.y,
              g.z, pekSenast ? 1 : 0, pekSenast ? (unsigned)(pxSenast + 0.5f) : 0u,
              pekSenast ? (unsigned)(pySenast + 0.5f) : 0u, servo ? 1 : 0);
    Handelse h;
    uint32_t t;
    while (s.nasta(&h, &t)) {
      fick.push_back(sinnen::namn(h));
      if (loggFil) fprintf(loggFil, "# handelse %s %lu\n", sinnen::namn(h), (unsigned long)t);
    }
    tid += STEG_MS;
  }

  int antal(float sek) { return static_cast<int>(sek * 1000.0f / STEG_MS + 0.5f); }

  void vila(float sek) {
    for (int i = 0, n = antal(sek); i < n; ++i) steg({0, 0, 0}, {0, 0, 0});
  }

  // Mjuk vridning från stillastående till stillastående.
  void vrida(V3 axel, float grader, float sek, float darr = 0.0f) {
    int n = antal(sek);
    float forra = 0.0f;
    for (int i = 1; i <= n; ++i) {
      float f = static_cast<float>(i) / n;
      float vinkel = grader * (1.0f - cosf(PI * f)) * 0.5f;
      float fart = grader * PI / (2.0f * sek) * sinf(PI * f);
      upp = vrid(upp, axel, vinkel - forra);
      forra = vinkel;
      V3 skak = V3{brus(), brus(), brus()} * darr;
      steg(skak, axel * fart);
    }
  }

  // En dämpad stöt, till exempel ett knack i bordet.
  void stot(V3 riktning, float g, float frekvens, float tau, float sek, float vridning = 0.0f) {
    for (int i = 0, n = antal(sek); i < n; ++i) {
      float t = i * STEG_MS * 0.001f;
      float v = expf(-t / tau) * sinf(2.0f * PI * frekvens * t + 0.6f);
      steg(riktning * (g * v), SIDAXEL * (vridning * v));
    }
  }

  // Lyfts eller ställs ner: kraften längs upprätt ökar eller minskar en kort stund.
  void hissa(float g, float sek) {
    for (int i = 1, n = antal(sek); i <= n; ++i) steg(upp * (g * sinf(PI * i / n)), {0, 0, 0});
  }

  // Hålls i handen: Lo gungar sakta och darrar lite.
  void baras(float sek, float grader = 10.0f, float frekvens = 0.7f) {
    int n = antal(sek);
    float forra = 0.0f;
    for (int i = 1; i <= n; ++i) {
      float t = i * STEG_MS * 0.001f;
      float vinkel = grader * sinf(2.0f * PI * frekvens * t);
      float fart = grader * 2.0f * PI * frekvens * cosf(2.0f * PI * frekvens * t);
      upp = vrid(upp, LUTAXEL, vinkel - forra);
      forra = vinkel;
      steg(V3{brus(), brus(), brus()} * 0.02f, LUTAXEL * fart);
    }
    upp = vrid(upp, LUTAXEL, -forra);
  }

  // Skakas fram och tillbaka.
  void skakas(float sek, float g, float frekvens, float grader) {
    V3 riktning = LUTAXEL;
    int n = antal(sek);
    float forra = 0.0f;
    for (int i = 1; i <= n; ++i) {
      float t = i * STEG_MS * 0.001f;
      float fas = 2.0f * PI * frekvens * t;
      float vinkel = grader * sinf(fas);
      float fart = grader * 2.0f * PI * frekvens * cosf(fas);
      upp = vrid(upp, VRIDAXEL, vinkel - forra);
      forra = vinkel;
      steg(riktning * (g * sinf(fas)), VRIDAXEL * fart);
    }
    upp = vrid(upp, VRIDAXEL, -forra);
  }

  // Pekytan. Fingret flyttas mellan proven.
  void finger(bool nere, float x, float y) {
    fingerNere = nere;
    fx = x;
    fy = y;
  }

  // Skälet som sinnen sparade för den senaste skuren av rörelse.
  void kontrolleraSkur(sinnen::Skurdom dom, float minTopp, float maxTopp) {
    sinnen::Skur k;
    char rad[160];
    if (!s.senasteSkur(&k)) {
      fel.push_back("skuren: ingen skur sparad");
    } else if (k.dom != dom || k.topp < minTopp || k.topp > maxTopp) {
      snprintf(rad, sizeof(rad), "skuren: väntade skäl %d och topp %.3f till %.3f g, fick skäl %d och topp %.3f g",
               static_cast<int>(dom), minTopp, maxTopp, static_cast<int>(k.dom), k.topp);
      fel.push_back(rad);
    }
    if (s.senasteSkur(&k)) fel.push_back("skuren: samma skur gavs två gånger");
  }

  // Skälet som sinnen sparade för den senaste beröringen.
  void kontrolleraBeroring(sinnen::Beroringsdom dom) {
    sinnen::Beroring b;
    char rad[160];
    if (!s.senasteBeroring(&b)) {
      fel.push_back("beröringen: ingen beröring sparad");
    } else if (b.dom != dom) {
      snprintf(rad, sizeof(rad), "beröringen: väntade skäl %d, fick skäl %d (%.2f s, %.0f px från landningen, drag %.0f px)",
               static_cast<int>(dom), static_cast<int>(b.dom), b.langd, b.avstand, b.drag);
      fel.push_back(rad);
    }
  }

  void kontrolleraFinger(bool nere, float x, float y) {
    sinnen::Finger f = s.finger();
    char rad[160];
    if (f.nere != nere || (nere && (fabsf(f.x - x) > 20.0f || fabsf(f.y - y) > 20.0f))) {
      snprintf(rad, sizeof(rad), "fingret: väntade %s (%.0f, %.0f), fick %s (%.0f, %.0f)", nere ? "nere" : "uppe", x, y,
               f.nere ? "nere" : "uppe", f.x, f.y);
      fel.push_back(rad);
    }
  }
};

struct Prov {
  const char *namn;
  std::vector<std::string> vantat;
  std::function<void(Varld &)> forlopp;
};

// Lo står still på bordet så länge att nollpunkten och upprätt läge är inlärda.
void start(Varld &v) { v.vila(3.0f); }

std::vector<Prov> allaProv() {
  std::vector<Prov> p;

  // ---------------------------------------------------------- Rörelsesensorn
  p.push_back({"stilla med brus i en minut", {}, [](Varld &v) { v.vila(60.0f); }});

  p.push_back({"knuff: knack i bordet", {"knuff"}, [](Varld &v) {
                 start(v);
                 v.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 v.vila(2.0f);
                 v.kontrolleraSkur(sinnen::Skurdom::knuff, 0.04f, 0.25f);
               }});

  p.push_back({"två knuffar med en sekund emellan", {"knuff", "knuff"}, [](Varld &v) {
                 start(v);
                 v.stot(LUTAXEL, 0.15f, 25.0f, 0.03f, 0.2f);
                 v.vila(1.0f);
                 v.stot(UPP, 0.15f, 30.0f, 0.03f, 0.2f);
                 v.vila(2.0f);
               }});

  p.push_back({"svagt knack under tröskeln (tangentbord)", {}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i < 10; ++i) {
                   v.stot(UPP, 0.02f, 25.0f, 0.02f, 0.15f);
                   v.vila(0.15f);
                 }
                 v.vila(2.0f);
                 // Syns stöten alls är skälet att den är för svag, eller att Lo inte stod still före.
                 sinnen::Skur k;
                 if (v.s.senasteSkur(&k) && k.dom == sinnen::Skurdom::knuff) v.fel.push_back("skuren: svagt knack fick skälet knuff");
               }});

  p.push_back({"lyft, bärs omkring och ställs ner", {"lyft", "ner"}, [](Varld &v) {
                 start(v);
                 v.hissa(0.25f, 0.3f);
                 v.baras(3.0f);
                 v.hissa(-0.2f, 0.25f);
                 v.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 v.vila(3.0f);
               }});

  p.push_back({"skakning", {"lyft", "skaka", "ner"}, [](Varld &v) {
                 start(v);
                 v.hissa(0.25f, 0.3f);
                 v.baras(0.6f, 5.0f, 0.8f);
                 v.skakas(1.5f, 1.5f, 5.0f, 9.0f);
                 v.baras(1.0f, 5.0f, 1.0f);
                 v.hissa(-0.2f, 0.25f);
                 v.vila(3.0f);
               }});

  p.push_back({"vält och upp", {"valt", "upp"}, [](Varld &v) {
                 start(v);
                 v.vrida(SIDAXEL, 90.0f, 0.4f);
                 v.stot(UPP, 0.5f, 30.0f, 0.04f, 0.2f, 20.0f);
                 v.vila(3.0f);
                 v.vrida(SIDAXEL, -90.0f, 1.0f, 0.02f);
                 v.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 v.vila(3.0f);
               }});

  p.push_back({"vält bakåt, ingen knuff eller lyft först", {"valt", "upp"}, [](Varld &v) {
                 start(v);
                 v.vrida(LUTAXEL, -75.0f, 0.5f);
                 v.stot(UPP, 0.6f, 30.0f, 0.04f, 0.2f, 30.0f);
                 v.vila(2.0f);
                 v.vrida(LUTAXEL, 75.0f, 0.8f, 0.02f);
                 v.vila(3.0f);
               }});

  p.push_back({"servot lutar och vrider huvudet, flaggan satt", {}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i < 3; ++i) {
                   v.servo = true;
                   v.vrida(LUTAXEL, 8.0f, 0.3f, 0.01f);
                   v.vila(0.1f);
                   v.servo = false;
                   v.vila(1.0f);
                   v.servo = true;
                   v.vrida(VRIDAXEL, 40.0f, 1.0f, 0.01f);
                   v.vrida(VRIDAXEL, -40.0f, 1.0f, 0.01f);
                   v.vrida(LUTAXEL, -8.0f, 0.3f, 0.01f);
                   v.vila(0.1f);
                   v.servo = false;
                   v.vila(1.0f);
                 }
               }});

  p.push_back({"knack medan servot rör sig ger ingen knuff (B15)", {}, [](Varld &v) {
                 start(v);
                 v.servo = true;
                 v.vrida(VRIDAXEL, 20.0f, 0.5f);
                 v.stot(LUTAXEL, 0.2f, 25.0f, 0.03f, 0.2f);
                 v.vrida(VRIDAXEL, -20.0f, 0.5f);
                 v.servo = false;
                 v.vila(2.0f);
               }});

  p.push_back({"vält medan servot rör sig märks ändå", {"valt"}, [](Varld &v) {
                 start(v);
                 v.servo = true;
                 v.vrida(VRIDAXEL, 20.0f, 0.4f);
                 v.vrida(SIDAXEL, 90.0f, 0.4f);
                 v.vila(1.5f);
               }});

  p.push_back({"samma lutning utan flaggan syns som lyft", {"lyft", "ner"}, [](Varld &v) {
                 // Visar varför flaggan behövs. Flaggan är av, så rörelsen tolkas.
                 start(v);
                 v.vrida(LUTAXEL, 8.0f, 0.6f, 0.01f);
                 v.vila(2.0f);
               }});

  // ---------------------------------------------------------- Pekytan
  p.push_back({"petning", {"peta"}, [](Varld &v) {
                 start(v);
                 v.finger(true, 200, 210);
                 for (int i = 0; i < 15; ++i) {
                   v.finger(true, 200 + (i % 3) - 1, 210 + (i % 2));
                   v.steg({0, 0, 0}, {0, 0, 0});
                 }
                 v.kontrolleraFinger(true, 200, 210);
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
                 v.kontrolleraFinger(false, 0, 0);
                 v.kontrolleraBeroring(sinnen::Beroringsdom::peta);
               }});

  p.push_back({"petning där pekytan tappar ett prov", {"peta"}, [](Varld &v) {
                 start(v);
                 v.finger(true, 150, 260);
                 v.vila(0.1f);
                 v.tappaPek = true;
                 v.vila(0.06f);
                 v.tappaPek = false;
                 v.vila(0.1f);
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
               }});

  p.push_back({"petning som stöter till kortet ger ingen knuff", {"peta"}, [](Varld &v) {
                 start(v);
                 v.finger(true, 206, 206);
                 v.stot(SIDAXEL, 0.08f, 20.0f, 0.03f, 0.2f, 4.0f);
                 v.finger(false, 0, 0);
                 v.vila(2.0f);
                 v.kontrolleraSkur(sinnen::Skurdom::finger, 0.04f, 0.12f);
               }});

  p.push_back({"klapp: ett drag på 180 bildpunkter", {"klapp"}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i <= 30; ++i) {
                   v.finger(true, 120 + 6.0f * i, 200);
                   v.steg({0, 0, 0}, {0, 0, 0});
                   v.steg({0, 0, 0}, {0, 0, 0});
                   if (i == 20) v.kontrolleraFinger(true, 240, 200);
                 }
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
                 v.kontrolleraBeroring(sinnen::Beroringsdom::klapp);
               }});

  p.push_back({"långt drag fram och tillbaka, 900 bildpunkter", {"klapp", "klapp", "klapp", "klapp"}, [](Varld &v) {
                 start(v);
                 // Klappar vid 90, 310, 530 och 750 räknat drag: fyra stycken.
                 // Utjämningen och darrspärren kostar cirka 30 bildpunkter i
                 // varje vändning, därför 900 bildpunkter verkligt drag.
                 float x = 80.0f;
                 int riktning = 1;
                 float vag = 0.0f;
                 v.finger(true, x, 220);
                 v.steg({0, 0, 0}, {0, 0, 0});
                 while (vag < 900.0f) {
                   x += riktning * 8.0f;
                   vag += 8.0f;
                   if (x >= 330.0f || x <= 80.0f) riktning = -riktning;
                   v.finger(true, x, 220);
                   v.steg({0, 0, 0}, {0, 0, 0});
                   v.steg({0, 0, 0}, {0, 0, 0});
                 }
                 v.kontrolleraFinger(true, x, 220);
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
               }});

  p.push_back({"kort drag, 50 bildpunkter: varken petning eller klapp", {}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i <= 10; ++i) {
                   v.finger(true, 200 + 5.0f * i, 300);
                   v.steg({0, 0, 0}, {0, 0, 0});
                   v.steg({0, 0, 0}, {0, 0, 0});
                 }
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
                 v.kontrolleraBeroring(sinnen::Beroringsdom::forLangt);
               }});

  p.push_back({"darrigt finger, ±6 bildpunkter i 0,6 s: petning, ingen klapp", {"peta"}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i < 60; ++i) {
                   v.finger(true, 230 + 6.0f * v.brus() * 0.6f, 180 + 6.0f * v.brus() * 0.6f);
                   v.steg({0, 0, 0}, {0, 0, 0});
                 }
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
               }});

  p.push_back({"darrigt finger som vilar i 3 s: ingen händelse", {}, [](Varld &v) {
                 start(v);
                 for (int i = 0; i < 300; ++i) {
                   float dx = 6.0f * sinf(i * 1.7f), dy = 6.0f * cosf(i * 2.3f);
                   v.finger(true, 230 + dx, 180 + dy);
                   v.steg({0, 0, 0}, {0, 0, 0});
                 }
                 v.finger(false, 0, 0);
                 v.vila(1.0f);
                 v.kontrolleraBeroring(sinnen::Beroringsdom::forLang);
               }});

  // ---------------------------------------------------------- Lång drift
  // Tiderna är millisekunder i 32 bitar och jämförs som int32. Efter 24,9 dygn
  // ser ett gammalt märke nytt ut igen. Proven hoppar 25 dygn fram i tiden.
  // Sinnen får ett glapp i proven, som när sensorn varit borta en stund.

  p.push_back({"knuff 25 dygn efter en petning", {"peta", "knuff"}, [](Varld &v) {
                 start(v);
                 v.finger(true, 200, 210);
                 v.vila(0.15f);
                 v.finger(false, 0, 0);
                 v.vila(90.0f);
                 v.tid += DYGN25;
                 v.vila(3.0f);
                 v.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 v.vila(2.0f);
                 v.kontrolleraSkur(sinnen::Skurdom::knuff, 0.04f, 0.25f);
               }});

  p.push_back({"knuff 25 dygn efter att servona rört sig", {"knuff"}, [](Varld &v) {
                 start(v);
                 v.servo = true;
                 v.vrida(VRIDAXEL, 20.0f, 0.5f);
                 v.vrida(VRIDAXEL, -20.0f, 0.5f);
                 v.servo = false;
                 v.vila(90.0f);
                 v.tid += DYGN25;
                 v.vila(3.0f);
                 v.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 v.vila(2.0f);
               }});

  p.push_back({"ingen skakning av gamla vändningar efter 25 dygn", {}, [](Varld &v) {
                 start(v);
                 // Tre starka vändningar, en för lite för en skakning. Lo blir lyft och ställs ner.
                 v.skakas(0.4f, 1.5f, 5.0f, 2.0f);
                 v.vila(90.0f);
                 v.fick.clear();
                 v.tid += DYGN25;
                 v.vila(3.0f);
                 // En enda stark vändning till.
                 v.skakas(0.2f, 1.5f, 5.0f, 2.0f);
                 v.vila(3.0f);
                 // Det som kommer nu får vara lyft och ner, men aldrig skaka.
                 bool skaka = false;
                 for (const std::string &h : v.fick) skaka = skaka || h == "skaka";
                 v.fick.clear();
                 if (skaka) v.fel.push_back("gamla vändningar räknades med: skaka");
               }});

  return p;
}

std::string lista(const std::vector<std::string> &h) {
  if (h.empty()) return "(inga)";
  std::string s;
  for (size_t i = 0; i < h.size(); ++i) s += (i ? ", " : "") + h[i];
  return s;
}

}  // namespace

int main(int argc, char **argv) {
  for (int a = 1; a < argc; ++a) {
    if (strcmp(argv[a], "--logg") == 0 && a + 1 < argc) {
      loggFil = fopen(argv[++a], "w");
      if (!loggFil) {
        fprintf(stderr, "Kan inte skriva %s\n", argv[a]);
        return 2;
      }
      fprintf(loggFil, "# Konstgjord logg från test/prov. Markering N är prov nummer N.\n");
      fprintf(loggFil, "tid_ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pek,px,py,servo\n");
    } else {
      fro = static_cast<uint32_t>(strtoul(argv[a], nullptr, 10));
    }
  }
  int godkanda = 0, totalt = 0;
  for (const Prov &p : allaProv()) {
    if (loggFil) fprintf(loggFil, "# markering %d %lu\n", totalt + 1, (unsigned long)loggTid);
    Varld v;
    p.forlopp(v);
    loggTid = v.tid + 1000;   // nästa prov börjar efter ett glapp, som när kortet startar om filtren
    bool ok = v.fick == p.vantat && v.fel.empty();
    ++totalt;
    if (ok) ++godkanda;
    printf("%s  %s\n", ok ? "ok  " : "FEL ", p.namn);
    printf("      väntat: %s\n", lista(p.vantat).c_str());
    if (v.fick != p.vantat) printf("      fick:   %s\n", lista(v.fick).c_str());
    for (const std::string &f : v.fel) printf("      %s\n", f.c_str());
  }
  if (loggFil) fclose(loggFil);
  printf("\n%d av %d prov godkända.\n", godkanda, totalt);
  return godkanda == totalt ? 0 : 1;
}
