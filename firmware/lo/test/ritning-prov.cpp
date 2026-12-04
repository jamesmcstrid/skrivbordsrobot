// Prov på datorn: ger de ändrade raderna samma bild som en hel omritning?
//
// En skärm i minnet uppdateras bara med de rader ansiktet säger har ändrats,
// som på kortet. Efter varje bild ritas hela bilden om från noll och jämförs
// med skärmen, bildpunkt för bildpunkt.
//
// Del A: beteendet styr ansiktet genom kopplingen, med slumpade händelser,
// fingrar, drag, Lämna ifred, blick utifrån och omstarter.
// Del B: ansiktet styrs direkt, med alla elva uttryck (också Pratar och
// Lyssnar), slumpad styrka, reaktioner, tårar och svett av och på.
//
// Skriver också hur många rader som ritas per bild, i snitt och som mest.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ansikte.h"
#include "beteende.h"
#include "koppling.h"

namespace {

constexpr int B = ansikte::BREDD, H = ansikte::HOJD, BAND = 20;
uint16_t skarm[B * H], hel[B * H], buf[B * BAND];

uint32_t fro = 12345u;
float slump() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}
float slump(float a, float b) { return a + slump() * (b - a); }

struct Rakning {
  long bilder = 0, rader = 0, maxRader = 0, fel = 0;
};

// Skickar de ändrade raderna till skärmen och jämför med en hel omritning.
void ritaOchJamfor(Rakning &r) {
  int y0 = 0, n = 0, summa = 0;
  while (ansikte::nastaBand(BAND, &y0, &n)) {
    ansikte::ritaRader(y0, n, buf);
    memcpy(skarm + y0 * B, buf, sizeof(uint16_t) * B * n);
    summa += n;
  }
  if (summa != ansikte::andradeRader()) ++r.fel;
  for (int y = 0; y < H; y += BAND) ansikte::ritaRader(y, (H - y) < BAND ? (H - y) : BAND, hel + y * B);
  if (memcmp(skarm, hel, sizeof(skarm)) != 0) {
    if (r.fel < 3) {
      int i = 0;
      while (skarm[i] == hel[i]) ++i;
      printf("  Bild %ld: skärmen skiljer sig från en hel omritning på rad %d\n", r.bilder, i / B);
    }
    ++r.fel;
    memcpy(skarm, hel, sizeof(skarm));   // börja om från rätt bild
  }
  r.bilder += 1;
  r.rader += summa;
  if (summa > r.maxRader) r.maxRader = summa;
}

void skriv(const char *namn, const Rakning &r) {
  printf("%s: %ld bilder, %ld fel. Rader per bild: snitt %.0f, max %ld.\n", namn, r.bilder, r.fel,
         (double)r.rader / (double)(r.bilder > 0 ? r.bilder : 1), r.maxRader);
}

