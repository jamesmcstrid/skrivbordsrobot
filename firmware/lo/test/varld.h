// En konstgjord värld för proven av kedjan och takten.
//
// Tre delar, alla i mikrosekunder:
//
// 1. Världen: Lo på bordet, i handen eller på sidan, och ett finger. Rörelsen
//    ges som funktioner av tiden, som i sinnen-prov.cpp, men i kontinuerlig tid.
//
// 2. Sensorn: QMI8658C som rorelsesensor.cpp ställer in den. Nya värden 940
//    gånger per sekund, ett lågpassfilter på 25 Hz (2,66 % av 940 Hz, första
//    ordningen: databladet säger inte vilken ordning filtret har), brus och en
//    nollpunkt i gyrot, och talen avrundade till sensorns steg. En läsning tar
//    LAS_US. Varje byte tas ur det värde som ligger i registret just när den
//    byten läses, så en läsning kan bli halvläst som på kortet
//    (sensorlasning.h).
//
// 3. Värden: slingan i main.cpp, med uppskattade tider för pekytan, modellen
//    och varje band (Kostnad). Tre sätt att läsa sensorn:
//    - Lasning::lo: som main.cpp. Varje varv, efter pekytan och mellan banden.
//    - Lasning::enPerBild: en gång per bild, i början av bilden.
//    - Lasning::ideal: exakt var 10:e millisekund och utan att ta tid, som om
//      läsningen gick av sig själv. Jämförelse.
//
// Händelserna går genom uppfattning, koppling och beteende precis som på
// kortet. Bara tangenterna, skärmen och I2C saknas.
//
// Med huvudPa går också huvudet som i main.cpp: huvud::bild före
// koppling::bild, och sensorn får huvud::ror() som flaggan i B15. Servona är
// tillåtna. Världen märker inte huvudets rörelse: sensorn ser bara det som
// Rorelse säger. Det som provas är att B15 spärrar knuff och lyft medan
// servona rör sig, och vad det gör med händelserna.
//
// Släckt läge (slackt, B39) går också som i main.cpp: tre snabba tryck räknas
// på fingrets råa prov före uppfattning::pek, sinnen får inget finger medan Lo
// är släckt, och servona är inte tillåtna då.
//
// Livet (liv, B40, B41) går som i main.cpp, efter uppfattning::bild och före
// huvudet: buden som kommit sedan förra bilden, klockan och minnet. Utan
// klocka (klockaStart under 0) och utan bud är dygnet och buden tysta.
// Minnet finns alltid, men sparas ingenstans om inte provet ger en lagring
// med liv::start.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "ansikte.h"
#include "beteende.h"
#include "huvud.h"
#include "koppling.h"
#include "liv.h"
#include "sensorlasning.h"
#include "sinnen.h"
#include "slackt.h"
#include "uppfattning.h"

