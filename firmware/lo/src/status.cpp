// status: statusringen och en kort text ovanpå ansiktet. Se status.h.

#include "status.h"

#include <math.h>
#include <string.h>

#include "ansikte.h"
#include "text.h"

namespace status {

namespace {

static_assert(BREDD == ansikte::BREDD && HOJD == ansikte::HOJD, "status och ansiktet ska ha samma skärm");
static_assert(BREDD == text::BREDD && HOJD == text::HOJD, "status och texten ska ha samma skärm");

constexpr float MITT = 206.0f;         // skärmens mitt, samma som i ansiktet
constexpr float RING_INRE = 196.5f;    // samma ring som i ansikte.cpp och firmware/text-test
constexpr float RING_YTTRE = 203.5f;
constexpr float TVA_PI = 6.2831853f;
constexpr float HALVT_VARV = 3.14159265f;   // pi. Inte PI, som Arduino.h har som makro

// Paletten DR10 (B24, docs/formgivning.md) och textens färger ur firmware/text-test.
constexpr uint16_t GUL = text::rgb(0xF1, 0xB7, 0x3A);
constexpr uint16_t GRON = text::rgb(0x0D, 0x70, 0x3F);
constexpr uint16_t ROD = text::rgb(0xE6, 0x42, 0x3A);
constexpr uint16_t LJUS = text::rgb(0xD3, 0xD8, 0xD2);     // ljus grågrön: rad ett, och ringen när en uppdatering tas emot
constexpr uint16_t DAMPAD = text::rgb(0x89, 0x8C, 0x89);   // samma grågröna, svagare: rad två

int kandidatNu = TYPSNITT;
Ring ringNu = AV;
uint16_t fylldNu = FULL;
text::Skylt skylt;
uint8_t ringAndrad[HOJD];   // ringens egna ändrade rader
uint8_t mask[HOJD];         // alla rader som ska ritas i den här bilden
int lage = 0;               // var nastaBand letar
uint16_t tack[BREDD + 1];   // ringens täckning i raden som ritas, 0 till 256

inline uint16_t blanda(uint16_t bak, uint16_t fram, uint32_t a) {   // a: 0 till 32, samma som i ansikte.cpp
  uint32_t b = (bak | ((uint32_t)bak << 16)) & 0x07E0F81Fu;
  uint32_t f = (fram | ((uint32_t)fram << 16)) & 0x07E0F81Fu;
  uint32_t ut = ((f * a + b * (32u - a)) >> 5) & 0x07E0F81Fu;
  return (uint16_t)(ut | (ut >> 16));
}

void markera(int fran, int till) {   // raderna fran till till - 1
  if (fran < 0) fran = 0;
  if (till > HOJD) till = HOJD;
  for (int y = fran; y < till; ++y) ringAndrad[y] = 1;
}

void markeraRingen() { markera((int)floorf(MITT - RING_YTTRE) - 1, (int)ceilf(MITT + RING_YTTRE) + 2); }

// Märker raderna där ringens båge mellan fyllnad a och b ligger. Bågen räknas
// medurs från toppen. På bågen är y = MITT - r cos(v), så den högsta och lägsta
// raden finns i bågens ändar eller rakt nedåt (v = HALVT_VARV).
void markeraBage(uint16_t a, uint16_t b) {
  if (a > b) {
    uint16_t t = a;
    a = b;
    b = t;
  }
  float v0 = (float)a * TVA_PI / (float)FULL, v1 = (float)b * TVA_PI / (float)FULL;
  float vinklar[3] = {v0, v1, HALVT_VARV};
  int n = (v0 <= HALVT_VARV && HALVT_VARV <= v1) ? 3 : 2;
  float ymin = (float)HOJD, ymax = 0.0f;
  for (int i = 0; i < n; ++i) {
    float c = cosf(vinklar[i]);
    float ya = MITT - RING_INRE * c, yb = MITT - RING_YTTRE * c;
    ymin = fminf(ymin, fminf(ya, yb));
    ymax = fmaxf(ymax, fmaxf(ya, yb));
  }
  // Två rader till åt varje håll: kantutjämningen och bildpunkternas mitt.
  markera((int)floorf(ymin) - 2, (int)ceilf(ymax) + 3);
}

// Lägger täckning mellan x0 och x1 i en delrad (64 per hel bildpunkt).
void laggTill(float x0, float x1) {
  if (x0 < 0.0f) x0 = 0.0f;
  if (x1 > (float)BREDD) x1 = (float)BREDD;
  if (x1 <= x0) return;
  int i0 = (int)x0, i1 = (int)x1;
  if (i0 == i1) {
    tack[i0] += (uint16_t)(64.0f * (x1 - x0) + 0.5f);
    return;
  }
  tack[i0] += (uint16_t)(64.0f * ((float)(i0 + 1) - x0) + 0.5f);
  for (int i = i0 + 1; i < i1; ++i) tack[i] += 64;
  if (i1 < BREDD) tack[i1] += (uint16_t)(64.0f * (x1 - (float)i1) + 0.5f);
}

// Ringen i rad y, med samma kantutjämning som ringen i ansiktet: fyra
// delrader per rad och täckning per bildpunkt. När ringen är delvis fylld
// avgör vinkeln till bildpunktens mitt om den får den fyllda färgen.
void ritaRing(int y, uint16_t *rad) {
  const float yttre2 = RING_YTTRE * RING_YTTRE, inre2 = RING_INRE * RING_INRE;
  bool nagot = false;
  for (int k = 0; k < 4; ++k) {
    float d = (float)y + 0.125f + 0.25f * (float)k - MITT, d2 = d * d;
    if (d2 >= yttre2) continue;
    nagot = true;
    float ute = sqrtf(yttre2 - d2);
    if (d2 < inre2) {
      float inne = sqrtf(inre2 - d2);
      laggTill(MITT - ute, MITT - inne);
      laggTill(MITT + inne, MITT + ute);
    } else {
      laggTill(MITT - ute, MITT + ute);
    }
  }
  if (!nagot) return;
  const uint16_t full = farg(ringNu), rest = matt(ringNu);
  const bool delvis = fylldNu > 0 && fylldNu < FULL;
  const uint16_t hel = fylldNu >= FULL ? full : rest;
  const float dy = (float)y + 0.5f - MITT;
  for (int x = 0; x < BREDD; ++x) {
    uint32_t c = tack[x];
    if (c == 0) continue;
    tack[x] = 0;
    uint32_t a = (c + 4u) >> 3;
    if (a > 32u) a = 32u;
    uint16_t f = hel;
    if (delvis) {
      float v = atan2f((float)x + 0.5f - MITT, -dy);
      if (v < 0.0f) v += TVA_PI;
      f = v * ((float)FULL / TVA_PI) < (float)fylldNu ? full : rest;
    }
    rad[x] = blanda(rad[x], f, a);
  }
}

void byggText() {
  skylt.tom();
  if (ringNu == AV) return;
  const typsnitt::Kandidat &k = typsnitt::KANDIDATER[kandidatNu];
  const int mitt = (int)MITT;
  skylt.lagg(*k.stor, rubrik(ringNu), mitt, BASLINJE_RUBRIK, text::MITTEN, LJUS);
  skylt.lagg(*k.liten, rad2(ringNu), mitt, BASLINJE_RAD2, text::MITTEN, DAMPAD);
}

}  // namespace

const char *namn(Ring r) {
  switch (r) {
    case AV: return "av";
    case SAKERT: return "gul, säkert läge";
    case VANTAR: return "grön, väntar på intyg";
    case TAR_EMOT: return "ljus, tar emot en uppdatering";
    case BACKAR: return "röd, backar";
    default: return "okänd";
  }
}

uint16_t farg(Ring r) {
  switch (r) {
    case SAKERT: return GUL;
    case VANTAR: return GRON;
    case TAR_EMOT: return LJUS;
    case BACKAR: return ROD;
    default: return 0;
  }
}

uint16_t matt(Ring r) { return blanda(0, farg(r), 8); }   // en fjärdedel av färgen mot svart

// Korta texter: rad två rymmer 216 till 227 punkter i den lilla storleken.
// test/status-prov.cpp provar att alla ryms med alla tre typsnitten.
const char *rubrik(Ring r) {
  switch (r) {
    case SAKERT: return "Säkert läge";
    case VANTAR: return "Ny version";
    case TAR_EMOT: return "Ny version";
    case BACKAR: return "Backar";
    default: return "";
  }
}

const char *rad2(Ring r) {
  switch (r) {
    case SAKERT: return "Servona är av";
    case VANTAR: return "Väntar på intyg";
    case TAR_EMOT: return "Tas emot";
    case BACKAR: return "Till förra";
    default: return "";
  }
}

Ring valj(const Lage &l) {
  if (l.tarEmot) return TAR_EMOT;
  if (l.backar) return BACKAR;
  if (l.sakert) return SAKERT;
  if (l.vantar) return VANTAR;
  return AV;
}

uint16_t andel(uint32_t klart, uint32_t totalt) {
  if (totalt == 0) return 0;
  if (klart >= totalt) return FULL;
  return (uint16_t)(((uint64_t)klart * FULL) / totalt);
}

void start(int kandidat) {
  kandidatNu = (kandidat >= 0 && kandidat < typsnitt::ANTAL_KANDIDATER) ? kandidat : 0;
  ringNu = AV;
  fylldNu = FULL;
  skylt.tom();
  memset(ringAndrad, 0, sizeof(ringAndrad));
  memset(mask, 1, sizeof(mask));   // första bilden ritar hela skärmen
  memset(tack, 0, sizeof(tack));
  lage = 0;
}

void satt(Ring r, uint16_t f) {
  if (r >= ANTAL_RINGAR) r = AV;
  if (f > FULL) f = FULL;
  if (r != ringNu) {
    if (ringNu != AV || r != AV) markeraRingen();
    ringNu = r;
    fylldNu = f;
    byggText();
    return;
  }
  if (f != fylldNu) {
    if (ringNu != AV) markeraBage(fylldNu, f);
    fylldNu = f;
  }
}

Ring ring() { return ringNu; }
uint16_t fylld() { return fylldNu; }

float plats(const typsnitt::Typsnitt &ts, int baslinje) {
  return text::platsBredd(baslinje - ts.ovan, baslinje + ts.under);
}

bool ryms(Ring r, int kandidat) {
  if (r == AV) return true;
  if (kandidat < 0 || kandidat >= typsnitt::ANTAL_KANDIDATER) return false;
  const typsnitt::Kandidat &k = typsnitt::KANDIDATER[kandidat];
  return text::bredd(*k.stor, rubrik(r)) <= plats(*k.stor, BASLINJE_RUBRIK) &&
         text::bredd(*k.liten, rad2(r)) <= plats(*k.liten, BASLINJE_RAD2);
}

void samla() {
  int y0 = 0, n = 0;
  while (ansikte::nastaBand(HOJD, &y0, &n))
    for (int y = y0; y < y0 + n; ++y) mask[y] = 1;
  while (skylt.nastaBand(HOJD, &y0, &n))
    for (int y = y0; y < y0 + n; ++y) mask[y] = 1;
  for (int y = 0; y < HOJD; ++y) {
    mask[y] |= ringAndrad[y];
    ringAndrad[y] = 0;
  }
}

bool nastaBand(int maxRader, int *y0, int *rader) {
  if (maxRader < 1) return false;
  if (lage >= HOJD) lage = 0;
  while (lage < HOJD && !mask[lage]) ++lage;
  if (lage >= HOJD) {
    lage = 0;
    while (lage < HOJD && !mask[lage]) ++lage;
    if (lage >= HOJD) return false;
  }
  int borjan = lage, n = 0;
  while (lage < HOJD && mask[lage] && n < maxRader) {
    mask[lage] = 0;
    ++lage;
    ++n;
  }
  *y0 = borjan;
  *rader = n;
  return true;
}

void ritaOvanpa(int y0, int rader, uint16_t *buf) {
  if (ringNu != AV)
    for (int j = 0; j < rader; ++j) ritaRing(y0 + j, buf + j * BREDD);
  skylt.ritaRader(y0, rader, buf);
}

void ritaRader(int y0, int rader, uint16_t *buf) {
  ansikte::ritaRader(y0, rader, buf);
  ritaOvanpa(y0, rader, buf);
}

}  // namespace status
