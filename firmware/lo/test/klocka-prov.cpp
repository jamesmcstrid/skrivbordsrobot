// Prov på datorn: rör sig ansiktet lika mjukt efter trettio dygn som vid start?
//
// Ansiktets klocka är float och går ett varv var 1024:e sekund
// (ansikte::framat, se ansikte.h). Provet har två delar.
//
// Del 1, klockan: trettio dygn med 30 bilder per sekund och ojämn takt,
// cirka 74 miljoner bilder. Efter varje bild jämförs hur långt klockan gick
// med dt. Samma sak räknas för en vanlig float-klocka (tid += dt), som
// jämförelse. Den stannar efter cirka tolv dygn: vid 2^20 sekunder är steget
// mellan två float 0,125 s, och 33 ms avrundas bort.
//
// Del 2, ansiktet: Lo körs i 1100 sekunder från start, och 1100 sekunder från
// där klockan står efter trettio dygn. Båda körningarna går över ett varv.
// Beteendet styr ansiktet, med en petning, klapp eller knuff då och då så att
// Lo håller sig vaken. Det som mäts är det som syns:
//   - blickens hopp: hur många, och hur många bilder blicken är på väg,
//   - blinkningar: hur många, och hur många bilder ögonen är slutna,
//   - största steg blicken tar mellan två bilder.
// Samma mätning görs med en float-klocka som har gått i trettio dygn utan
// varv, för att visa att provet ser felet.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "ansikte.h"
#include "beteende.h"
#include "koppling.h"

namespace {

constexpr double DYGN = 86400.0;
constexpr int DAGAR = 30;
constexpr float BILD = 1.0f / 30.0f;

// Slump för takten, oberoende av ansiktets.
struct Slump {
  uint32_t s;
  float operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (float)(s >> 8) * (1.0f / 16777216.0f);
  }
};

// Ojämn takt som på kortet: oftast 33,3 ms, ibland lite för sent.
float nastaDt(Slump &r) {
  float u = r();
  if (u < 0.9f) return BILD + (r() - 0.5f) * 0.002f;
  return BILD + r() * 0.03f;
}

int fel = 0;

