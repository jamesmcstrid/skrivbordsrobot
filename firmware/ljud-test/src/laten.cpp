// Los läten. Se laten.h.
//
// Räknesättet är en rad-för-rad-kopia av MOTOR-blocket i docs/laten-skiss.html.
// Ändras något här ska det ändras där också. Provet i test/ jämför de två,
// prov för prov, och ska ge noll i skillnad.
//
// Talformat: Q16 betyder att 65536 är 1,0. Q15: 32768 är 1,0. Q30: 2^30 är 1,0.
// shr() är en högerskiftning som rundar nedåt, även för negativa tal
// (samma som Math.floor(x / 2^n) i JavaScript).

#include "laten.h"

namespace laten {
namespace {

enum Kurva : uint8_t { RAK, MJUK, SNABB };

// En del av ett läte: en ton som glider från f0 till f1.
struct Del {
  uint16_t ms;         // längd
  uint16_t f0, f1;     // tonhöjd i början och slutet, Hz
  uint8_t styrka;      // procent
  uint16_t in;         // ansats, ms. 0 = fortsätter direkt från förra delen (legato)
  uint16_t ut;         // avklingning, ms
  Kurva kurva;         // hur tonhöjden glider
  uint8_t brus;        // andning, procent
};

struct Late {
  const char *id;
  const char *namn;
  uint8_t antal;
  Del delar[3];
};

// Klangfärg: samma läte, olika ljud.
struct Klang {
  const char *id;
  const char *namn;
  uint8_t ton[4];      // grundton och tre övertoner, procent, summa högst 100
  uint16_t fm;         // FM-djup i hundradels radianer. 0 = ingen FM
  uint8_t fmKvot;      // FM-tonens förhållande till grundtonen, heltal
  uint16_t fmTid;      // ms tills FM-djupet har sjunkit till 37 %
  uint16_t slag;       // ms tills tonen har sjunkit till 37 %. 0 = ingen
  uint8_t vib;         // vibrato i promille av tonhöjden
  uint8_t vibHz;       // vibratots takt i tiondels Hz
  uint8_t brus;        // andning, procent
};

// TABELL-START. Samma tal som LATEN och KLANGER i docs/laten-skiss.html.
const Late LATEN[] = {
  {"hoppar", "Hoppar till", 2, {
    {60, 560, 940, 80, 6, 0, SNABB, 0},
    {120, 940, 860, 80, 0, 110, MJUK, 0}}},
  {"kisar", "Kisar nöjt", 2, {
    {160, 600, 720, 55, 40, 0, MJUK, 0},
    {300, 720, 560, 55, 0, 260, MJUK, 0}}},
  {"nyfiken", "Blir nyfiken", 2, {
    {90, 640, 620, 60, 20, 0, RAK, 0},
    {170, 620, 980, 60, 0, 120, MJUK, 0}}},
  {"skeptisk", "Blir skeptisk", 2, {
    {140, 560, 540, 50, 30, 0, RAK, 0},
    {180, 540, 440, 50, 0, 150, MJUK, 0}}},
  {"ledsen", "Blir ledsen", 1, {
    {520, 660, 430, 45, 80, 300, MJUK, 0}}},
  {"somnar", "Somnar", 1, {
    {560, 560, 420, 35, 140, 360, MJUK, 45}}},
  {"vaknar", "Vaknar", 1, {
    {420, 440, 700, 40, 150, 180, MJUK, 25}}},
};

const Klang KLANGER[] = {
  {"ren", "Ren",     {85, 12, 3, 0},   0,   1, 0,  0,  0, 0,  0},
  {"tra", "Trä",     {100, 0, 0, 0},   120, 4, 18, 70, 0, 0,  0},
  {"nynna", "Nynna", {60, 25, 10, 5},  0,   1, 0,  0,  8, 55, 5},
};
// TABELL-SLUT

constexpr int ANTAL_LATEN = sizeof(LATEN) / sizeof(LATEN[0]);
constexpr int ANTAL_KLANGER = sizeof(KLANGER) / sizeof(KLANGER[0]);

constexpr int64_t TVA32 = 4294967296LL;  // 2^32
constexpr int64_t INC_K = 97392;         // 2^32 / 44100, avrundat
constexpr int64_t FM_K = 6835653;        // 2^32 / (2 pi) / 100, avrundat
constexpr int64_t BRUS_LP = 12583;       // lågpass för andningen, cirka 1,5 kHz (Q16)

// Högerskiftning som rundar nedåt (GCC skiftar aritmetiskt för negativa tal).
inline int64_t shr(int64_t x, int n) { return x >> n; }

// Heltalsdivision som rundar nedåt. b är alltid positivt här.
inline int64_t fdiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if (a % b != 0 && a < 0) --q;
  return q;
}

inline int64_t prov441(int64_t ms) { return fdiv(ms * 441, 10); }   // ms till antal prov

// Sinus för en fas 0..2^32. Svarar -32767..32767. Polynom av femte graden
// på en kvarts period, fel högst cirka 0,00015.
inline int32_t sinq(uint32_t p) {
  int32_t x = static_cast<int32_t>(p >> 16);
  bool neg = x >= 32768;
  if (neg) x -= 32768;
  int32_t t = x <= 16384 ? x : 32768 - x;
  int32_t t2 = (t * t) >> 14;
  int32_t r = 25736 - ((t2 * (10512 - ((1160 * t2) >> 14))) >> 14);
  int32_t y = (t * r) >> 13;
  if (y > 32767) y = 32767;
  return neg ? -y : y;
}

inline int64_t mjuk(int64_t u) { return shr(shr(u * u, 16) * (196608 - 2 * u), 16); }

inline int64_t kurva(Kurva k, int64_t u) {
  if (k == MJUK) return mjuk(u);
  if (k == SNABB) {
    int64_t w = 65536 - u;
    return 65536 - shr(w * w, 16);
  }
  return u;
}

void startaDel(Spelare &s) {
  const Del &d = LATEN[s.late].delar[s.del];
  const Klang &kl = KLANGER[s.klang];
  s.k = 0;
  s.n = prov441(d.ms);
  s.stegN = fdiv(TVA32, s.n);
  s.a = prov441(d.in);
  s.stegA = s.a > 0 ? fdiv(TVA32, s.a) : 0;
  s.r = prov441(d.ut);
  s.stegR = s.r > 0 ? fdiv(TVA32, s.r) : 0;
  s.r0 = s.n - s.r;
  s.styrkaQ = fdiv(static_cast<int64_t>(d.styrka) * 32768, 100);
  int64_t b = static_cast<int64_t>(d.brus) + kl.brus;
  if (b > 100) b = 100;
  s.brusQ = fdiv(b * 32768, 100);
  if (d.in > 0) {   // nytt anslag. En legatodel fortsätter i stället
    s.fmEnv = 1LL << 30;
    s.slagEnv = 1LL << 30;
  }
}

}  // namespace