namespace varld {

constexpr float PI = 3.14159265f;

struct V3 {
  float x, y, z;
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 kors(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline V3 norm(V3 a) { return a * (1.0f / std::sqrt(dot(a, a))); }
// Vrider v runt axeln (enhetsvektor) med vinkeln i grader.
inline V3 vrid(V3 v, V3 axel, float grader) {
  float t = grader * PI / 180.0f, c = std::cos(t), s = std::sin(t);
  return v * c + kors(axel, v) * s + axel * (dot(axel, v) * (1.0f - c));
}

// Upprätt läge i sensorns axlar. y ligger med flit exakt på en gräns mellan
// två höga byte (-0,9375 g = -3840 steg = -15 · 256), och gyrots nollpunkt på
// z är 0. Där blir halvlästa värden som vanligast.
const V3 UPP = norm({0.15f, -0.9375f, 0.314f});
const V3 LUTAXEL = norm(kors(UPP, {0.0f, 0.0f, 1.0f}));
const V3 SIDAXEL = norm(kors(UPP, LUTAXEL));
const V3 VRIDAXEL = UPP;

enum class Lasning { lo, enPerBild, ideal };

inline const char *namn(Lasning l) {
  switch (l) {
    case Lasning::lo: return "som firmware/lo";
    case Lasning::enPerBild: return "en gång per bild";
    case Lasning::ideal: return "exakt 100 per sekund";
  }
  return "";
}

// Uppskattade tider på kortet. Inget av det är mätt.
struct Kostnad {
  uint32_t lasUs = 1450;       // tolv byte i 100 kHz med adress och register, se sensorlasning.h
  uint32_t pekUs = 1500;       // pekytan. Sensortestet mäter det som "pek max"
  uint32_t modellUs = 400;     // uppfattning, beteende och ansiktets steg
  float ritaUsPerRad = 7.8f;   // 3,2 ms för en hel bild, animeringstestets gissning
  float skickaUsPerRad = 41.2f;   // 412 · 2 byte i QSPI 40 MHz (Display_SPD2010.h), 20 MB/s
  uint32_t hickaVartUs = 5000000;   // var femte sekund ...
  uint32_t hickaUs = 20000;         // ... står slingan still i 20 ms, som om seriell utskrift väntar
};

constexpr uint32_t BILD_US = 1000000u / 30u;
constexpr uint32_t PEK_MELLANRUM_US = 30000;
constexpr double TICK_US = 1000000.0 / 940.0;   // sensorns takt
constexpr float LPF_HZ = 25.0f;

// En rörelse: vinkeln runt axeln och den extra accelerationen som funktion av
// tiden sedan rörelsen började.
struct Rorelse {
  V3 axel = {0, 0, 1};
  std::function<void(float tau, V3 &extra, float &vinkel, float &fart)> f;
  float darr = 0.0f;   // g, slumpvis skakning ovanpå
};

struct Handelse {
  std::string namn;   // beteendets namn: Klapp, Peta, Knuff, ...
  double sek;         // när den nådde beteendet
};

class Sim;
inline Sim *&aktiv() {
  static Sim *s = nullptr;
  return s;
}

class Sim {
 public:
  Lasning lasning = Lasning::lo;
  Kostnad kostnad;
  bool sensorFinns = true;
  bool sensorSvarar = true;   // false: varje läsning misslyckas
  bool servo = false;          // B15-flaggan för hand
  bool huvudPa = false;        // huvudet går som i main.cpp, se överst
  float brusA = 0.006f;   // g före filtret, cirka 0,0017 g efter. Ungefär dubbelt databladets brus
  float brusG = 0.3f;     // grader/s före filtret, cirka 0,085 efter
  V3 bias = {1.2f, -0.7f, 0.0f};

  std::vector<Handelse> fick;   // händelser från sinnen som nådde beteendet
  std::vector<std::string> fel;
  int tappadeRader = 0;         // gånger uppfattning sa att sensorn är borta
  int slacktByten = 0;          // gånger ett trippeltryck bytte mellan släckt och tänd
  // Livet (liv). Klockan: klockslaget när världen börjar, i sekunder sedan
  // midnatt. Under 0: ingen klocka, som utan Wi-Fi.
  double klockaStart = -1.0;
  uint32_t dagStart = 2026348u;   // dagens nummer när världen börjar
  std::vector<Handelse> annat;    // händelser som inte kom från sinnen: "Klart (utifrån)", "Vaknar till (dygnet)", "Peta (tangent)"
  int slacktBud = 0;              // gånger ett bud släckte eller tände Lo
  int vackningar = 0;             // gånger dygnet väckte Lo
  int sparningar = 0;             // gånger minnet skrevs
  // Läsningarna: antal och tider mellan dem
  long lasningar = 0;
  uint32_t glappMinUs = 0xFFFFFFFFu, glappMaxUs = 0;
  double glappSumma = 0;
  long bilder = 0, helaBilder = 0;
  uint32_t arbeteMaxUs = 0;
  // Anropas efter varje bild, med ansiktets klocka.
  std::function<void(Sim &, float)> vidBild;
  // Byter ut vägen in i sinnen, för att prova utan lagning. Standard: uppfattning::sensor.
  std::function<void(int16_t ra[6], uint32_t mikros)> lasare;

  // mikrosStart: vad micros() visar vid start, för att prova när den slår runt.
  // fas: förskjutning i mikrosekunder mellan bilderna och världen.
  // fas flyttar också bildernas takt och lägger till en bit av en läsperiod
  // i starten (borja), så att stöten hamnar olika mot läsningarna.
  explicit Sim(uint32_t fro, Lasning l = Lasning::lo, uint32_t mikrosStart = 0, uint32_t fas = 0) {
    slump_ = fro ? fro : 1u;
    lasning = l;
    mikrosStart_ = mikrosStart;
    aktiv() = this;
    upp_ = upp0_ = UPP;
    filt_[0] = UPP.x; filt_[1] = UPP.y; filt_[2] = UPP.z;
    filt_[3] = bias.x; filt_[4] = bias.y; filt_[5] = bias.z;
    nuUs_ = fas;
    fas_ = fas;
    nastaTickUs_ = 0;
    for (int i = 0; i < 6; ++i) reg_[i] = kvant(i, filt_[i]);
    historik_.push_back({0.0, {reg_[0], reg_[1], reg_[2], reg_[3], reg_[4], reg_[5]}});
    ansikte::start(fro * 2654435761u + 7u);
    huvud::start();
    koppling::start(fro ^ 0x5A5A5A5Au);
    koppling::vidHandelse(&Sim::lyssna);
    uppfattning::start(mikros(), true);
    slackt::start();
    liv::start(nullptr, fro ^ 0xC3A5C85Cu, 0);
    startad_ = false;
  }

  ~Sim() {
    if (aktiv() == this) aktiv() = nullptr;
  }

  // Som micros() på kortet: slår runt efter 2^32 mikrosekunder.
  uint32_t mikros() const { return static_cast<uint32_t>(static_cast<uint64_t>(nuUs_) + mikrosStart_); }
  double sek() const { return nuUs_ * 1e-6; }
  float ansiktsTid() const { return tid_; }

  // Kör världen i sek sekunder med rörelsen r.
  void spela(float sek, const Rorelse &r) {
    if (!startad_) {
      uppfattning::start(mikros(), sensorFinns);
      forraBild_ = forraPek_ = mikros();
      nastaBild_ = mikros() + fas_ % BILD_US;
      senasteHicka_ = nuUs_;
      startad_ = true;
    }
    framTill(nuUs_);   // världen hinner fram med förra rörelsen
    rorelse_ = r;
    segStart_ = nuUs_;
    upp0_ = upp_;
    double slut = nuUs_ + sek * 1e6;
    while (nuUs_ < slut) varv();
  }

  // Står still så länge att nollpunkt och upprätt läge lärs in: tre sekunder
  // och en bit av en läsperiod som beror på fas.
  void borja() { vila(3.0f + (fas_ % 10007u) * 1e-6f); }

  // Står still tills huvudet har stått still i sek sekunder, högst 20 s. Som
  // någon som väntar tills Lo är stilla innan den knackar eller lyfter: medan
  // servona rör sig, och 0,3 s efter, läses inte knuff och lyft (B15). Efter
  // en rörelse som blicken bad om väntar huvudet minst 6 s innan nästa
  // (rorelse::K.vilaMinst). Utan huvudPa görs inget.
  void vantaPaStilla(float sek = 0.5f) {
    if (!huvudPa) return;
    float stilla = 0.0f, gatt = 0.0f;
    while (stilla < sek && gatt < 20.0f) {
      vila(0.02f);
      gatt += 0.02f;
      stilla = huvud::ror() ? 0.0f : stilla + 0.02f;
    }
  }

  // ---- Rörelser, samma former som i sinnen-prov.cpp ----
  void vila(float sek) {
    Rorelse r;
    r.f = [](float, V3 &e, float &v, float &f) { e = {0, 0, 0}; v = 0; f = 0; };
    spela(sek, r);
  }
  void vrida(V3 axel, float grader, float sek, float darr = 0.0f) {
    Rorelse r;
    r.axel = axel;
    r.darr = darr;
    r.f = [=](float tau, V3 &e, float &v, float &f) {
      float k = tau / sek;
      if (k > 1.0f) k = 1.0f;
      e = {0, 0, 0};
      v = grader * (1.0f - std::cos(PI * k)) * 0.5f;
      f = tau < sek ? grader * PI / (2.0f * sek) * std::sin(PI * k) : 0.0f;
    };
    spela(sek, r);
  }
  // En dämpad stöt, till exempel ett knack i bordet.
  void stot(V3 riktning, float g, float frekvens, float tau0, float sek, float vridning = 0.0f) {
    Rorelse r;
    r.axel = SIDAXEL;
    r.f = [=](float tau, V3 &e, float &v, float &f) {
      float s = std::exp(-tau / tau0) * std::sin(2.0f * PI * frekvens * tau + 0.6f);
      e = riktning * (g * s);
      v = 0;   // så kort att vinkeln inte hinner ändras
      f = vridning * s;
    };
    spela(sek, r);
  }
  // Lyfts eller ställs ner: kraften längs upprätt ökar eller minskar en stund.
  void hissa(float g, float sek) {
    Rorelse r;
    V3 u = upp_;
    r.f = [=](float tau, V3 &e, float &v, float &f) {
      e = u * (tau < sek ? g * std::sin(PI * tau / sek) : 0.0f);
      v = 0;
      f = 0;
    };
    spela(sek, r);
  }
  // Hålls i handen: Lo gungar sakta och darrar lite.
  void baras(float sek, float grader = 10.0f, float frekvens = 0.7f) {
    Rorelse r;
    r.axel = LUTAXEL;
    r.darr = 0.02f;
    r.f = [=](float tau, V3 &e, float &v, float &f) {
      e = {0, 0, 0};
      v = grader * std::sin(2.0f * PI * frekvens * tau);
      f = grader * 2.0f * PI * frekvens * std::cos(2.0f * PI * frekvens * tau);
    };
    spela(sek, r);
  }
  // Skakas fram och tillbaka.
  void skakas(float sek, float g, float frekvens, float grader) {
    Rorelse r;
    r.axel = VRIDAXEL;
    r.f = [=](float tau, V3 &e, float &v, float &f) {
      float fas = 2.0f * PI * frekvens * tau;
      e = LUTAXEL * (g * std::sin(fas));
      v = grader * std::sin(fas);
      f = grader * 2.0f * PI * frekvens * std::cos(fas);
    };
    spela(sek, r);
  }

  // ---- Fingret ----
  void finger(bool nere, float x, float y) {
    fingerFn_ = nullptr;
    fNere_ = nere;
    fx_ = x;
    fy_ = y;
  }
  // Fingret följer en funktion av tiden från nu.
  void fingerSom(std::function<void(float tau, bool &nere, float &x, float &y)> fn) {
    fingerFn_ = fn;
    fingerStart_ = nuUs_;
  }
  void petning(float x, float y, float sek = 0.12f) {
    finger(true, x, y);
    vila(sek);
    finger(false, 0, 0);
  }

  // Ett datagram kommer över nätet. Det når Lo i nästa bild, som på kortet.
  void bud(const std::string &datagram) { budKo_.push_back(datagram); }
  // Millisekunder sedan start, som millis() på kortet.
  uint32_t ms() const { return static_cast<uint32_t>(nuUs_ / 1000.0); }

  // Händelsernas namn, för jämförelser.
  std::vector<std::string> namnen() const {
    std::vector<std::string> v;
    for (const Handelse &h : fick) v.push_back(h.namn);
    return v;
  }

 private:
  // ---- Världen och sensorn ----
  struct Prov {
    double tUs;
    int16_t v[6];
  };

  float brus() {   // normalfördelat, medel 0 och spridning 1
    auto lik = [this]() {
      slump_ = slump_ * 1664525u + 1013904223u;
      return ((slump_ >> 8) + 0.5f) / 16777216.0f;
    };
    float u1 = lik(), u2 = lik();
    return std::sqrt(-2.0f * std::log(u1)) * std::cos(2.0f * PI * u2);
  }

  static int16_t kvant(int i, float v) {
    float steg = i < 3 ? 4096.0f : 32.0f;
    float r = std::round(v * steg);
    if (r > 32767.0f) r = 32767.0f;
    if (r < -32768.0f) r = -32768.0f;
    return static_cast<int16_t>(r);
  }

  // Räknar fram sensorns register till tiden tUs.
  void framTill(double tUs) {
    const float dt = static_cast<float>(TICK_US * 1e-6);
    const float alfa = dt / (1.0f / (2.0f * PI * LPF_HZ) + dt);
    while (nastaTickUs_ <= tUs) {
      float tau = static_cast<float>((nastaTickUs_ - segStart_) * 1e-6);
      if (tau < 0) tau = 0;
      V3 extra = {0, 0, 0};
      float vinkel = 0, fart = 0;
      if (rorelse_.f) rorelse_.f(tau, extra, vinkel, fart);
      upp_ = vrid(upp0_, rorelse_.axel, vinkel);
      V3 w = rorelse_.axel * fart;
      V3 a = upp_ + extra + V3{brus(), brus(), brus()} * (rorelse_.darr + brusA);
      V3 g = w + bias + V3{brus(), brus(), brus()} * brusG;
      const float raa[6] = {a.x, a.y, a.z, g.x, g.y, g.z};
      Prov p;
      p.tUs = nastaTickUs_;
      for (int i = 0; i < 6; ++i) {
        filt_[i] += alfa * (raa[i] - filt_[i]);
        p.v[i] = kvant(i, filt_[i]);
      }
      historik_.push_back(p);
      if (historik_.size() > 16) historik_.erase(historik_.begin());
      nastaTickUs_ += TICK_US;
    }
  }

  // Registrets värde vid tiden tUs: det senaste provet före den.
  const int16_t *registret(double tUs) const {
    for (size_t i = historik_.size(); i-- > 0;)
      if (historik_[i].tUs <= tUs) return historik_[i].v;
    return historik_.front().v;
  }

  // Tolv byte, låg byte först, som rorelsesensor::lasRa. Varje byte ur
  // registret som det är när just den byten läses.
  void bytes(double t0, bool tarTid, int16_t ra[6]) {
    framTill(t0 + (tarTid ? kostnad.lasUs : 0));
    for (int i = 0; i < 6; ++i) {
      double tL = tarTid ? t0 + 300.0 + 90.0 * (2 * i) : t0;
      double tH = tarTid ? t0 + 300.0 + 90.0 * (2 * i + 1) : t0;
      uint16_t lag = static_cast<uint16_t>(registret(tL)[i]) & 0xFFu;
      uint16_t hog = static_cast<uint16_t>(registret(tH)[i]) & 0xFF00u;
      ra[i] = static_cast<int16_t>(hog | lag);
    }
  }

  // En läsning, som lasSensorOmDags i main.cpp.
  void lasNu(bool tarTid) {
    const double t0 = nuUs_;
    const uint32_t mik = mikros();
    if (!sensorSvarar) {
      if (uppfattning::sensorFel()) ++tappadeRader;
      if (tarTid) nuUs_ += kostnad.lasUs;
      return;
    }
    double slut = t0 + (tarTid ? kostnad.lasUs : 0);
    int16_t ra[6];
    bytes(t0, tarTid, ra);
    int16_t igen[6];
    bool omlast = false;
    if (!lasare && uppfattning::behoverOmlasning(ra)) {   // som lasSensorOmDags i main.cpp
      bytes(slut, tarTid, igen);
      slut += tarTid ? kostnad.lasUs : 0;
      omlast = true;
    }
    if (lasningar > 0) {
      uint32_t g = static_cast<uint32_t>(t0 - forraLasning_);
      if (g < glappMinUs) glappMinUs = g;
      if (g > glappMaxUs) glappMaxUs = g;
      glappSumma += g;
    }
    forraLasning_ = t0;
    ++lasningar;
    if (lasare) lasare(ra, mik);
    else uppfattning::sensor(ra, omlast ? igen : nullptr, mik, servo || (huvudPa && huvud::ror()));
    nuUs_ = slut;
  }

  // Som lasSensorOmDags i main.cpp.
  void lasOmDags() {
    if (lasning != Lasning::lo) return;
    if (uppfattning::dags(mikros())) lasNu(true);
  }

  // Tiden går us mikrosekunder. Läser exakt var 10:e ms i läget ideal.
  void ga(double us) {
    double mal = nuUs_ + us;
    if (lasning == Lasning::ideal && sensorFinns) {
      while (nastaIdeal_ <= mal) {
        if (nastaIdeal_ >= nuUs_) {
          nuUs_ = nastaIdeal_;
          lasNu(false);
        }
        nastaIdeal_ += 10000.0;
      }
    }
    nuUs_ = mal;
  }

  // Ett varv i loop(), som i main.cpp.
  void varv() {
    lasOmDags();
    uint32_t t0 = mikros();
    int32_t kvar = static_cast<int32_t>(nastaBild_ - t0);
    if (kvar > 0) {
      ga(kvar > 2000 ? 1000 : 20);
      return;
    }
    nastaBild_ += BILD_US;
    if (static_cast<int32_t>(t0 - nastaBild_) > 0) nastaBild_ = t0 + BILD_US;
    const double start = nuUs_;
    float dt = static_cast<float>(t0 - forraBild_) * 0.000001f;
    forraBild_ = t0;
    if (dt > 0.2f) dt = 0.2f;
    tid_ = ansikte::framat(tid_, dt);

    if (lasning == Lasning::enPerBild && sensorFinns) lasNu(true);

    if (t0 - forraPek_ >= PEK_MELLANRUM_US) {
      forraPek_ = t0;
      ga(kostnad.pekUs);
      bool nere = fNere_;
      float x = fx_, y = fy_;
      if (fingerFn_) fingerFn_(static_cast<float>((nuUs_ - fingerStart_) * 1e-6), nere, x, y);
      // Som i main.cpp: trippeltrycket räknas före sinnen, och släckt får sinnen inget finger.
      if (slackt::pek(nere, x, y, static_cast<uint32_t>(nuUs_ / 1000.0))) ++slacktByten;
      uppfattning::pek(nere && !slackt::ar(), x, y, mikros());
      lasOmDags();
    }

    uppfattning::bild(tid_);
    // Livet, som i main.cpp: högst fyra datagram per bild, kapade till bufferten där, sedan klockan.
    const uint32_t nuMs = ms();
    for (int i = 0; i < 4 && !budKo_.empty(); ++i) {
      std::string d = budKo_.front();
      budKo_.erase(budKo_.begin());
      if (d.size() > static_cast<size_t>(bud::LANGST + 8)) d.resize(static_cast<size_t>(bud::LANGST + 8));
      if (d.empty()) break;   // ett tomt datagram ger längden 0, och slingan i main.cpp bryter
      liv::Kom k = liv::datagram(reinterpret_cast<const uint8_t *>(d.data()), static_cast<int>(d.size()), nuMs, tid_);
      if (k.slacktBytt) ++slacktBud;
    }
    liv::Klocka klocka;
    if (klockaStart >= 0.0) {
      double sek = klockaStart + nuUs_ * 1e-6;
      klocka.sekunder = static_cast<float>(std::fmod(sek, 86400.0));
      klocka.dag = dagStart + static_cast<uint32_t>(sek / 86400.0);
    }
    liv::Ut livet = liv::bild(tid_, dt, klocka, nuMs);
    if (livet.vaknade) ++vackningar;
    if (livet.sparade) ++sparningar;
    if (huvudPa) huvud::bild(tid_, dt, !slackt::ar());   // som i main.cpp. Pulsen går ingenstans
    koppling::bild(tid_, dt);
    ga(kostnad.modellUs);
    int y0 = 0, rader = 0, summa = 0;
    while (ansikte::nastaBand(20, &y0, &rader)) {
      ansikte::ritaRader(y0, rader, buf_);
      ga(rader * (kostnad.ritaUsPerRad + kostnad.skickaUsPerRad));
      lasOmDags();
      summa += rader;
    }
    if (summa >= ansikte::HOJD) ++helaBilder;
    if (nuUs_ - senasteHicka_ >= kostnad.hickaVartUs) {
      senasteHicka_ = nuUs_;
      ga(kostnad.hickaUs);
    }
    uint32_t arbete = static_cast<uint32_t>(nuUs_ - start);
    if (arbete > arbeteMaxUs) arbeteMaxUs = arbete;
    ++bilder;
    if (vidBild) vidBild(*this, tid_);
  }

  static void lyssna(beteende::Handelse h, const beteende::Svar &svar) {
    huvud::reaktion(svar.reaktion);   // som vidHandelse i main.cpp
    bool sinnen = uppfattning::franSinnen();
    liv::vidHandelse(h, sinnen);
    Sim *s = aktiv();
    if (s == nullptr) return;
    if (sinnen) {
      s->fick.push_back({beteende::namn(h), s->sek()});
    } else {
      const char *varifran = liv::kalla() != nullptr ? liv::kalla() : "tangent";
      s->annat.push_back({std::string(beteende::namn(h)) + " (" + varifran + ")", s->sek()});
    }
  }

  uint32_t slump_ = 1, fas_ = 0;
  uint32_t mikrosStart_ = 0;
  double nuUs_ = 0, nastaTickUs_ = 0, segStart_ = 0, nastaIdeal_ = 0, forraLasning_ = 0, senasteHicka_ = 0;
  double fingerStart_ = 0;
  bool startad_ = false;
  Rorelse rorelse_;
  V3 upp_, upp0_;
  float filt_[6];
  int16_t reg_[6];
  std::vector<Prov> historik_;
  bool fNere_ = false;
  float fx_ = 0, fy_ = 0;
  std::function<void(float, bool &, float &, float &)> fingerFn_;
  std::vector<std::string> budKo_;   // datagram som väntar på nästa bild
  uint32_t forraBild_ = 0, nastaBild_ = 0, forraPek_ = 0;
  float tid_ = 0.0f;
  uint16_t buf_[ansikte::BREDD * 20];
};

inline std::string lista(const std::vector<std::string> &h) {
  if (h.empty()) return "(inga)";
  std::string s;
  for (size_t i = 0; i < h.size(); ++i) s += (i ? ", " : "") + h[i];
  return s;
}

}  // namespace varld
