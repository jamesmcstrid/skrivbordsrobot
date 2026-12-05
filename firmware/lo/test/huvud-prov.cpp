// Prov på datorn: kopplingen mellan beteendet och servona (modulen huvud).
//
// Kör huvud, rorelse, servo, ansikte, koppling och beteende som main.cpp gör,
// en bild var 30:e sekund, och låtsas vara limmet mot LEDC (lim-ledc): ett
// "kort" som noterar när servona kopplas in och vilka pulser som skickas.
//
// Del 1  Säkert läge: servona kopplas aldrig in och ingen puls skickas, hur
//        mycket som än händer. Ansiktet ritas som utan huvud.
// Del 2  Start utan ryck: servona väntar på sensorn (högst 10 s), och första
//        pulsen ligger där huvudet står, också när lutningen mätts.
// Del 3  Hållningen: varje uttryck som beteendet kan välja ger huvudets
//        hållning, i servona och på skärmen.
// Del 4  Från beteendet: petningar ger Skeptisk och huvudet vänds bort, en
//        knuff får Lo att hoppa till och huvudet följer blicken.
// Del 5  Tio minuter med händelser: rörelsen går mjukt, servonRor (huvud::ror)
//        är sann när servona rör sig, inga pulser medan Lo ligger, och
//        gränserna håller. Hur stor del av tiden servona har puls.
// Del 6  Beröring: servona håller emot medan fingret ligger, och släpps sedan.
// Del 7  Spärr efter start: pulsen bort direkt, och tillbaka.
// Del 8  Vilda värden in: inga pulser utanför mjukvarugränsen, ingen puls
//        när servona inte är tillåtna eller Lo ligger.
//
// Bygg och kör: make huvud (i den här mappen).

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

#include "ansikte.h"
#include "beteende.h"
#include "huvud.h"
#include "koppling.h"
#include "rorelse.h"
#include "servo.h"
#include "uppfattning.h"