int antalLaten() { return ANTAL_LATEN; }
const char *latetsId(int late) { return LATEN[late].id; }
const char *latetsNamn(int late) { return LATEN[late].namn; }
int langd(int late) {
  int64_t n = 0;
  for (int i = 0; i < LATEN[late].antal; ++i) n += prov441(LATEN[late].delar[i].ms);
  return static_cast<int>(n);
}
int antalKlanger() { return ANTAL_KLANGER; }
const char *klangensId(int klang) { return KLANGER[klang].id; }
const char *klangensNamn(int klang) { return KLANGER[klang].namn; }

void starta(Spelare &s, int late, int klang, int styrka) {
  s = Spelare();
  if (late < 0 || late >= ANTAL_LATEN || klang < 0 || klang >= ANTAL_KLANGER) return;
  if (styrka < 0) styrka = 0;
  if (styrka > 100) styrka = 100;
  const Klang &kl = KLANGER[klang];
  s.late = static_cast<int8_t>(late);
  s.klang = static_cast<int8_t>(klang);
  s.klar = false;
  s.volymQ = fdiv(static_cast<int64_t>(styrka) * 32768, 100);
  for (int h = 0; h < 4; ++h) s.tonQ[h] = fdiv(static_cast<int64_t>(kl.ton[h]) * 32768, 100);
  s.fmI = static_cast<int64_t>(kl.fm) * FM_K;
  s.fmD = kl.fmTid > 0 ? 65536 - fdiv(65536, prov441(kl.fmTid)) : 65536;
  s.slagD = kl.slag > 0 ? 65536 - fdiv(65536, prov441(kl.slag)) : 65536;
  s.vibQ = fdiv(static_cast<int64_t>(kl.vib) * 65536, 1000);
  s.vibSteg = static_cast<uint32_t>(fdiv(static_cast<int64_t>(kl.vibHz) * INC_K, 10));
  s.brusFro = 22222;
  startaDel(s);
}

