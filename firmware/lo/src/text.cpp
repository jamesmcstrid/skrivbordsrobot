// Text på Los runda skärm. Se text.h.
//
// Varje tecken är en bitmapp med täckning, fyra bitar per bildpunkt. När en
// rad ritas blandas textens färg in med täckningen som styrka, på samma sätt
// som ansiktet blandar ögonens färg mot svart. Tecknens platser räknas ut när
// texten läggs eller byts, inte för varje rad.

#include "text.h"

#include <math.h>
#include <string.h>

namespace text {
namespace {

// Blandar fram över bak. a: 0 till 32. Samma blandning som i ansikte.cpp.
inline uint16_t blanda(uint16_t bak, uint16_t fram, uint32_t a) {
  uint32_t b = (bak | ((uint32_t)bak << 16)) & 0x07E0F81Fu;
  uint32_t f = (fram | ((uint32_t)fram << 16)) & 0x07E0F81Fu;
  uint32_t ut = ((f * a + b * (32u - a)) >> 5) & 0x07E0F81Fu;
  return (uint16_t)(ut | (ut >> 16));
}

// Täckning 0 till 15 blir styrka 0 till 32.
constexpr uint8_t STYRKA[16] = {0, 2, 4, 6, 9, 11, 13, 15, 17, 19, 21, 23, 26, 28, 30, 32};

// Läser nästa tecken ur UTF-8. Felaktiga byte blir ?.
uint16_t nastaKod(const char *&p) {
  uint8_t c = (uint8_t)*p;
  if (c < 0x80) {
    ++p;
    return c;
  }
  int fler = 0;
  uint32_t kod = 0;
  if ((c & 0xE0) == 0xC0) {
    fler = 1;
    kod = c & 0x1F;
  } else if ((c & 0xF0) == 0xE0) {
    fler = 2;
    kod = c & 0x0F;
  } else if ((c & 0xF8) == 0xF0) {
    fler = 3;
    kod = c & 0x07;
  } else {
    ++p;
    return '?';
  }
  ++p;
  for (int i = 0; i < fler; ++i) {
    uint8_t d = (uint8_t)*p;
    if ((d & 0xC0) != 0x80) return '?';   // står kvar på byten, så den läses som nästa tecken
    kod = (kod << 6) | (d & 0x3F);
    ++p;
  }
  return kod > 0xFFFF ? '?' : (uint16_t)kod;
}

const typsnitt::Tecken *sok(const typsnitt::Typsnitt &ts, uint16_t kod) {
  int lo = 0, hi = (int)ts.antalTecken - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    uint16_t k = ts.tecken[m].kod;
    if (k == kod) return &ts.tecken[m];
    if (k < kod) lo = m + 1;
    else hi = m - 1;
  }
  return nullptr;
}

int kern(const typsnitt::Typsnitt &ts, uint16_t a, uint16_t b) {
  uint32_t mal = ((uint32_t)a << 16) | b;
  int lo = 0, hi = (int)ts.antalKern - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    uint32_t k = ((uint32_t)ts.kern[m].forsta << 16) | ts.kern[m].andra;
    if (k == mal) return ts.kern[m].steg;
    if (k < mal) lo = m + 1;
    else hi = m - 1;
  }
  return 0;
}

// Heltal från 1/16 bildpunkt, avrundat. Fungerar också för negativa tal.
inline int avrunda16(int32_t v) { return (int)((v + 8) >> 4); }

inline float maxf(float a, float b) { return a > b ? a : b; }

// Hälften, avrundat nedåt. Fungerar också för negativa tal.
inline int golv2(int v) { return v >= 0 ? v / 2 : -((-v + 1) / 2); }

}  // namespace

const typsnitt::Tecken *hitta(const typsnitt::Typsnitt &ts, uint16_t kod) {
  const typsnitt::Tecken *t = sok(ts, kod);
  return t != nullptr ? t : sok(ts, '?');
}

float platsBredd(int y0, int y1) {
  float a = fabsf((float)y0 - MITT), b = fabsf((float)y1 - MITT);
  float d = a > b ? a : b;   // den kant som ligger längst från mitten
  if (d >= TEXT_RADIE) return 0.0f;
  return 2.0f * sqrtf(TEXT_RADIE * TEXT_RADIE - d * d);
}

