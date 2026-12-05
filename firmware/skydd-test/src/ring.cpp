// ring: en statusring längs skärmens kant och en prick. Se ring.h.

#include "ring.h"

#include <math.h>

namespace ring {

namespace {

// Skärmens mitt ligger mellan fyra bildpunkter. Därför räknas allt i halva
// bildpunkter: punkten x har läget 2x - (BREDD - 1) från mitten.
constexpr int32_t YTTRE2 = (2 * YTTRE) * (2 * YTTRE);
constexpr int32_t INRE2 = (2 * INRE) * (2 * INRE);
constexpr int32_t PRICK2 = (2 * PRICK_RADIE) * (2 * PRICK_RADIE);
constexpr float TVA_PI = 6.2831853f;

Bild nu;
int smutsFran = 0, smutsTill = 0;   // rader som ska ritas om: fran till till - 1

void smutsa(int fran, int till) {
  if (fran < 0) fran = 0;
  if (till > HOJD) till = HOJD;
  if (fran >= till) return;
  if (smutsFran >= smutsTill) {
    smutsFran = fran;
    smutsTill = till;
  } else {
    if (fran < smutsFran) smutsFran = fran;
    if (till > smutsTill) smutsTill = till;
  }
}

// Prickens mitt i halva bildpunkter från skärmens mitt, lodrätt.
int32_t prickMitt(uint8_t nere) { return nere ? 2 * PRICK_AVSTAND : -2 * PRICK_AVSTAND; }

void smutsaPrick(uint8_t nere) {
  int mitt = (HOJD - 1 + prickMitt(nere)) / 2;
  smutsa(mitt - PRICK_RADIE - 1, mitt + PRICK_RADIE + 3);
}

}  // namespace

void start() {
  nu = Bild();
  smutsFran = 0;
  smutsTill = HOJD;
}

void satt(const Bild &b) {
  if (b.farg != nu.farg || b.matt != nu.matt || b.fylld != nu.fylld) smutsa(0, HOJD);
  if (b.prick != nu.prick || b.nere != nu.nere) {
    smutsaPrick(nu.nere);
    smutsaPrick(b.nere);
  }
  nu = b;
}

bool nastaBand(int maxRader, int *y0, int *rader) {
  if (smutsFran >= smutsTill || maxRader <= 0) return false;
  int n = smutsTill - smutsFran;
  if (n > maxRader) n = maxRader;
  *y0 = smutsFran;
  *rader = n;
  smutsFran += n;
  return true;
}

void ritaRader(int y0, int rader, uint16_t *buf) {
  const int32_t py = prickMitt(nu.nere);
  const bool delvis = nu.fylld > 0 && nu.fylld < FULL;
  const uint16_t hel = nu.fylld >= FULL ? nu.farg : nu.matt;   // när ringen har en enda färg

  for (int rad = 0; rad < rader; ++rad) {
    const int y = y0 + rad;
    uint16_t *ut = buf + rad * BREDD;
    const int32_t dy = 2 * y - (HOJD - 1);
    const int32_t dy2 = dy * dy;
    const int32_t pdy = dy - py;
    const int32_t pdy2 = pdy * pdy;

    for (int x = 0; x < BREDD; ++x) {
      const int32_t dx = 2 * x - (BREDD - 1);
      const int32_t d2 = dx * dx + dy2;
      uint16_t c = SVART;
      if (d2 <= YTTRE2 && d2 >= INRE2) {
        if (!delvis) {
          c = hel;
        } else {
          // Vinkeln medurs från toppen, som del av ett varv.
          float v = atan2f(static_cast<float>(dx), static_cast<float>(-dy));
          if (v < 0.0f) v += TVA_PI;
          c = v * (static_cast<float>(FULL) / TVA_PI) < static_cast<float>(nu.fylld) ? nu.farg : nu.matt;
        }
      } else if (dx * dx + pdy2 <= PRICK2) {
        c = nu.prick;
      }
      ut[x] = c;
    }
  }
}

}  // namespace ring