int16_t prov(Spelare &s) {
  if (s.klar) return 0;
  const Del &d = LATEN[s.late].delar[s.del];
  const Klang &kl = KLANGER[s.klang];

  // Tonhöjden glider från f0 till f1.
  int64_t u = shr(s.k * s.stegN, 16);
  int64_t fq = static_cast<int64_t>(d.f0) * 65536 + (static_cast<int64_t>(d.f1) - d.f0) * kurva(d.kurva, u);
  if (s.vibQ > 0) {
    fq += shr(shr(fq * s.vibQ, 16) * sinq(s.vibFas), 15);
    s.vibFas += s.vibSteg;
  }
  int64_t inc = shr(fq * INC_K, 16);

  // Tonen: grundton och övertoner, med FM om klangen har det.
  int64_t fmoff = 0;
  if (s.fmI > 0) {
    int64_t i = shr(s.fmI * shr(s.fmEnv, 15), 15);
    uint32_t pm = s.fas * static_cast<uint32_t>(kl.fmKvot);
    fmoff = shr(i * sinq(pm), 15);
    if (s.k >= s.a) s.fmEnv = shr(s.fmEnv * s.fmD, 16);   // anslaget klingar av efter ansatsen
  }
  int64_t summa = 0;
  for (int h = 0; h < 4; ++h) {
    if (s.tonQ[h] == 0) continue;
    uint32_t ph = s.fas * static_cast<uint32_t>(h + 1) + static_cast<uint32_t>(fmoff);
    summa += s.tonQ[h] * sinq(ph);
  }
  int64_t ton = shr(summa, 15);

  // Andning: brus genom två lågpass.
  s.brusFro = s.brusFro * 1664525u + 1013904223u;
  int64_t n = static_cast<int64_t>(s.brusFro >> 16) - 32768;
  s.lp1 += shr((n - s.lp1) * BRUS_LP, 16);
  s.lp2 += shr((s.lp1 - s.lp2) * BRUS_LP, 16);
  int64_t nz = s.lp2 * 3;
  if (nz > 32767) nz = 32767;
  if (nz < -32767) nz = -32767;
  int64_t mix = shr(ton * (32768 - s.brusQ) + nz * s.brusQ, 15);

  // Hölje: mjuk ansats och en avklingning som planar ut mot noll.
  int64_t e = 65536;
  if (s.k < s.a) e = mjuk(shr(s.k * s.stegA, 16));
  if (s.r > 0 && s.k >= s.r0) {
    int64_t j = s.k + 1 - s.r0;
    int64_t v = j >= s.r ? 65536 : shr(j * s.stegR, 16);
    int64_t w = 65536 - v;
    int64_t er = shr(w * w, 16);
    if (er < e) e = er;
  }

  int64_t ut = shr(mix * e, 16);
  ut = shr(ut * s.styrkaQ, 15);
  if (s.slagD < 65536) {
    ut = shr(ut * shr(s.slagEnv, 15), 15);
    if (s.k >= s.a) s.slagEnv = shr(s.slagEnv * s.slagD, 16);
  }
  ut = shr(ut * s.volymQ, 15);
  if (ut > 32767) { ut = 32767; ++s.klippta; }
  if (ut < -32767) { ut = -32767; ++s.klippta; }

  s.fq = fq;
  s.holje = e;
  s.fas += static_cast<uint32_t>(inc);
  if (++s.k >= s.n) {
    if (++s.del >= LATEN[s.late].antal) s.klar = true;
    else startaDel(s);
  }
  return static_cast<int16_t>(ut);
}

int fyll(Spelare &s, int16_t *ut, int antal) {
  int ljud = 0;
  for (int i = 0; i < antal; ++i) {
    if (!s.klar) ++ljud;
    ut[i] = prov(s);
  }
  return ljud;
}

}  // namespace laten
