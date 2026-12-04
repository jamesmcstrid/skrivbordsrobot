// Skärmarna i texttestet. Se skarmar.h.

#include "skarmar.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ansikte.h"

namespace skarmar {
namespace {

using text::BREDD;
using text::HOJD;

constexpr float MITT = text::MITT;
constexpr float RING_INRE = 196.5f;   // samma ring som i ansikte.cpp
constexpr float RING_YTTRE = 203.5f;

// Talens bitar på räknarskärmen, i samma ordning som i Raknare.
int talBit[4] = {-1, -1, -1, -1};

void tal(char *ut, int storlek, uint32_t v) { snprintf(ut, (size_t)storlek, "%lu", (unsigned long)v); }

// Den gula ringen, med samma kantutjämning som ringen i ansiktet: fyra delrader
// per rad och täckning per bildpunkt.
uint16_t tack[BREDD + 1];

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

inline uint16_t blanda(uint16_t bak, uint16_t fram, uint32_t a) {   // a: 0 till 32
  uint32_t b = (bak | ((uint32_t)bak << 16)) & 0x07E0F81Fu;
  uint32_t f = (fram | ((uint32_t)fram << 16)) & 0x07E0F81Fu;
  uint32_t ut = ((f * a + b * (32u - a)) >> 5) & 0x07E0F81Fu;
  return (uint16_t)(ut | (ut >> 16));
}

void ritaRing(int y, uint16_t *rad, uint16_t farg) {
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
  for (int x = 0; x < BREDD; ++x) {
    uint32_t c = tack[x];
    if (c == 0) continue;
    tack[x] = 0;
    uint32_t a = (c + 4u) >> 3;
    if (a > 32u) a = 32u;
    rad[x] = blanda(rad[x], farg, a);
  }
}

}  // namespace

const char *namn(int skarm) {
  switch (skarm) {
    case SAKERT_LAGE: return "Säkert läge";
    case RAKNARE: return "Räknare";
    case TECKENTAVLA: return "Teckentavla";
    default: return "";
  }
}

bool medAnsikte(int skarm) { return skarm == SAKERT_LAGE; }

void bygg(text::Skylt &s, int skarm, const typsnitt::Kandidat &k, const Raknare &r) {
  s.tom();
  for (int &b : talBit) b = -1;
  const typsnitt::Typsnitt &stor = *k.stor, &liten = *k.liten;
  const int mitt = (int)MITT;

  if (skarm == SAKERT_LAGE) {
    // Under ögonen. Ögonen slutar ungefär vid rad 255 när blicken går nedåt.
    s.lagg(stor, "Säkert läge", mitt, 306, text::MITTEN, LJUS);
    s.lagg(liten, "Servona är av", mitt, 344, text::MITTEN, DAMPAD);
  } else if (skarm == RAKNARE) {
    // En rad per orsak: etiketten till vänster, talet till höger.
    const char *etiketter[4] = {"Strömfall", "Vakthund", "Krasch", "Vanlig start"};
    const uint32_t varden[4] = {r.stromfall, r.vakthund, r.krasch, r.vanlig};
    s.lagg(stor, "Omstarter", mitt, 118, text::MITTEN, LJUS);
    for (int i = 0; i < 4; ++i) {
      int baslinje = 172 + 40 * i;
      char buf[12];
      tal(buf, sizeof(buf), varden[i]);
      s.lagg(liten, etiketter[i], 72, baslinje, text::VANSTER, DAMPAD);
      talBit[i] = s.lagg(liten, buf, 340, baslinje, text::HOGER, LJUS);
    }
  } else if (skarm == TECKENTAVLA) {
    s.lagg(stor, "ÅÄÖ åäö", mitt, 112, text::MITTEN, LJUS);
    const char *rader[6] = {"ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz",
                            "0123456789", ".,:-%/()+?"};
    for (int i = 0; i < 6; ++i) s.lagg(liten, rader[i], mitt, 158 + 40 * i, text::MITTEN, LJUS);
  }
}

void visaRaknare(text::Skylt &s, const Raknare &r) {
  const uint32_t varden[4] = {r.stromfall, r.vakthund, r.krasch, r.vanlig};
  for (int i = 0; i < 4; ++i) {
    if (talBit[i] < 0) continue;
    char buf[12];
    tal(buf, sizeof(buf), varden[i]);
    s.byt(talBit[i], buf);
  }
}

void ritaRader(const text::Skylt &s, int skarm, int y0, int rader, uint16_t *buf) {
  if (medAnsikte(skarm)) {
    ansikte::ritaRader(y0, rader, buf);
    for (int j = 0; j < rader; ++j) ritaRing(y0 + j, buf + j * BREDD, GUL);
  } else {
    memset(buf, 0, (size_t)rader * BREDD * sizeof(uint16_t));
  }
  s.ritaRader(y0, rader, buf);
}

}  // namespace skarmar
