// Skärmbilden för mikrofontestet. Se visare.h.
//
// Varje bildpunkt får sin färg av avståndet till skärmens mitt och, i bågen
// och markörerna, av vilket steg medurs från klockan 7 den ligger i. Vilka
// rader som ändras räknas ur en tabell över vilka rader varje steg rör.

#include "visare.h"

#include <math.h>
#include <string.h>

namespace visare {

namespace {

// Skärmens mitt ligger mellan fyra bildpunkter. Därför räknas lägen i halva
// bildpunkter från mitten: X = 2x - 411, alltid udda och aldrig noll.
constexpr int MITT2 = BREDD - 1;
constexpr int32_t kv(int radie) { return 4 * radie * radie; }   // radie i bildpunkter, i samma mått som X*X + Y*Y

// Radier i bildpunkter från skärmens mitt.
constexpr int R_MITT = 62;           // mittens skiva
constexpr int R_MITT_HAL = 46;       // hålet när mitten ritas som ring
constexpr int R_PRICKBANA = 96;      // prickarnas mittpunkter
constexpr int R_PRICK = 9;
constexpr int R_REF_INRE = 132;      // referensens markör
constexpr int R_MEDEL_INRE = 146;    // medelvärdets markör
constexpr int R_STRECK_INRE = 152;   // strecken var tionde dB
constexpr int R_MARK_YTTRE = 162;
constexpr int R_RING_INRE = 168;     // bågen
constexpr int R_RING_YTTRE = 196;

// Halva bredden i steg. En markör på steg p täcker p - bredd till p + bredd.
constexpr int BREDD_TOPP = 2;
constexpr int BREDD_MEDEL = 3;
constexpr int BREDD_REF = 3;

constexpr float BAGE_GRADER = 300.0f;    // bågens längd
constexpr float START_GRADER = 210.0f;   // klockan 7, räknat medurs från klockan 12
constexpr int STEG_PER_STRECK = 40;      // 10 dB

// Prickarnas mittpunkter i halva bildpunkter: klockan 1 till 12 på en cirkel
// med radien R_PRICKBANA. 192 * sin(30) = 96 och 192 * cos(30) = 166.
constexpr int ANTAL_PRICKAR = ljudniva::PRICKAR_MAX;
constexpr int16_t PRICK_X[ANTAL_PRICKAR] = {96, 166, 192, 166, 96, 0, -96, -166, -192, -166, -96, 0};
constexpr int16_t PRICK_Y[ANTAL_PRICKAR] = {-166, -96, 0, 96, 166, 192, 166, 96, 0, -96, -166, -192};

Bild visad = {0, -1, -1, -1, INGEN_REFERENS, 0, 0, VANLIGT};
bool allt = true;
uint8_t radAndrad[HOJD];
int bandLage = 0;
// Första och sista rad som varje steg rör: i bågen, och i markörerna och
// strecken innanför den.
struct Radspann {
  int16_t forsta[STEG], sista[STEG];
};
Radspann radIBagen, radInnanfor;

// Steget för en punkt i halva bildpunkter från mitten. -1 i öppningen nedtill.
// Arcus tangens räknas med ett polynom (Abramowitz och Stegun 4.4.49, fel
// under 0,001 grader). Det är mycket snabbare än atan2f på kortet, och
// tabellen och ritningen använder samma funktion, så de stämmer med varandra.
int stegFor(int X, int Y) {
  float ax = X < 0 ? static_cast<float>(-X) : static_cast<float>(X);
  float ay = Y < 0 ? static_cast<float>(-Y) : static_cast<float>(Y);
  bool brant = ax < ay;                    // närmare den lodräta axeln
  float a = brant ? ax / ay : ay / ax;     // 0 till 1
  float a2 = a * a;
  float v = a * (0.9998660f + a2 * (-0.3302995f + a2 * (0.1801410f + a2 * (-0.0851330f + a2 * 0.0208351f))));
  v *= 57.29578f;                          // grader från närmaste axel, 0 till 45
  if (!brant) v = 90.0f - v;               // grader från den lodräta axeln, 0 till 90
  // Medurs från klockan 12. Y växer nedåt på skärmen.
  float medurs;
  if (X > 0) medurs = Y < 0 ? v : 180.0f - v;
  else medurs = Y < 0 ? 360.0f - v : 180.0f + v;
  float s = medurs - START_GRADER;
  if (s < 0.0f) s += 360.0f;
  if (s >= BAGE_GRADER) return -1;
  int k = static_cast<int>(s * (static_cast<float>(STEG) / BAGE_GRADER));
  return k < STEG ? k : STEG - 1;
}

void markRader(int y0, int y1) {
  if (y0 < 0) y0 = 0;
  if (y1 > HOJD - 1) y1 = HOJD - 1;
  for (int y = y0; y <= y1; ++y) radAndrad[y] = 1;
}

// Raderna som en cirkel med radien r kring mitten rör, med en rad till godo.
void markRadie(int r) { markRader(HOJD / 2 - r - 2, HOJD / 2 + r + 1); }

void markSteg(const Radspann &t, int s0, int s1) {
  if (s0 < 0) s0 = 0;
  if (s1 > STEG - 1) s1 = STEG - 1;
  for (int s = s0; s <= s1; ++s)
    if (t.forsta[s] <= t.sista[s]) markRader(t.forsta[s], t.sista[s]);
}

void markMarkor(const Radspann &t, int steg, int bredd) {
  if (steg < 0) return;
  markSteg(t, steg - bredd, steg + bredd);
}

int16_t inom(int v, int lagst, int hogst) {
  return static_cast<int16_t>(v < lagst ? lagst : v > hogst ? hogst : v);
}

bool iMarkor(int s, int steg, int bredd) { return steg >= 0 && s >= steg - bredd && s <= steg + bredd; }

uint16_t mittensFarg(uint8_t mitt) {
  switch (mitt) {
    case MATER_SVAG: return FARG_MITT_SVAG;
    case MATER_STARK: return FARG_MITT_STARK;
    case LIKA: return FARG_LIKA;
    case LAGRE: return FARG_LAGRE;
    case MYCKET_LAGRE: return FARG_MYCKET_LAGRE;
    case HOGRE: return FARG_HOGRE;
    default: return FARG_MITT_INGEN;
  }
}

uint16_t sparetsFarg(uint8_t spar) {
  switch (spar) {
    case KLIPPER: return FARG_SPAR_KLIPPER;
    case INGA_DATA: return FARG_SPAR_INGA_DATA;
    default: return FARG_SPAR;
  }
}

// Färgen för punkten (X, Y) i halva bildpunkter från mitten. d2 = X*X + Y*Y.
uint16_t fargFor(int X, int Y, int32_t d2, uint16_t mittFarg, uint16_t sparFarg, uint16_t tandFarg) {
  if (d2 > kv(R_RING_YTTRE)) return SVART;

  if (d2 <= kv(R_MITT)) {
    if (visad.ihalig && d2 < kv(R_MITT_HAL)) return SVART;
    return mittFarg;
  }

  if (d2 < kv(R_REF_INRE)) {
    if (d2 < kv(R_PRICKBANA - R_PRICK) || d2 > kv(R_PRICKBANA + R_PRICK)) return SVART;
    for (int i = 0; i < ANTAL_PRICKAR; ++i) {
      int dx = X - PRICK_X[i], dy = Y - PRICK_Y[i];
      if (dx * dx + dy * dy <= kv(R_PRICK)) return i < visad.prickar ? mittFarg : FARG_PRICK_SLACKT;
    }
    return SVART;
  }

  if (d2 > kv(R_MARK_YTTRE) && d2 < kv(R_RING_INRE)) return SVART;   // mellanrummet
  int s = stegFor(X, Y);
  if (s < 0) return SVART;                                           // öppningen nedtill

  if (d2 >= kv(R_RING_INRE)) {   // bågen
    if (iMarkor(s, visad.topp, BREDD_TOPP)) return FARG_TOPP;
    return s < visad.niva ? tandFarg : sparFarg;
  }

  // Innanför bågen: markörer och streck.
  if (d2 >= kv(R_MEDEL_INRE) && iMarkor(s, visad.medel, BREDD_MEDEL)) return FARG_MEDEL;
  if (iMarkor(s, visad.referens, BREDD_REF)) return FARG_REFERENS;
  if (d2 >= kv(R_STRECK_INRE)) {
    // Ett streck är två steg brett: sista steget före var tionde dB och
    // första efter. I bågens ändar ligger båda stegen innanför änden.
    int rest = s % STEG_PER_STRECK;
    if (rest == 0 || rest == STEG_PER_STRECK - 1 || s == 1 || s == STEG - 2) {
      int streck = (s + 2) / STEG_PER_STRECK;   // 0 är -90 dB, 9 är 0 dB
      return streck % 3 == 0 ? FARG_STRECK_STORT : FARG_STRECK;
    }
  }
  return SVART;
}

}  // namespace

int stegForDb(float db) {
  if (!(db > SKALA_MIN_DB)) return 0;   // också om talet inte är ett tal
  if (db >= SKALA_MAX_DB) return STEG;
  return static_cast<int>((db - SKALA_MIN_DB) * (static_cast<float>(STEG) / (SKALA_MAX_DB - SKALA_MIN_DB)) + 0.5f);
}

int stegForPunkt(int x, int y) { return stegFor(2 * x - MITT2, 2 * y - MITT2); }

Bild bildAv(const ljudniva::Niva &n, const ljudniva::Jamforelse &j, bool blink) {
  Bild b = {0, -1, -1, -1, INGEN_REFERENS, 0, 0, VANLIGT};
  if (n.fonster > 0) {
    b.niva = static_cast<int16_t>(stegForDb(n.jamn));
    b.topp = static_cast<int16_t>(stegForDb(n.topp));
  }
  if (n.sekunder > 0) {
    b.medel = static_cast<int16_t>(stegForDb(n.sekund));
    if (n.ingaData) b.spar = INGA_DATA;
    else if (n.klippta > 0) b.spar = KLIPPER;
  }

  float d = 0.0f;
  if (j.mater) {
    b.mitt = blink ? MATER_STARK : MATER_SVAG;
  } else {
    if (j.harReferens) b.referens = static_cast<int16_t>(stegForDb(j.referens));
    if (ljudniva::skillnad(j, &d)) {
      switch (ljudniva::bedom(d)) {
        case ljudniva::LIKA: b.mitt = LIKA; break;
        case ljudniva::LAGRE: b.mitt = LAGRE; break;
        case ljudniva::MYCKET_LAGRE: b.mitt = MYCKET_LAGRE; break;
        default: b.mitt = HOGRE; break;
      }
      b.prickar = static_cast<uint8_t>(ljudniva::prickar(d));
      float m = 0.0f, spridning = 0.0f;
      if (ljudniva::medel(j, &m, &spridning) && spridning > ljudniva::STADIG_DB) b.ihalig = 1;
    }
  }
  return b;
}

void start() {
  for (int s = 0; s < STEG; ++s) {
    radIBagen.forsta[s] = radInnanfor.forsta[s] = HOJD;
    radIBagen.sista[s] = radInnanfor.sista[s] = -1;
  }
  for (int y = 0; y < HOJD; ++y) {
    int Y = 2 * y - MITT2;
    for (int x = 0; x < BREDD; ++x) {
      int X = 2 * x - MITT2;
      int32_t d2 = X * X + Y * Y;
      if (d2 < kv(R_REF_INRE) || d2 > kv(R_RING_YTTRE)) continue;
      if (d2 > kv(R_MARK_YTTRE) && d2 < kv(R_RING_INRE)) continue;
      int s = stegFor(X, Y);
      if (s < 0) continue;
      Radspann &t = d2 >= kv(R_RING_INRE) ? radIBagen : radInnanfor;
      if (y < t.forsta[s]) t.forsta[s] = static_cast<int16_t>(y);
      if (y > t.sista[s]) t.sista[s] = static_cast<int16_t>(y);
    }
  }
  visad = {0, -1, -1, -1, INGEN_REFERENS, 0, 0, VANLIGT};
  memset(radAndrad, 0, sizeof(radAndrad));
  bandLage = 0;
  allt = true;
}

void visa(const Bild &b) {
  Bild ny = b;
  ny.niva = inom(ny.niva, 0, STEG);
  ny.topp = inom(ny.topp, -1, STEG);
  ny.medel = inom(ny.medel, -1, STEG);
  ny.referens = inom(ny.referens, -1, STEG);
  if (ny.prickar > ANTAL_PRICKAR) ny.prickar = ANTAL_PRICKAR;
  ny.ihalig = ny.ihalig ? 1 : 0;

  if (allt) {
    markRader(0, HOJD - 1);
    allt = false;
  } else {
    if (ny.spar != visad.spar) markRadie(R_RING_YTTRE);
    if (ny.niva != visad.niva) {
      int lagst = ny.niva < visad.niva ? ny.niva : visad.niva;
      int hogst = ny.niva < visad.niva ? visad.niva : ny.niva;
      markSteg(radIBagen, lagst, hogst - 1);
    }
    if (ny.topp != visad.topp) {
      markMarkor(radIBagen, visad.topp, BREDD_TOPP);
      markMarkor(radIBagen, ny.topp, BREDD_TOPP);
    }
    if (ny.medel != visad.medel) {
      markMarkor(radInnanfor, visad.medel, BREDD_MEDEL);
      markMarkor(radInnanfor, ny.medel, BREDD_MEDEL);
    }
    if (ny.referens != visad.referens) {
      markMarkor(radInnanfor, visad.referens, BREDD_REF);
      markMarkor(radInnanfor, ny.referens, BREDD_REF);
    }
    if (ny.mitt != visad.mitt || ny.ihalig != visad.ihalig) markRadie(R_MITT);
    if (ny.mitt != visad.mitt || ny.prickar != visad.prickar) markRadie(R_PRICKBANA + R_PRICK);
  }
  visad = ny;
  bandLage = 0;
}

void allaRader() { allt = true; }

int andradeRader() {
  int n = 0;
  for (int y = 0; y < HOJD; ++y) n += radAndrad[y];
  return n;
}

bool nastaBand(int maxRader, int *y0, int *rader) {
  if (maxRader < 1) maxRader = 1;
  while (bandLage < HOJD && !radAndrad[bandLage]) ++bandLage;
  if (bandLage >= HOJD) {
    bandLage = 0;
    return false;
  }
  int n = 0;
  *y0 = bandLage;
  while (bandLage < HOJD && radAndrad[bandLage] && n < maxRader) {
    radAndrad[bandLage] = 0;
    ++bandLage;
    ++n;
  }
  *rader = n;
  return true;
}

void ritaRader(int y0, int rader, uint16_t *buf) {
  uint16_t mittFarg = mittensFarg(visad.mitt);
  uint16_t sparFarg = sparetsFarg(visad.spar);
  uint16_t tandFarg = visad.spar == KLIPPER ? FARG_TAND_KLIPPER : FARG_TAND;
  for (int r = 0; r < rader; ++r) {
    int Y = 2 * (y0 + r) - MITT2;
    int32_t y2 = Y * Y;
    uint16_t *rad = buf + r * BREDD;
    for (int x = 0; x < BREDD; ++x) {
      int X = 2 * x - MITT2;
      rad[x] = fargFor(X, Y, X * X + y2, mittFarg, sparFarg, tandFarg);
    }
  }
}

}  // namespace visare