float bredd(const typsnitt::Typsnitt &ts, const char *text) {
  int32_t penna = 0;
  uint16_t forra = 0;
  const char *p = text;
  while (*p != 0) {
    uint16_t kod = nastaKod(p);
    const typsnitt::Tecken *t = hitta(ts, kod);
    if (t == nullptr) continue;
    if (forra != 0) penna += kern(ts, forra, t->kod);
    penna += t->steg;
    forra = t->kod;
  }
  return (float)penna / 16.0f;
}

Skylt::Skylt() : antal(0), lage(0) {
  memset(bitar, 0, sizeof(bitar));
  memset(andrad, 0, sizeof(andrad));
}

void Skylt::markera(const Bit &b) {
  if (b.y1 <= b.y0) return;
  int r0 = b.y0 < 0 ? 0 : b.y0;
  int r1 = b.y1 > HOJD ? HOJD : b.y1;
  for (int y = r0; y < r1; ++y) andrad[y] = 1;
}

void Skylt::stall(Bit &b) {
  // Pennans väg i 1/16 bildpunkt, med kerning mellan tecknen.
  int32_t penna[MAX_TECKEN];
  int32_t p16 = 0;
  uint16_t forra = 0;
  b.antal = 0;
  const char *p = b.text;
  while (*p != 0 && b.antal < MAX_TECKEN) {
    uint16_t kod = nastaKod(p);
    const typsnitt::Tecken *t = hitta(*b.ts, kod);
    if (t == nullptr) continue;
    if (forra != 0) p16 += kern(*b.ts, forra, t->kod);
    penna[b.antal] = p16;
    b.tecken[b.antal] = t;
    ++b.antal;
    p16 += t->steg;
    forra = t->kod;
  }

  // Det tecknen täcker, räknat från pennans start.
  int x0 = 1 << 14, x1 = -(1 << 14), y0 = 1 << 14, y1 = -(1 << 14);
  for (int i = 0; i < b.antal; ++i) {
    const typsnitt::Tecken *t = b.tecken[i];
    if (t->b == 0 || t->h == 0) continue;
    int gx = avrunda16(penna[i]) + t->x;
    if (gx < x0) x0 = gx;
    if (gx + t->b > x1) x1 = gx + t->b;
    if (t->y < y0) y0 = t->y;
    if (t->y + t->h > y1) y1 = t->y + t->h;
  }

  // Pennans start i hela bildpunkter, så att varje tecken avrundas likadant
  // oavsett var texten står.
  int start = b.x;
  if (b.just == HOGER) start = b.x - avrunda16(p16);
  else if (b.just == MITTEN && x1 > x0) start = b.x - golv2(x0 + x1);   // mitten av det som täcks hamnar på x
  for (int i = 0; i < b.antal; ++i) b.px[i] = (int16_t)(start + avrunda16(penna[i]));

  if (x1 <= x0) {
    b.x0 = b.x1 = b.y0 = b.y1 = 0;
    return;
  }
  b.x0 = (int16_t)(x0 + start);
  b.x1 = (int16_t)(x1 + start);
  b.y0 = (int16_t)(b.baslinje + y0);
  b.y1 = (int16_t)(b.baslinje + y1);
}

void Skylt::tom() {
  for (int i = 0; i < antal; ++i) markera(bitar[i]);
  antal = 0;
}

int Skylt::lagg(const typsnitt::Typsnitt &ts, const char *text, int x, int baslinje, Justering just, uint16_t farg) {
  if (antal >= MAX_BITAR) return -1;
  Bit &b = bitar[antal];
  memset(&b, 0, sizeof(Bit));
  b.ts = &ts;
  strncpy(b.text, text != nullptr ? text : "", MAX_BYTE - 1);
  b.text[MAX_BYTE - 1] = 0;
  b.x = (int16_t)x;
  b.baslinje = (int16_t)baslinje;
  b.just = just;
  b.farg = farg;
  stall(b);
  markera(b);
  return antal++;
}

void Skylt::byt(int i, const char *text) {
  if (i < 0 || i >= antal) return;
  Bit &b = bitar[i];
  if (text == nullptr) text = "";
  if (strncmp(b.text, text, MAX_BYTE - 1) == 0) return;
  markera(b);
  strncpy(b.text, text, MAX_BYTE - 1);
  b.text[MAX_BYTE - 1] = 0;
  stall(b);
  markera(b);
}