void krav(bool ok, const char *text) {
  printf("  %s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}

// ---------------------------------------------------------------- del 1

void del1() {
  printf("Del 1: klockan i %d dygn, 30 bilder per sekund.\n", DAGAR);
  ansikte::start(1u);
  Slump r{2024u};
  float t = 0.0f, gammal = 0.0f;
  double verklig = 0.0, maxFel = 0.0, gammalFelSista = 0.0;
  long varv = 0, bilder = 0, gammalStillaSista = 0, bilderSista = 0;
  const double sistaDygnet = (DAGAR - 1) * DYGN;
  while (verklig < DAGAR * DYGN) {
    float dt = nastaDt(r);
    float fore = t;
    t = ansikte::framat(t, dt);
    double steg = (double)t - (double)fore;
    if (t < fore) {
      steg += ansikte::KLOCKVARV;
      ++varv;
    }
    double f = fabs(steg - (double)dt);
    if (f > maxFel) maxFel = f;

    float gammalFore = gammal;
    gammal += dt;
    if (verklig >= sistaDygnet) {
      ++bilderSista;
      double g = fabs(((double)gammal - (double)gammalFore) - (double)dt);
      if (g > gammalFelSista) gammalFelSista = g;
      if (gammal == gammalFore) ++gammalStillaSista;
    }
    verklig += dt;
    ++bilder;
  }
  printf("  %ld bilder, %ld varv. Klockan står på %.3f s.\n", bilder, varv, (double)t);
  printf("  Klockan med varv: största fel i ett steg %.4f ms.\n", maxFel * 1000.0);
  printf("  Float utan varv, sista dygnet: står på %.0f s, största fel i ett steg %.1f ms,\n"
         "  och klockan stod still i %ld av %ld bilder.\n",
         (double)gammal, gammalFelSista * 1000.0, gammalStillaSista, bilderSista);
  krav(maxFel < 0.0002, "klockan med varv går som dt i varje bild, fel under 0,2 ms");
  krav(t >= 0.0f && t < ansikte::KLOCKVARV + 0.25f, "klockan stannar mellan 0 och ett varv");
  krav(gammalFelSista > 0.01, "en float utan varv blir för grov, så provet ser felet");
}

// ---------------------------------------------------------------- del 2

struct Matt {
  long bilder = 0, varv = 0;
  long hopp = 0, hoppBilder = 0;      // blickens hopp, och bilder på väg
  long blink = 0, slutnaBilder = 0;   // blinkningar, och bilder med slutna ögon
  float maxSteg = 0.0f;               // största steg för blicken, bildpunkter
  long stillaKlocka = 0;              // bilder där klockan inte gick
};

uint16_t rad[ansikte::BREDD];

// Hur många bildpunkter ögonen lyser med, räknat på var fjärde rad från 120
// till 260. Öppna ögon ger cirka 2 500, slutna under 200.
int lyser() {
  int n = 0;
  for (int y = 120; y <= 260; y += 4) {
    ansikte::ritaRader(y, 1, rad);
    for (int x = 0; x < ansikte::BREDD; ++x) n += rad[x] != 0;
  }
  return n;
}

// Kör Lo i sekunder från klockan t0. medVarv = false ger en vanlig float-klocka.
Matt kor(float t0, double sekunder, bool medVarv) {
  Matt m;
  ansikte::start(4711u);
  koppling::start(4712u);
  ansikte::flyttaTiden(-t0);   // börja mitt i ett varv: allt som är sparat flyttas fram
  ansikte::allaRader();
  Slump r{99u};
  float t = t0;
  double verklig = 0.0;
  float fx = 0.0f, fy = 0.0f, mx = 0.0f, my = 0.0f;
  ansikte::blickNu(&fx, &fy);
  ansikte::blickensMal(&mx, &my);
  bool pavag = false, sluten = false;
  long nr = 0;
  while (verklig < sekunder) {
    float dt = nastaDt(r);
    ++nr;
    // En händelse då och då, samma i alla körningar.
    if (nr % 450 == 0) koppling::handelse(beteende::PETA, t);
    if (nr % 1300 == 0) koppling::handelse(beteende::KLAPP, t);
    if (nr % 2100 == 0) koppling::handelse(beteende::KNUFF, t);

    float fore = t;
    if (medVarv) {
      t = ansikte::framat(t, dt);
      if (t < fore) ++m.varv;
    } else {
      t += dt;
    }
    if (t == fore) ++m.stillaKlocka;
    koppling::bild(t, dt);
    verklig += dt;
    ++m.bilder;

    float x, y, tx, ty;
    ansikte::blickNu(&x, &y);
    ansikte::blickensMal(&tx, &ty);
    float steg = hypotf(x - fx, y - fy);
    if (steg > m.maxSteg) m.maxSteg = steg;
    if (fabsf(tx - mx) + fabsf(ty - my) > 3.0f) {   // ett nytt hopp
      ++m.hopp;
      pavag = true;
    }
    if (pavag) {
      if (fabsf(x - tx) + fabsf(y - ty) > 0.5f) ++m.hoppBilder;
      else pavag = false;
    }
    fx = x; fy = y; mx = tx; my = ty;

    // Ögonen räknas som slutna under en femtedel av den öppna ytan.
    bool nu = lyser() < 500;
    if (nu) ++m.slutnaBilder;
    if (nu && !sluten) ++m.blink;
    sluten = nu;
  }
  return m;
}

void skriv(const char *namn, const Matt &m) {
  printf("  %-26s hopp %4ld, %4.2f bilder på väg | blink %4ld, %4.2f bilder slutna |"
         " största steg %5.1f | varv %ld | klockan stilla %ld av %ld bilder\n",
         namn, m.hopp, m.hopp ? (double)m.hoppBilder / m.hopp : 0.0, m.blink,
         m.blink ? (double)m.slutnaBilder / m.blink : 0.0, (double)m.maxSteg, m.varv, m.stillaKlocka, m.bilder);
}

bool nara(double a, double b, double andel) { return fabs(a - b) <= andel * (fabs(a) > fabs(b) ? fabs(a) : fabs(b)); }

void del2() {
  printf("Del 2: ansiktet i 1100 s vid start och efter %d dygn.\n", DAGAR);

  // Var klockan står efter trettio dygn, med samma takt som i del 1.
  ansikte::start(1u);
  Slump r{2024u};
  float t = 0.0f, gammal = 0.0f;
  double verklig = 0.0;
  while (verklig < DAGAR * DYGN) {
    float dt = nastaDt(r);
    t = ansikte::framat(t, dt);
    gammal += dt;
    verklig += dt;
  }

  Matt start = kor(0.0f, 1100.0, true);
  Matt dygn30 = kor(t, 1100.0, true);
  Matt utanVarv = kor(gammal, 1100.0, false);
  skriv("Start:", start);
  skriv("Efter 30 dygn:", dygn30);
  skriv("Float utan varv, 30 dygn:", utanVarv);

  double hb0 = (double)start.hoppBilder / start.hopp, hb1 = (double)dygn30.hoppBilder / dygn30.hopp;
  double sb0 = (double)start.slutnaBilder / start.blink, sb1 = (double)dygn30.slutnaBilder / dygn30.blink;
  krav(start.hopp > 200 && start.blink > 150, "vid start hoppar blicken och ögonen blinkar");
  krav(start.varv >= 1 && dygn30.varv >= 1, "båda körningarna går över ett varv");
  krav(start.stillaKlocka == 0 && dygn30.stillaKlocka == 0, "klockan går i varje bild");
  krav(nara(start.hopp, dygn30.hopp, 0.1), "lika många hopp efter 30 dygn, inom 10 %");
  krav(nara(hb0, hb1, 0.1), "blicken är lika många bilder på väg, inom 10 %");
  krav(nara(start.blink, dygn30.blink, 0.1), "lika många blinkningar, inom 10 %");
  krav(nara(sb0, sb1, 0.1), "ögonen är slutna lika många bilder per blinkning, inom 10 %");
  krav(dygn30.maxSteg <= start.maxSteg * 1.1f + 0.5f, "blicken tar inga större steg efter 30 dygn");
  krav(utanVarv.blink < start.blink / 2 || utanVarv.stillaKlocka > 1000,
       "en float utan varv fryser ansiktet, så provet ser felet");
}

}  // namespace

int main() {
  del1();
  del2();
  printf(fel == 0 ? "Klockan: alla krav uppfyllda.\n" : "Klockan: %d krav uppfylldes inte.\n", fel);
  return fel == 0 ? 0 : 1;
}
