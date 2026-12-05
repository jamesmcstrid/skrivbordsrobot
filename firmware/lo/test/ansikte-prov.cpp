// Prov på datorn: huvudets rörelse utifrån och blinkningar kring ett hopp.
//
// Del 1, utan rörelse utifrån: ansiktet ritas exakt som förut när lutningen
// är av och förskjutningen är 0, och lutning 0 utifrån ger samma bild som
// Vakens egen lutning (0). Jämförs bild för bild med en körning som inte
// anropar lutning eller blickForskjutning.
//
// Del 2, lutning och förskjutning: ögonens mittpunkter mäts i bilden. Med en
// lutning ska linjen mellan ögonen luta lika mycket, och paret ska ha vridits
// kring skärmens mitt. Med en förskjutning ska ögonen ha flyttats lika långt.
// Gränserna (±12 grader, blickens ±24 och ±15) och tal som inte är tal provas.
//
// Del 3, blinkningar kring ett hopp: Lo hoppar till vid 600 slumpade tider.
// Under hoppet är ögonen öppna. I första bilden efter hoppet ska ögonen vara
// helt öppna: en blinkning som skulle ha börjat under hoppet börjar först nu,
// hel. Förut syntes resten av den direkt efter hoppet.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "ansikte.h"

namespace {

constexpr int B = ansikte::BREDD, H = ansikte::HOJD;
constexpr float BILD = 1.0f / 30.0f;
constexpr float PI = 3.14159265f;
uint16_t bild[B * H];

int fel = 0;

void krav(bool ok, const char *text) {
  printf("  %s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}

uint32_t fro = 31337u;
float slump() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}
float slump(float a, float b) { return a + slump() * (b - a); }

void ritaHela() {
  for (int y = 0; y < H; y += 20) ansikte::ritaRader(y, (H - y) < 20 ? (H - y) : 20, bild + y * B);
}

uint32_t summa() {
  uint32_t h = 2166136261u;
  for (int i = 0; i < B * H; ++i) {
    h ^= bild[i];
    h *= 16777619u;
  }
  return h;
}

// ---------------------------------------------------------------- del 1

// Ett slumpat förlopp. bara Vaken: inga byten av uttryck (Vakens lutning är 0).
// satt: 0 = inga anrop, 1 = lutning av med ett slumpat tal och förskjutning 0,
// 2 = lutning 0 utifrån och förskjutning 0. Ger antal bilder som skilde mot ref.
int forlopp(bool baraVaken, int satt, uint32_t *ref, bool spara) {
  ansikte::start(4242u);
  fro = 777u;
  float t = 0.0f;
  int olika = 0;
  for (int i = 0; i < 12000; ++i) {
    float dt = slump() < 0.9f ? BILD : slump(0.0f, 0.25f);
    t = ansikte::framat(t, dt);
    float u = slump(), v = slump();
    if (u < 0.006f) {
      if (!baraVaken) ansikte::valj((int)(v * ansikte::ANTAL_UTTRYCK) % ansikte::ANTAL_UTTRYCK, t, v < 0.7f);
    } else if (u < 0.012f) ansikte::sattStyrka(v < 0.2f ? 1.0f : v);
    else if (u < 0.016f) ansikte::hoppaTill(t, 0.7f);
    else if (u < 0.019f) ansikte::kisaNojt(t);
    else if (u < 0.021f) ansikte::tittaDit(t, v * 60.0f - 30.0f, v * 40.0f - 20.0f, 0.08f, 1.2f);
    else if (u < 0.025f) ansikte::tarar(v < 0.5f);
    else if (u < 0.029f) ansikte::svett(v < 0.5f);
    else if (u < 0.031f) ansikte::blickMal(v < 0.5f, v * 60.0f - 30.0f, 20.0f - v * 40.0f);
    if (satt == 1) {
      ansikte::lutning(false, v * 24.0f - 12.0f);
      ansikte::blickForskjutning(0.0f, 0.0f);
    } else if (satt == 2) {
      ansikte::lutning(true, 0.0f);
      ansikte::blickForskjutning(0.0f, 0.0f);
    }
    ansikte::steg(t, dt);
    ritaHela();
    uint32_t s = summa();
    if (spara) ref[i] = s;
    else if (ref[i] != s) ++olika;
  }
  return olika;
}

uint32_t refAlla[12000], refVaken[12000];

void del1() {
  printf("Del 1: utan rörelse utifrån ritas ansiktet som förut.\n");
  forlopp(false, 0, refAlla, true);
  int a = forlopp(false, 1, refAlla, false);
  forlopp(true, 0, refVaken, true);
  int b = forlopp(true, 2, refVaken, false);
  printf("  12000 bilder med alla uttryck: %d olika. 12000 bilder med Vaken: %d olika.\n", a, b);
  krav(a == 0, "lutning av och förskjutning 0 ger exakt samma bilder, alla uttryck");
  krav(b == 0, "lutning 0 utifrån ger exakt samma bilder som Vakens egen lutning");
}

// ---------------------------------------------------------------- del 2

struct Par {
  double vx, vy, hx, hy;   // vänstra och högra ögats tyngdpunkt, bildpunkter
};

// Tyngdpunkten för det som lyser till vänster och till höger om mitten,
// viktad med ljuset (grön kanal). Ringen är släckt i Vaken.
Par matOgon() {
  ritaHela();
  double s[2] = {0, 0}, sx[2] = {0, 0}, sy[2] = {0, 0};
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < B; ++x) {
      double w = (double)((bild[y * B + x] >> 5) & 63);
      if (w <= 0.0) continue;
      int i = x < B / 2 ? 0 : 1;
      s[i] += w;
      sx[i] += w * ((double)x + 0.5);
      sy[i] += w * ((double)y + 0.5);
    }
  Par p;
  p.vx = sx[0] / s[0];
  p.vy = sy[0] / s[0];
  p.hx = sx[1] / s[1];
  p.hy = sy[1] / s[1];
  return p;
}

// Vaken i 1,1 s: formen har satt sig, blicken har inte hoppat (första hoppet
// vid 1,2 s) och ingen blinkning (första vid 2,4 s).
Par vaken(bool lutPa, float grader, float fx, float fy) {
  ansikte::start(1u);
  float t = 0.0f;
  while (t + BILD * 0.5f < 1.1f) {
    t = ansikte::framat(t, BILD);
    ansikte::lutning(lutPa, grader);
    ansikte::blickForskjutning(fx, fy);
    ansikte::steg(t, BILD);
  }
  return matOgon();
}

void vrid(double x, double y, double grader, double &ux, double &uy) {
  double a = grader * PI / 180.0, c = cos(a), s = sin(a);
  ux = 206.0 + (x - 206.0) * c - (y - 206.0) * s;
  uy = 206.0 + (x - 206.0) * s + (y - 206.0) * c;
}

void del2() {
  printf("Del 2: lutning och förskjutning, mätt i bilden.\n");
  Par noll = vaken(false, 0.0f, 0.0f, 0.0f);
  double mx = (noll.vx + noll.hx) / 2.0, my = (noll.vy + noll.hy) / 2.0;
  printf("  Utan: ögonen i (%.2f, %.2f) och (%.2f, %.2f).\n", noll.vx, noll.vy, noll.hx, noll.hy);

  double storstVinkel = 0.0, storstLage = 0.0;
  const float vinklar[] = {-12.0f, -6.0f, 3.0f, 9.0f, 12.0f};
  for (float g : vinklar) {
    Par p = vaken(true, g, 0.0f, 0.0f);
    double vinkel = atan2(p.hy - p.vy, p.hx - p.vx) * 180.0 / PI;
    double ux, uy;
    vrid(mx, my, g, ux, uy);
    double lage = hypot((p.vx + p.hx) / 2.0 - ux, (p.vy + p.hy) / 2.0 - uy);
    printf("  Lutning %+5.1f: linjen mellan ögonen lutar %+6.2f grader, mitten %.2f från väntat.\n", (double)g,
           vinkel, lage);
    storstVinkel = fmax(storstVinkel, fabs(vinkel - (double)g));
    storstLage = fmax(storstLage, lage);
    krav(fabs(ansikte::lutningNu() - g) < 1e-6f, "lutningNu ger lutningen som ritas");
  }
  krav(storstVinkel < 0.1, "linjen mellan ögonen lutar som lutningen, inom 0,1 grad (plus är medurs)");
  krav(storstLage < 0.3, "ögonparet har vridits kring skärmens mitt, inom 0,3 bildpunkter");

  Par p = vaken(false, 0.0f, 10.0f, -6.0f);
  double dx = (p.vx + p.hx) / 2.0 - mx, dy = (p.vy + p.hy) / 2.0 - my;
  float bx, by;
  ansikte::blickPaSkarmen(&bx, &by);
  printf("  Förskjutning (10, -6): ögonen flyttade (%.2f, %.2f), blicken på skärmen (%.1f, %.1f).\n", dx, dy,
         (double)bx, (double)by);
  krav(fabs(dx - 10.0) < 0.3 && fabs(dy + 6.0) < 0.3, "förskjutningen flyttar ögonen lika långt, inom 0,3");
  krav(fabsf(bx - 10.0f) < 1e-4f && fabsf(by + 6.0f) < 1e-4f, "blickPaSkarmen ger blicken med förskjutningen");

  // Lutning och förskjutning tillsammans: förskjutningen följer ansiktets riktning.
  p = vaken(true, 12.0f, 10.0f, 0.0f);
  double ux, uy;
  vrid(mx + 10.0, my, 12.0, ux, uy);
  double lage = hypot((p.vx + p.hx) / 2.0 - ux, (p.vy + p.hy) / 2.0 - uy);
  printf("  Lutning 12 och förskjutning (10, 0): mitten %.2f från väntat.\n", lage);
  krav(lage < 0.3, "förskjutningen räknas i ansiktets riktning och vrids med, inom 0,3");

  // Gränserna.
  vaken(true, 40.0f, 0.0f, 0.0f);
  krav(ansikte::lutningNu() == ansikte::LUTNING_MAX, "lutning 40 ritas som 12 (B10)");
  vaken(true, -40.0f, 0.0f, 0.0f);
  krav(ansikte::lutningNu() == -ansikte::LUTNING_MAX, "lutning -40 ritas som -12");
  vaken(true, NAN, NAN, NAN);
  ansikte::blickPaSkarmen(&bx, &by);
  krav(ansikte::lutningNu() == 0.0f && bx == 0.0f && by == 0.0f, "tal som inte är tal räknas som 0");
  vaken(false, 0.0f, 100.0f, -100.0f);
  ansikte::blickPaSkarmen(&bx, &by);
  krav(bx == 24.0f && by == -15.0f, "förskjutningen tar inte blicken utanför ±24 och ±15");
  vaken(true, 5.0f, 0.0f, 0.0f);
  ansikte::lutning(false, 5.0f);
  ansikte::steg(1.2f, BILD);
  krav(ansikte::lutningNu() == 0.0f, "utan pa lutar ansiktet efter uttrycket igen");
  ansikte::start(1u);
  krav(ansikte::lutningNu() == 0.0f, "start nollställer lutningen");
}

// ---------------------------------------------------------------- del 3

uint16_t rad[B];

// Hur många bildpunkter ögonen lyser med, som i klocka-prov: var fjärde rad
// från 120 till 260. Öppna ögon ger cirka 2 500, slutna under 200.
int lyser() {
  int n = 0;
  for (int y = 120; y <= 260; y += 4) {
    ansikte::ritaRader(y, 1, rad);
    for (int x = 0; x < B; ++x) n += rad[x] != 0;
  }
  return n;
}

void del3() {
  printf("Del 3: blinkningar kring ett hopp, 600 hopp från Vaken.\n");
  int slutnaUnder = 0, halvaEfter = 0, uppskjutna = 0, blinkVidByte = 0;
  for (int f = 0; f < 600; ++f) {
    ansikte::start(1000u + (uint32_t)f);
    float t = 0.0f;
    const float t0 = 3.0f + (float)(f % 300) * 0.031f;   // hoppet börjar på olika ställen i blinkrytmen
    const bool medByte = f >= 300;   // andra halvan: byte med blinkning mitt i hoppet
    while (t + BILD * 0.5f < t0) {
      t = ansikte::framat(t, BILD);
      ansikte::steg(t, BILD);
    }
    ansikte::hoppaTill(t, 0.7f);
    int sista = -1, bilder = 0;
    bool forsta = true, bytt = false;
    float slut = -1.0f;
    while (t < t0 + 1.4f) {
      t = ansikte::framat(t, BILD);
      if (medByte && !bytt && ansikte::hoppar(t) && t > t0 + 0.6f) {
        // Förut började blinkningen här och syntes efter hoppet. Nästa vanliga
        // blinkning kommer 1,2 s efter bytet.
        ansikte::valj(ansikte::NYFIKEN, t, true);
        bytt = true;
      }
      ansikte::steg(t, BILD);
      int n = lyser();
      if (ansikte::hoppar(t)) {
        if (sista >= 0 && n < sista / 2) ++slutnaUnder;
        sista = n;
        continue;
      }
      if (forsta) {   // första bilden efter hoppet
        forsta = false;
        slut = t;
        if (n < (sista * 4) / 5) ++halvaEfter;
        continue;
      }
      if (t - slut < 0.15f && n < sista / 2 && bilder == 0) {
        ++bilder;
        if (medByte) ++blinkVidByte;
        else ++uppskjutna;
      }
    }
  }
  printf("  Slutna ögon under hoppet: %d bilder. Halvslutna i första bilden efter: %d av 600.\n", slutnaUnder,
         halvaEfter);
  printf("  Blinkningar som sköts upp och började direkt efter hoppet: %d av 300.\n", uppskjutna);
  krav(slutnaUnder == 0, "ingen blinkning syns under hoppet");
  krav(halvaEfter == 0, "ögonen är helt öppna i första bilden efter hoppet");
  krav(uppskjutna >= 40, "blinkningar som skulle ha börjat under hoppet kommer direkt efter, hela");
  krav(blinkVidByte == 0, "ett byte med blinkning mitt i hoppet blinkar inte");
}

}  // namespace

int main() {
  del1();
  del2();
  del3();
  printf(fel == 0 ? "Ansiktet: alla krav uppfyllda.\n" : "Ansiktet: %d krav uppfylldes inte.\n", fel);
  return fel == 0 ? 0 : 1;
}