namespace {

constexpr float BILD = 1.0f / 30.0f;
int fel = 0;

void krav(bool ok, const char *text) {
  printf("  %s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}

uint32_t fro = 4711u;
float slump() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}
float slump(float a, float b) { return a + slump() * (b - a); }

// Limmet, låtsat: det som main.cpp skickar till lim::start och lim::puls.
struct Kort {
  int kopplingar = 0;          // gånger lim::start anropades
  long pulserForeStart = 0;    // pulser som skickades innan servona kopplats in (ska vara 0)
  long skickade = 0;           // bilder med pulsen skickad
  int steg[2] = {0, 0};        // senast skickade puls
};
Kort kort;
float t = 0.0f;   // ansiktets klocka

void tillKort(const huvud::Ut &u) {
  if (u.kopplaIn) ++kort.kopplingar;
  if (u.skicka) {
    if (kort.kopplingar == 0) ++kort.pulserForeStart;
    ++kort.skickade;
    kort.steg[0] = u.steg[0];
    kort.steg[1] = u.steg[1];
  }
}

void lyssna(beteende::Handelse, const beteende::Svar &s) { huvud::reaktion(s.reaktion); }

// Som setup() i main.cpp, utan sensor: sinnen säger då redo direkt.
void borja(uint32_t f) {
  t = 0.0f;
  kort = Kort();
  ansikte::start(f);
  huvud::start();
  koppling::start(f ^ 0x5A5A5A5Au);
  koppling::vidHandelse(lyssna);
  uppfattning::start(0, false);
}

// En bild som i loop(): huvud före koppling::bild.
huvud::Ut bildLo(bool tillatna) {
  huvud::Ut u = huvud::bild(t, BILD, tillatna);
  tillKort(u);
  koppling::bild(t, BILD);
  t += BILD;
  return u;
}

// En bild med egna värden in. Ansiktet tar sitt steg utan beteendet.
huvud::Ut bildIn(huvud::In in, float dt = BILD) {
  in.t = t;
  in.dt = dt;
  huvud::Ut u = huvud::bild(in);
  tillKort(u);
  float d = dt > 0.0f && dt < 1.0f ? dt : 0.0f;
  ansikte::steg(t, d);
  t += d;
  return u;
}

float klamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

// Ritas blicken utan förskjutning? Då är ansiktet som utan huvud.
bool utanForskjutning() {
  float bx, by, rx, ry;
  ansikte::blickNu(&bx, &by);
  ansikte::blickPaSkarmen(&rx, &ry);
  return std::fabs(rx - klamp(bx, -24.0f, 24.0f)) < 1e-4f && std::fabs(ry - klamp(by, -15.0f, 15.0f)) < 1e-4f;
}

const int TILL_RORELSE[beteende::ANTAL_UTTRYCK] = {
    rorelse::VAKEN, rorelse::NYFIKEN, rorelse::GLAD, rorelse::FORVANAD, rorelse::SKEPTISK,
    rorelse::TROTT, rorelse::GRATER, rorelse::SVETTAS, rorelse::SOVER};

beteende::Handelse slumpHandelse() {
  float v = slump();
  if (v < 0.35f) return beteende::PETA;
  if (v < 0.65f) return beteende::KLAPP;
  if (v < 0.85f) return beteende::KNUFF;
  return beteende::SKAKA;
}

int stegMin(int i) {
  int a = servo::stegFor(i, servo::K.mjukMin[i]), b = servo::stegFor(i, servo::K.mjukMax[i]);
  return a < b ? a : b;
}
int stegMax(int i) {
  int a = servo::stegFor(i, servo::K.mjukMin[i]), b = servo::stegFor(i, servo::K.mjukMax[i]);
  return a > b ? a : b;
}

// ---------------------------------------------------------------- del 1

void del1() {
  printf("Del 1: säkert läge\n");
  borja(1);
  bool rorde = false, utan = true, sparrat = true;
  for (int i = 0; i < 60 * 30; ++i) {
    if (i % 60 == 30) koppling::handelse(slumpHandelse(), t);
    if (i == 900) koppling::handelse(beteende::VALT, t);
    if (i == 1000) koppling::handelse(beteende::UPP, t);
    bildLo(false);
    if (huvud::ror()) rorde = true;
    if (!utanForskjutning()) utan = false;
    if (huvud::lage() != huvud::Lage::sparrat) sparrat = false;
  }
  krav(kort.kopplingar == 0 && kort.skickade == 0,
       "en minut med händelser: servona kopplas aldrig in och ingen puls skickas (servostiften rörs inte)");
  krav(!rorde && sparrat, "huvud::ror är falsk hela tiden, och läget är spärrat");
  krav(utan, "ansiktet ritas utan förskjutning av blicken, som utan huvud");
}

// ---------------------------------------------------------------- del 2

void del2() {
  printf("Del 2: start utan ryck\n");
  huvud::In in;
  in.tillatna = true;

  borja(2);
  int kopplatVid = -1;
  for (int i = 0; i < 300; ++i) {
    in.sensorRedo = i >= 150;
    huvud::Ut u = bildIn(in);
    if (u.kopplaIn && kopplatVid < 0) kopplatVid = i;
  }
  krav(kopplatVid == 150 && kort.kopplingar == 1 && kort.pulserForeStart == 0,
       "servona väntar på sensorn: inkopplade i den bild sensorn blir redo, en gång, och ingen puls före");

  borja(3);
  in.sensorRedo = false;
  kopplatVid = -1;
  for (int i = 0; i < 400; ++i) {
    huvud::Ut u = bildIn(in);
    if (u.kopplaIn && kopplatVid < 0) kopplatVid = i;
  }
  float tid = (kopplatVid + 1) * BILD;
  char text[160];
  snprintf(text, sizeof(text), "utan sensor som blir redo startar servona efter %.2f s (högst 10 s)", tid);
  krav(kopplatVid > 0 && std::fabs(tid - huvud::K.startVantaMax) < 0.05f, text);

  // Från vila, med blicken rakt fram: inget att göra, ingen puls. Sedan Nyfiken.
  borja(4);
  ansikte::blickMal(true, 0.0f, 0.0f);
  in.sensorRedo = true;
  in.uttryck = beteende::VAKEN;
  bool tystIVila = true;
  for (int i = 0; i < 90; ++i) {
    bildIn(in);
    if (kort.steg[0] != 0 || kort.steg[1] != 0) tystIVila = false;
  }
  krav(tystIVila, "Vaken med blicken rakt fram efter start: huvudet står i viloläget, ingen puls");
  in.uttryck = beteende::NYFIKEN;
  int forstaLut = 0, vridPuls = 0;
  for (int i = 0; i < 150; ++i) {
    bildIn(in);
    if (forstaLut == 0 && kort.steg[1] != 0) forstaLut = kort.steg[1];
    if (kort.steg[0] != 0) ++vridPuls;
  }
  int vantat = servo::stegFor(servo::LUT, servo::K.vila[servo::LUT]);
  snprintf(text, sizeof(text), "Nyfiken: första pulsen till lutservot %d steg, där huvudet står (viloläget, %d steg)", forstaLut, vantat);
  krav(std::abs(forstaLut - vantat) <= 1, text);
  krav(vridPuls == 0, "vridservot får ingen puls när vridningen inte ska ändras");

  borja(5);
  ansikte::blickMal(true, 0.0f, 0.0f);
  huvud::mattLutning(4.0f);
  in.uttryck = beteende::NYFIKEN;
  forstaLut = 0;
  for (int i = 0; i < 300; ++i) {
    bildIn(in);
    if (forstaLut == 0 && kort.steg[1] != 0) forstaLut = kort.steg[1];
  }
  vantat = servo::stegFor(servo::LUT, 4.0f);
  snprintf(text, sizeof(text), "med lutningen mätt till 4 grader: första pulsen %d steg (4 grader: %d), och huvudet når 16 grader (%.2f)",
           forstaLut, vantat, (double)servo::lage(servo::LUT).vinkel);
  krav(std::abs(forstaLut - vantat) <= 1 && std::fabs(servo::lage(servo::LUT).vinkel - 16.0f) < 1e-3f, text);
}

// ---------------------------------------------------------------- del 3

void del3() {
  printf("Del 3: hållningen per uttryck, med blicken rakt fram\n");
  borja(6);
  ansikte::blickMal(true, 0.0f, 0.0f);
  huvud::In in;
  in.tillatna = true;
  in.sensorRedo = true;
  bool alla = true;
  char rad[600] = "";
  int n = 0;
  for (int id = 0; id < beteende::ANTAL_UTTRYCK; ++id) {
    in.uttryck = beteende::VAKEN;
    for (int i = 0; i < 240; ++i) bildIn(in);
    in.uttryck = id;
    for (int i = 0; i < 240; ++i) bildIn(in);
    const rorelse::Hallning &h = rorelse::HALLNING[TILL_RORELSE[id]];
    float v = servo::lage(servo::VRID).vinkel, l = servo::lage(servo::LUT).vinkel, s = ansikte::lutningNu();
    bool ok = std::fabs(v - h.vrid) < 1e-3f && std::fabs(l - h.lut) < 1e-3f && std::fabs(s - h.sned) < 0.05f &&
              !servo::harPuls();
    if (!ok) alla = false;
    n += snprintf(rad + n, sizeof(rad) - n, "%s%s %.0f/%.0f/%.0f", id ? ", " : "", beteende::namn((beteende::Uttryck)id),
                  (double)v, (double)l, (double)s);
  }
  printf("  vrid/lut/sned efter 8 s: %s\n", rad);
  krav(alla, "alla nio uttryck: servona står i uttryckets hållning, ansiktet lutar som hållningen, och pulsen är borta");
}

// ---------------------------------------------------------------- del 4

void del4() {
  printf("Del 4: från beteendet\n");
  borja(7);
  for (int i = 0; i < 120; ++i) bildLo(true);
  bool skeptisk = false;
  float minVrid = 0.0f;
  for (int k = 0; k < 4; ++k) {
    koppling::handelse(beteende::PETA, t);
    for (int i = 0; i < 45; ++i) bildLo(true);
  }
  for (int i = 0; i < 300; ++i) {
    bildLo(true);
    if (koppling::uttryck() == beteende::SKEPTISK) {
      skeptisk = true;
      if (servo::lage(servo::VRID).vinkel < minVrid) minVrid = servo::lage(servo::VRID).vinkel;
    }
  }
  char text[200];
  snprintf(text, sizeof(text), "fyra petningar: beteendet väljer Skeptisk, och huvudet vänds bort till %.1f grader (hållningen -12, blandad efter styrkan, och blicken)",
           (double)minVrid);
  krav(skeptisk && minVrid < -4.0f, text);

  // Blicken hålls rakt fram i 8 s, så att huvudet står still och har vilat. Sedan en knuff.
  borja(8);
  ansikte::blickMal(true, 0.0f, 0.0f);
  for (int i = 0; i < 240; ++i) bildLo(true);
  ansikte::blickMal(false, 0.0f, 0.0f);
  bool stillaFore = !huvud::ror() && !servo::harPuls();
  float lut0 = servo::lage(servo::LUT).vinkel, vrid0 = servo::lage(servo::VRID).vinkel;
  koppling::handelse(beteende::KNUFF, t);
  float start = -1.0f, lutMax = lut0, ogonVidStart = 0.0f;
  for (int i = 0; i < 60; ++i) {
    bildLo(true);
    float l = servo::lage(servo::LUT).vinkel, v = servo::lage(servo::VRID).vinkel;
    if (start < 0.0f && (l != lut0 || v != vrid0)) {
      start = (i + 1) * BILD;
      float bx, by;
      ansikte::blickNu(&bx, &by);
      ogonVidStart = bx;
    }
    if (l > lutMax) lutMax = l;
  }
  snprintf(text, sizeof(text), "knuff: Lo hoppar till, huvudet börjar röra sig efter %.2f s (0,1 till 0,3), lutningen upp till %.1f grader",
           (double)start, (double)lutMax);
  krav(stillaFore && start > 0.1f && start < 0.3f && lutMax > 15.0f, text);
  snprintf(text, sizeof(text), "blicken leder: ögonen står redan %.1f bildpunkter åt sidan när huvudet börjar röra sig", (double)ogonVidStart);
  krav(std::fabs(ogonVidStart) >= 10.0f, text);
}

// ---------------------------------------------------------------- del 5

void del5() {
  printf("Del 5: tio minuter med händelser, med beteendet och blicken som i Lo\n");
  borja(9);
  const servo::Konstanter &SK = servo::K;
  float vPrev[2], fPrev[2];
  bool pPrev[2];
  for (int i = 0; i < 2; ++i) {
    vPrev[i] = servo::lage(i).vinkel;
    fPrev[i] = 0.0f;
    pPrev[i] = false;
  }
  long bilder = 0, medPuls = 0, rorelser = 0, utanRor = 0, hopp = 0, ryck = 0, pulsHopp = 0, liggande = 0, pulsLiggande = 0;
  long utanforOmrade = 0, utanforPuls = 0, snedFor = 0, accFor = 0;
  float fartMax = 0.0f;
  bool ligger = false;
  double nasta = 20.0;
  for (int b = 0; b < 600 * 30; ++b) {
    double sek = b * (double)BILD;
    if (sek >= nasta) {
      if (ligger) {
        koppling::handelse(beteende::UPP, t);
        ligger = false;
      } else if (slump() < 0.25f) {
        koppling::handelse(beteende::VALT, t);
        ligger = true;
      } else {
        koppling::handelse(slumpHandelse(), t);
      }
      nasta = sek + (ligger ? 5.0 : slump(5.0f, 35.0f));
    }
    bool rorFore = huvud::ror();
    huvud::Ut u = bildLo(true);
    bool rorEfter = huvud::ror();
    ++bilder;
    if (u.steg[0] || u.steg[1]) ++medPuls;
    bool valt = beteende::tillstand().valt;
    if (valt) {
      ++liggande;
      if (u.steg[0] || u.steg[1] || rorEfter) ++pulsLiggande;
    }
    if (std::fabs(ansikte::lutningNu()) > ansikte::LUTNING_MAX + 1e-4f) ++snedFor;
    bool rorde = false;
    for (int i = 0; i < 2; ++i) {
      servo::Lage l = servo::lage(i);
      float dv = std::fabs(l.vinkel - vPrev[i]);
      if (dv > 1e-6f) rorde = true;
      if (dv > SK.maxFart[i] * BILD * 1.001f + 1e-4f) ++hopp;
      if (pPrev[i] && l.puls && std::fabs(l.fart - fPrev[i]) > SK.acc[i] * BILD * 1.001f + 1e-3f) ++accFor;
      if (std::fabs(l.fart) / SK.maxFart[i] > fartMax) fartMax = std::fabs(l.fart) / SK.maxFart[i];
      if (!pPrev[i] && u.steg[i] != 0 && std::abs(u.steg[i] - servo::stegFor(i, vPrev[i])) > 1) ++ryck;
      if (pPrev[i] && u.steg[i] != 0) {
        float stegPerGrad = SK.usPerGrad[i] * SK.stegPerPeriod / SK.periodUs;
        if (std::abs(u.steg[i] - servo::stegFor(i, vPrev[i])) > (int)(SK.maxFart[i] * BILD * stegPerGrad) + 2) ++pulsHopp;
      }
      if (l.vinkel < SK.omradeMin[i] - 1e-3f || l.vinkel > SK.omradeMax[i] + 1e-3f) ++utanforOmrade;
      if (u.steg[i] != 0 && (u.steg[i] < stegMin(i) || u.steg[i] > stegMax(i))) ++utanforPuls;
      vPrev[i] = l.vinkel;
      fPrev[i] = l.fart;
      pPrev[i] = l.puls;
    }
    if (rorde) {
      ++rorelser;
      if (!rorFore && !rorEfter) ++utanRor;
    }
  }
  char text[220];
  printf("  %ld bilder, %ld med rörelse, %ld liggande. Puls %.1f %% av tiden. Högst %.0f %% av högsta farten.\n", bilder, rorelser,
         liggande, 100.0 * medPuls / bilder, 100.0 * fartMax);
  krav(rorelser > 300, "huvudet rör sig många gånger under de tio minuterna");
  krav(hopp == 0 && accFor == 0 && fartMax <= 1.0f + 1e-4f, "mjukt: farten och accelerationen överskrids aldrig, och läget hoppar aldrig");
  snprintf(text, sizeof(text), "ingen puls rycker: första pulsen efter släpp där huvudet stod (%ld fel), och pulsen följer läget (%ld fel)",
           ryck, pulsHopp);
  krav(ryck == 0 && pulsHopp == 0, text);
  snprintf(text, sizeof(text), "servonRor (huvud::ror) är sann före eller efter varje bild där servona rörde sig (%ld bilder utan)", utanRor);
  krav(utanRor == 0, text);
  snprintf(text, sizeof(text), "medan Lo ligger: ingen puls och ingen rörelse (%ld av %ld bilder fel)", pulsLiggande, liggande);
  krav(liggande > 100 && pulsLiggande == 0, text);
  krav(utanforOmrade == 0 && utanforPuls == 0 && snedFor == 0,
       "gränserna: vinklarna inom det programmet använder, pulsen inom mjukvarugränsen, ansiktet högst 12 grader på sned");
  krav(medPuls < bilder / 4, "servona har puls mindre än en fjärdedel av tiden (B14)");
}

// ---------------------------------------------------------------- del 6

void del6() {
  printf("Del 6: beröring\n");
  borja(10);
  ansikte::blickMal(true, 0.0f, 0.0f);
  huvud::In in;
  in.tillatna = true;
  in.sensorRedo = true;
  for (int i = 0; i < 60; ++i) bildIn(in);
  in.beroring = true;
  bool haller = true;
  bildIn(in);
  for (int i = 0; i < 90; ++i) {
    in.uttryck = i < 45 ? beteende::NYFIKEN : beteende::GLAD;   // ett nytt uttryck flyttar inte huvudet medan fingret ligger
    bildIn(in);
    if (kort.steg[0] == 0 || kort.steg[1] == 0 || huvud::ror()) haller = false;
  }
  krav(haller, "ett finger på skärmen: båda servona får puls och håller emot, och huvudet rör sig inte");
  in.beroring = false;
  int slappt = -1;
  for (int i = 0; i < 300 && slappt < 0; ++i) {
    in.uttryck = beteende::VAKEN;
    bildIn(in);
    if (kort.steg[0] == 0 && kort.steg[1] == 0) slappt = i;
  }
  krav(slappt >= 0, "när fingret släpper släpps servona igen");
}

// ---------------------------------------------------------------- del 7

void del7() {
  printf("Del 7: spärr efter start\n");
  borja(11);
  ansikte::blickMal(true, 0.0f, 0.0f);
  huvud::In in;
  in.tillatna = true;
  in.sensorRedo = true;
  in.uttryck = beteende::NYFIKEN;
  int i = 0;
  for (; i < 300 && !huvud::ror(); ++i) bildIn(in);
  for (int k = 0; k < 5; ++k) bildIn(in);
  bool rorde = huvud::ror();
  in.tillatna = false;
  huvud::Ut u = bildIn(in);
  krav(rorde && u.skicka && u.steg[0] == 0 && u.steg[1] == 0 && !huvud::ror() && huvud::lage() == huvud::Lage::sparrat,
       "skyddet tar tillbaka servona mitt i en rörelse: pulsen är 0 i samma bild, ingen rörelse");
  bool tyst = true;
  for (int k = 0; k < 90; ++k) {
    u = bildIn(in);
    if (u.steg[0] || u.steg[1] || huvud::ror()) tyst = false;
  }
  krav(tyst && utanForskjutning(), "så länge spärren gäller: ingen puls, och ansiktet ritas som utan huvud");
  in.tillatna = true;
  in.uttryck = beteende::SOVER;
  for (int k = 0; k < 300; ++k) bildIn(in);
  krav(huvud::lage() == huvud::Lage::gar && std::fabs(servo::lage(servo::LUT).vinkel + 4.0f) < 1e-3f,
       "tillåtna igen: servona går, och huvudet sjunker till Sovers lutning");
}

// ---------------------------------------------------------------- del 8

void del8() {
  printf("Del 8: vilda värden in\n");
  borja(12);
  const float NAN_ = std::numeric_limits<float>::quiet_NaN(), INF = std::numeric_limits<float>::infinity();
  const float konstiga[] = {NAN_, INF, -INF, -3.0f, 5.0f, 0.0f, 1.0f, 0.5f, 1e30f, -1e30f};
  huvud::In in;
  in.sensorRedo = true;
  in.tillatna = true;
  long utanfor = 0, pulsUtanLov = 0, pulsLiggande = 0, rorUtanLov = 0, bilder = 0;
  for (int b = 0; b < 40000; ++b) {
    float v = slump();
    if (v < 0.02f) in.uttryck = (int)slump(-3.0f, 15.0f);
    else if (v < 0.03f) in.styrka = konstiga[(int)slump(0.0f, 9.99f)];
    else if (v < 0.035f) in.valt = !in.valt;
    else if (v < 0.04f) in.beroring = !in.beroring;
    else if (v < 0.042f) in.tillatna = !in.tillatna;
    else if (v < 0.05f) ansikte::blickMal(slump() < 0.8f, slump(-200.0f, 200.0f), slump(-200.0f, 200.0f));
    else if (v < 0.052f) huvud::mattLutning(slump() < 0.2f ? konstiga[(int)slump(0.0f, 9.99f)] : slump(-60.0f, 60.0f));
    in.reaktion = slump() < 0.01f ? (int)slump(-2.0f, 7.0f) : 0;
    float w = slump();
    float dt = w < 0.9f ? BILD : w < 0.95f ? slump(0.0f, 0.3f) : konstiga[(int)slump(0.0f, 9.99f)];
    huvud::Ut u = bildIn(in, dt);
    ++bilder;
    for (int i = 0; i < 2; ++i)
      if (u.steg[i] != 0 && (u.steg[i] < stegMin(i) || u.steg[i] > stegMax(i))) ++utanfor;
    if (!in.tillatna && (u.steg[0] || u.steg[1])) ++pulsUtanLov;
    if (!in.tillatna && huvud::ror()) ++rorUtanLov;
    if (in.tillatna && in.valt && (u.steg[0] || u.steg[1] || huvud::ror())) ++pulsLiggande;
  }
  char text[200];
  snprintf(text, sizeof(text), "%ld bilder: ingen puls utanför mjukvarugränsen (%ld)", bilder, utanfor);
  krav(utanfor == 0, text);
  snprintf(text, sizeof(text), "ingen puls och ingen rörelse när servona inte är tillåtna (%ld, %ld) eller Lo ligger (%ld)", pulsUtanLov,
           rorUtanLov, pulsLiggande);
  krav(pulsUtanLov == 0 && rorUtanLov == 0 && pulsLiggande == 0, text);
  krav(kort.pulserForeStart == 0, "ingen puls skickas innan servona kopplats in");
}

}  // namespace

int main() {
  del1();
  del2();
  del3();
  del4();
  del5();
  del6();
  del7();
  del8();
  printf(fel == 0 ? "Huvudet: alla krav uppfyllda.\n" : "Huvudet: %d krav uppfylldes inte.\n", fel);
  return fel == 0 ? 0 : 1;
}