// Del A: beteendet styr.
Rakning delA(int bilder) {
  Rakning r;
  ansikte::start(777u);
  koppling::start(778u);
  ansikte::allaRader();
  float t = 0.0f;
  bool nere = false, lyft = false, valt = false, mal = false;
  float px = 206.0f, py = 206.0f;
  int nereKvar = 0;
  for (int i = 0; i < bilder; ++i) {
    float dt = slump() < 0.9f ? 1.0f / 30.0f : slump(0.0f, 0.25f);
    t = ansikte::framat(t, dt);   // som på kortet, med varv var 1024:e sekund
    float u = slump();
    if (!nere && u < 0.004f) {   // finger ner: kort tryck eller drag
      nere = true;
      nereKvar = slump() < 0.5f ? 3 : 40;
      px = slump(40.0f, 370.0f);
      py = slump(40.0f, 370.0f);
    } else if (u < 0.010f) {
      float v = slump();
      if (v < 0.3f) koppling::handelse(beteende::KNUFF, t);
      else if (v < 0.4f) koppling::handelse(beteende::SKAKA, t);
      else if (v < 0.6f) koppling::handelse(beteende::PETA, t);
      else if (v < 0.75f) koppling::handelse(beteende::KLAPP, t);
      else if (v < 0.87f) { if (!valt) { koppling::handelse(lyft ? beteende::NER : beteende::LYFT, t); lyft = !lyft; } }
      else { if (!lyft) { koppling::handelse(valt ? beteende::UPP : beteende::VALT, t); valt = !valt; } }
    } else if (u < 0.011f) {
      koppling::sattFort(true);
    } else if (u < 0.0115f) {
      koppling::borjaOm();
      lyft = valt = false;
    } else if (u < 0.0135f) {
      mal = !mal;
      ansikte::blickMal(mal, slump(-30.0f, 30.0f), slump(-20.0f, 20.0f));
    }
    if (nere) {
      px += slump(-25.0f, 25.0f);
      py += slump(-25.0f, 25.0f);
      koppling::pek(true, px, py, t);
      if (--nereKvar <= 0) nere = false;
    } else {
      koppling::pek(false, 0.0f, 0.0f, t);
    }
    koppling::bild(t, dt);
    ritaOchJamfor(r);
  }
  return r;
}

// Del B: ansiktet styrs direkt.
Rakning delB(int bilder) {
  Rakning r;
  ansikte::start(4242u);
  ansikte::allaRader();
  float t = 0.0f;
  bool nere = false;
  int nereKvar = 0;
  for (int i = 0; i < bilder; ++i) {
    float dt = slump() < 0.9f ? 1.0f / 30.0f : slump(0.0f, 0.25f);
    t = ansikte::framat(t, dt);   // som på kortet, med varv var 1024:e sekund
    float u = slump();
    if (u < 0.006f) ansikte::valj((int)(slump() * ansikte::ANTAL_UTTRYCK) % ansikte::ANTAL_UTTRYCK, t, slump() < 0.7f);
    else if (u < 0.012f) ansikte::sattStyrka(slump() < 0.2f ? 1.0f : slump());
    else if (u < 0.015f) ansikte::hoppaTill(t, 0.7f);
    else if (u < 0.018f) ansikte::kisaNojt(t);
    else if (u < 0.020f) ansikte::tittaDit(t, slump(-30.0f, 30.0f), slump(-20.0f, 20.0f), 0.08f, 1.2f);
    else if (u < 0.024f) ansikte::tarar(slump() < 0.5f);
    else if (u < 0.028f) ansikte::svett(slump() < 0.5f);
    else if (u < 0.030f) ansikte::blickMal(slump() < 0.5f, slump(-30.0f, 30.0f), slump(-20.0f, 20.0f));
    else if (u < 0.031f) ansikte::lugna();
    else if (!nere && u < 0.035f) {
      nere = true;
      nereKvar = 2 + (int)(slump() * 30.0f);
    }
    if (nere) {
      ansikte::pek(true, slump(0.0f, 411.0f), slump(0.0f, 411.0f), t);
      if (--nereKvar <= 0) {
        nere = false;
        ansikte::pek(false, 0.0f, 0.0f, t);
      }
    }
    ansikte::steg(t, dt);
    ritaOchJamfor(r);
  }
  return r;
}

}  // namespace

int main(int argc, char **argv) {
  int bilder = argc > 1 ? atoi(argv[1]) : 30000;
  Rakning a = delA(bilder);
  skriv("Del A, beteendet styr", a);
  Rakning b = delB(bilder);
  skriv("Del B, ansiktet styrs direkt", b);
  long fel = a.fel + b.fel;
  printf(fel == 0 ? "Alla %ld bilder: de ändrade raderna gav exakt samma bild som en hel omritning.\n"
                  : "FEL i %ld bilder.\n",
         fel == 0 ? a.bilder + b.bilder : fel);
  return fel == 0 ? 0 : 1;
}