void Skylt::bytFarg(int i, uint16_t farg) {
  if (i < 0 || i >= antal || bitar[i].farg == farg) return;
  bitar[i].farg = farg;
  markera(bitar[i]);
}

const char *Skylt::textFor(int i) const { return (i >= 0 && i < antal) ? bitar[i].text : ""; }

bool Skylt::ruta(int i, int *x0, int *y0, int *x1, int *y1) const {
  if (i < 0 || i >= antal) return false;
  const Bit &b = bitar[i];
  if (b.x1 <= b.x0) return false;
  *x0 = b.x0;
  *y0 = b.y0;
  *x1 = b.x1;
  *y1 = b.y1;
  return true;
}

float Skylt::ytterstaRadie() const {
  float storst = 0.0f;
  for (int i = 0; i < antal; ++i) {
    const Bit &b = bitar[i];
    for (int k = 0; k < b.antal; ++k) {
      const typsnitt::Tecken *t = b.tecken[k];
      if (t->b == 0 || t->h == 0) continue;
      // Teckenrutans hörn, i samma koordinater som ansiktet: punkten x täcker x till x + 1.
      float gx0 = (float)(b.px[k] + t->x), gx1 = gx0 + (float)t->b;
      float gy0 = (float)(b.baslinje + t->y), gy1 = gy0 + (float)t->h;
      float dx = maxf(fabsf(gx0 - MITT), fabsf(gx1 - MITT));
      float dy = maxf(fabsf(gy0 - MITT), fabsf(gy1 - MITT));
      storst = maxf(storst, sqrtf(dx * dx + dy * dy));
    }
  }
  return storst;
}

void Skylt::allaRader() {
  for (int i = 0; i < antal; ++i) markera(bitar[i]);
}

int Skylt::andradeRader() const {
  int n = 0;
  for (int y = 0; y < HOJD; ++y) n += andrad[y];
  return n;
}

bool Skylt::radAndrad(int y) const { return y >= 0 && y < HOJD && andrad[y] != 0; }

bool Skylt::nastaBand(int maxRader, int *y0, int *rader) {
  if (maxRader < 1) return false;
  // Letar från där förra bandet slutade och sedan från början, så att rader
  // som markerats under tiden också kommer med.
  if (lage >= HOJD) lage = 0;
  while (lage < HOJD && !andrad[lage]) ++lage;
  if (lage >= HOJD) {
    lage = 0;
    while (lage < HOJD && !andrad[lage]) ++lage;
    if (lage >= HOJD) return false;
  }
  int borjan = lage, n = 0;
  while (lage < HOJD && andrad[lage] && n < maxRader) {
    andrad[lage] = 0;
    ++lage;
    ++n;
  }
  *y0 = borjan;
  *rader = n;
  return true;
}

void Skylt::ritaRader(int y0, int rader, uint16_t *buf) const {
  for (int i = 0; i < antal; ++i) {
    const Bit &b = bitar[i];
    if (b.y1 <= y0 || b.y0 >= y0 + rader) continue;   // biten rör inte de här raderna
    for (int k = 0; k < b.antal; ++k) {
      const typsnitt::Tecken *t = b.tecken[k];
      if (t->b == 0) continue;
      int gy = b.baslinje + t->y;
      int r0 = gy > y0 ? gy : y0;
      int r1 = gy + t->h < y0 + rader ? gy + t->h : y0 + rader;
      if (r0 < 0) r0 = 0;
      if (r1 > HOJD) r1 = HOJD;
      if (r1 <= r0) continue;
      int gx = b.px[k] + t->x;
      int c0 = gx < 0 ? -gx : 0;
      int c1 = gx + t->b > BREDD ? BREDD - gx : t->b;
      const uint8_t *bild = b.ts->bild + t->start;
      for (int y = r0; y < r1; ++y) {
        uint16_t *rad = buf + (y - y0) * BREDD + gx;
        uint32_t n = (uint32_t)(y - gy) * t->b + (uint32_t)c0;   // bildpunktens nummer i bitmappen
        for (int c = c0; c < c1; ++c, ++n) {
          uint8_t v = bild[n >> 1];
          v = (n & 1u) ? (v & 0x0F) : (v >> 4);
          if (v == 0) continue;
          rad[c] = v == 15 ? b.farg : blanda(rad[c], b.farg, STYRKA[v]);
        }
      }
    }
  }
}

}  // namespace text
