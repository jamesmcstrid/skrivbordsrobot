// Prov av ring på datorn: statusringen och pricken.
//
// Del 1: bilden mot ett eget facit, räknat punkt för punkt med avstånd och
//        vinkel. Ringens yta, spegling och hur stor del som är fylld.
// Del 2: bara ändrade rader ritas, och de ger samma bild som en hel omritning.
//
// Bygg och kör: make (i den här mappen).

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "../src/ring.h"

namespace {

constexpr int B = ring::BREDD;
constexpr int H = ring::HOJD;
constexpr double PI = 3.14159265358979323846;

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

uint32_t slump = 20261204u;
uint32_t nasta() {
  slump ^= slump << 13;
  slump ^= slump >> 17;
  slump ^= slump << 5;
  return slump;
}
uint32_t under(uint32_t n) { return nasta() % n; }

// Hela bilden ur modulen, i band om 20 rader som på kortet.
std::vector<uint16_t> helBild() {
  std::vector<uint16_t> bild(static_cast<size_t>(B) * H);
  for (int y = 0; y < H; y += 20) {
    int rader = H - y < 20 ? H - y : 20;
    ring::ritaRader(y, rader, bild.data() + static_cast<size_t>(y) * B);
  }
  return bild;
}

// Facit för en punkt. nara sätts när punkten ligger så nära gränsen mellan
// fylld och matt att avrundningen får avgöra.
uint16_t facit(const ring::Bild &b, int x, int y, bool *nara) {
  *nara = false;
  double dx = x - (B - 1) / 2.0, dy = y - (H - 1) / 2.0;
  double d = sqrt(dx * dx + dy * dy);
  if (d <= ring::YTTRE && d >= ring::INRE) {
    if (b.fylld >= ring::FULL) return b.farg;
    if (b.fylld == 0) return b.matt;
    double v = atan2(dx, -dy);   // medurs från toppen
    if (v < 0) v += 2 * PI;
    double del = v / (2 * PI) * ring::FULL;
    double grans = b.fylld;
    if (fabs(del - grans) < 0.01 || del < 0.01 || del > ring::FULL - 0.01) *nara = true;
    return del < grans ? b.farg : b.matt;
  }
  double py = b.nere ? ring::PRICK_AVSTAND : -ring::PRICK_AVSTAND;
  if (dx * dx + (dy - py) * (dy - py) <= static_cast<double>(ring::PRICK_RADIE) * ring::PRICK_RADIE) return b.prick;
  return ring::SVART;
}

const uint16_t GRON = ring::rgb(60, 200, 110);
const uint16_t MATT = ring::rgb(15, 50, 28);
const uint16_t VIT = ring::rgb(230, 230, 230);

void del1() {
  printf("Del 1: bilden mot facit\n");

  // Färgen packas som RGB565.
  kolla(ring::rgb(255, 255, 255) == 0xFFFF && ring::rgb(255, 0, 0) == 0xF800 && ring::rgb(0, 255, 0) == 0x07E0 &&
            ring::rgb(0, 0, 255) == 0x001F && ring::rgb(0, 0, 0) == 0,
        "rgb packar inte som RGB565");

  // Punkt för punkt, för elva sorters bild.
  {
    int fore = fel;
    long punkter = 0, osakra = 0;
    const int fyllda[11] = {ring::FULL, 0, 1, 100, 256, 500, 512, 700, 768, 1000, 1023};
    for (int k = 0; k < 11; ++k) {
      ring::Bild b;
      b.farg = GRON;
      b.matt = MATT;
      b.fylld = static_cast<uint16_t>(fyllda[k]);
      b.prick = k % 2 ? ring::SVART : VIT;
      b.nere = static_cast<uint8_t>(k % 3 == 0);
      ring::start();
      ring::satt(b);
      std::vector<uint16_t> bild = helBild();
      long skiljer = 0;
      for (int y = 0; y < H; ++y) {
        for (int x = 0; x < B; ++x) {
          bool nara = false;
          uint16_t f = facit(b, x, y, &nara);
          ++punkter;
          if (nara) {
            ++osakra;
            continue;
          }
          if (bild[static_cast<size_t>(y) * B + x] != f) ++skiljer;
        }
      }
      kolla(skiljer == 0, "fylld %d: %ld punkter skiljer sig från facit", fyllda[k], skiljer);
    }
    printf("  %-4s elva bilder, %ld punkter lika med facit (%ld på gränsen mellan fylld och matt jämfördes inte)\n",
           fel == fore ? "ok" : "FEL", punkter - osakra, osakra);
  }

  // Ringens yta, speglingen, hörnen och pricken.
  {
    int fore = fel;
    ring::Bild b;
    b.farg = GRON;
    b.matt = MATT;
    b.prick = VIT;
    ring::start();
    ring::satt(b);
    std::vector<uint16_t> bild = helBild();
    long ringPunkter = 0, prickPunkter = 0, utanfor = 0, ospeglade = 0;
    double storstAvstand = 0;
    for (int y = 0; y < H; ++y) {
      for (int x = 0; x < B; ++x) {
        uint16_t c = bild[static_cast<size_t>(y) * B + x];
        double dx = x - (B - 1) / 2.0, dy = y - (H - 1) / 2.0, d = sqrt(dx * dx + dy * dy);
        if (c == GRON) {
          ++ringPunkter;
          if (d > storstAvstand) storstAvstand = d;
          if (bild[static_cast<size_t>(y) * B + (B - 1 - x)] != GRON) ++ospeglade;
          if (bild[static_cast<size_t>(H - 1 - y) * B + x] != GRON) ++ospeglade;
        }
        if (c == VIT) ++prickPunkter;
        if (c != ring::SVART && d > 206.0) ++utanfor;
      }
    }
    double yta = PI * (ring::YTTRE * ring::YTTRE - ring::INRE * ring::INRE);
    kolla(fabs(ringPunkter - yta) < 0.01 * yta, "ringen har %ld punkter, ytan är %.0f", ringPunkter, yta);
    kolla(ospeglade == 0, "%ld punkter i ringen saknar spegelbild", ospeglade);
    kolla(utanfor == 0, "%ld punkter ritas utanför den runda skärmen", utanfor);
    kolla(storstAvstand <= ring::YTTRE, "ringen når %.1f punkter från mitten", storstAvstand);
    double prickYta = PI * ring::PRICK_RADIE * ring::PRICK_RADIE;
    kolla(fabs(prickPunkter - prickYta) < 0.08 * prickYta, "pricken har %ld punkter, ytan är %.0f", prickPunkter, prickYta);
    kolla(bild[static_cast<size_t>(55) * B + 205] == VIT && bild[static_cast<size_t>(355) * B + 205] == ring::SVART,
          "pricken ska sitta uppe");
    b.nere = 1;
    ring::satt(b);
    bild = helBild();
    kolla(bild[static_cast<size_t>(55) * B + 205] == ring::SVART && bild[static_cast<size_t>(356) * B + 205] == VIT,
          "pricken ska sitta nere");
    printf("  %-4s ringen: %ld punkter (yta %.0f), speglad åt båda håll, inget utanför skärmen. Pricken: %ld punkter\n",
           fel == fore ? "ok" : "FEL", ringPunkter, yta, prickPunkter);
  }

  // Den fyllda delen växer i takt med talet, medurs från toppen.
  {
    int fore = fel;
    ring::Bild b;
    b.farg = GRON;
    b.matt = MATT;
    ring::start();
    ring::satt(b);
    std::vector<uint16_t> bild = helBild();
    long hela = 0;
    for (uint16_t c : bild)
      if (c == GRON) ++hela;
    double storstFel = 0;
    for (int f = 0; f <= ring::FULL; f += 64) {
      b.fylld = static_cast<uint16_t>(f);
      ring::satt(b);
      bild = helBild();
      long n = 0;
      for (uint16_t c : bild)
        if (c == GRON) ++n;
      double avvikelse = fabs(static_cast<double>(n) / hela - static_cast<double>(f) / ring::FULL);
      if (avvikelse > storstFel) storstFel = avvikelse;
    }
    kolla(storstFel < 0.005, "den fyllda delen avviker %.4f från talet", storstFel);
    // En fjärdedel: klockan halv två är fylld, halv fem är matt.
    b.fylld = 256;
    ring::satt(b);
    bild = helBild();
    kolla(bild[static_cast<size_t>(206 - 137) * B + (206 + 137)] == GRON, "övre högra delen ska vara fylld vid en fjärdedel");
    kolla(bild[static_cast<size_t>(206 + 137) * B + (206 + 137)] == MATT, "nedre högra delen ska vara matt vid en fjärdedel");
    kolla(bild[static_cast<size_t>(206 - 137) * B + (206 - 137)] == MATT, "övre vänstra delen ska vara matt vid en fjärdedel");
    printf("  %-4s den fyllda delen följer talet inom %.2f %%, medurs från toppen\n", fel == fore ? "ok" : "FEL",
           storstFel * 100);
  }
}

void del2(long antal) {
  printf("Del 2: bara ändrade rader ritas\n");

  // Efter start ska hela skärmen ritas, i band om högst 20 rader.
  {
    int fore = fel;
    ring::start();
    int y0 = 0, rader = 0, band = 0, nastaRad = 0;
    while (ring::nastaBand(20, &y0, &rader)) {
      kolla(y0 == nastaRad && rader >= 1 && rader <= 20, "band %d: rad %d, %d rader", band, y0, rader);
      nastaRad = y0 + rader;
      ++band;
    }
    kolla(nastaRad == H && band == 21, "%d band till rad %d", band, nastaRad);
    kolla(!ring::nastaBand(20, &y0, &rader), "ett band till efter det sista");
    printf("  %-4s efter start ritas alla %d rader, i %d band\n", fel == fore ? "ok" : "FEL", H, band);
  }

  // När bara pricken ändras ritas bara raderna runt den.
  {
    int fore = fel;
    ring::Bild b;
    b.farg = GRON;
    b.prick = VIT;
    ring::start();
    ring::satt(b);
    int y0 = 0, rader = 0;
    while (ring::nastaBand(20, &y0, &rader)) {}
    b.prick = ring::SVART;
    ring::satt(b);
    int summa = 0, forsta = -1, sista = -1;
    while (ring::nastaBand(20, &y0, &rader)) {
      if (forsta < 0) forsta = y0;
      sista = y0 + rader - 1;
      summa += rader;
    }
    kolla(summa > 0 && summa <= 24 && forsta <= 46 && sista >= 65, "pricken uppe: rad %d till %d", forsta, sista);
    ring::satt(b);
    kolla(!ring::nastaBand(20, &y0, &rader), "samma bild en gång till ska inte rita något");
    printf("  %-4s pricken blinkar: %d rader ritas om, rad %d till %d\n", fel == fore ? "ok" : "FEL", summa, forsta, sista);
  }

  // Slumpade ändringar. De ändrade raderna ritas i en bild som sparas, och
  // jämförs med en hel omritning. Bufferten har vakter efter sista raden.
  {
    int fore = fel;
    const uint16_t farger[5] = {GRON, ring::rgb(245, 200, 40), ring::rgb(60, 140, 255), ring::rgb(230, 60, 50), MATT};
    std::vector<uint16_t> skarm(static_cast<size_t>(B) * H, 0xDEAD);
    std::vector<uint16_t> buf(static_cast<size_t>(B) * 20 + 8);
    ring::Bild b;
    ring::start();
    long ritadeRader = 0, skiljer = 0, vaktfel = 0;
    for (long nr = 0; nr < antal; ++nr) {
      switch (under(6)) {
        case 0: b.farg = farger[under(5)]; break;
        case 1: b.matt = farger[under(5)]; break;
        case 2: b.fylld = static_cast<uint16_t>(under(ring::FULL + 1)); break;
        case 3: b.nere = static_cast<uint8_t>(under(2)); break;
        default: b.prick = b.prick == VIT ? ring::SVART : VIT; break;   // oftast blinkar bara pricken
      }
      ring::satt(b);
      int y0 = 0, rader = 0;
      int hojd = 1 + static_cast<int>(under(20));
      while (ring::nastaBand(hojd, &y0, &rader)) {
        for (int i = 0; i < 8; ++i) buf[static_cast<size_t>(B) * rader + i] = 0xBEEF;
        ring::ritaRader(y0, rader, buf.data());
        for (int i = 0; i < 8; ++i)
          if (buf[static_cast<size_t>(B) * rader + i] != 0xBEEF) ++vaktfel;
        for (int i = 0; i < B * rader; ++i) skarm[static_cast<size_t>(y0) * B + i] = buf[static_cast<size_t>(i)];
        ritadeRader += rader;
      }
      if (nr % 10 == 0 || nr + 1 == antal) {
        std::vector<uint16_t> hel = helBild();
        for (size_t i = 0; i < hel.size(); ++i)
          if (hel[i] != skarm[i]) ++skiljer;
      }
    }
    kolla(skiljer == 0, "%ld punkter skiljer mellan ändrade rader och hel omritning", skiljer);
    kolla(vaktfel == 0, "ritningen skrev %ld gånger utanför sina rader", vaktfel);
    printf("  %-4s %ld ändringar: de ändrade raderna gav samma bild som en hel omritning. %ld rader ritades, %.0f %% av en hel omritning varje gång\n",
           fel == fore ? "ok" : "FEL", antal, ritadeRader, 100.0 * ritadeRader / (static_cast<double>(antal) * H));
  }
}

}  // namespace

int main(int argc, char **argv) {
  long antal = argc > 1 ? strtol(argv[1], nullptr, 10) : 3000;
  del1();
  del2(antal);
  if (fel == 0)
    printf("ring: alla prov godkända, %ld kontroller.\n", kontroller);
  else
    printf("ring: %d fel av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
