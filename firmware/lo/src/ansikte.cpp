// Los ansikte. Se ansikte.h.
//
// En kopia av firmware/ansikte-test/src/ansikte.cpp med styrka, korta
// reaktioner, blick utifrån, byte utan blinkning och huvudets rörelse utifrån
// (lutning och förskjutning av blicken). Ritningen rad för rad och
// bokföringen av ändrade rader är oförändrade. Tilläggen ritar inga nya
// former. En lutning gör att ögonen rör fler rader, se byggFormer.
//
// Bilden byggs av några få former: kapslar (ögon, mun, slutna ögon), droppar
// (tårar och svett) och statusringen. Ingen hel bild sparas. Varje rad ritas
// från noll i en buffert: svart bakgrund, ringen och sedan formerna. Det som
// sparas mellan bilderna är vilka rader formerna rörde.
//
// Kanterna jämnas ut så här: varje rad delas i fyra delrader. För varje
// delrad räknas formens vänstra och högra kant ut, och hur mycket av varje
// bildpunkt som täcks läggs i en radbuffert. Sedan blandas färgen in.
//
// Alla decimaltal är float (med f efter talet). Kortet räknar float i
// hårdvara men double i mjukvara, och double i de inre slingorna blir långsamt.

#include "ansikte.h"

#include <math.h>
#include <string.h>

namespace ansikte {
namespace {

constexpr float TAU = 6.2831853f;
constexpr float MITT = 206.0f;          // skärmens mitt
constexpr float OGA_BREDD = 68.0f;
constexpr float OGA_HOJD = 100.0f;
constexpr float OGA_X = 78.0f;          // ögats mitt, avstånd från skärmens mitt
constexpr float OGA_Y = 188.0f;
constexpr float MUN_Y = 280.0f;
constexpr float RING_INRE = 196.5f;
constexpr float RING_YTTRE = 203.5f;

constexpr uint16_t BAK = 0x0000;        // svart
constexpr uint16_t OGA = 0xD6DA;        // skalets ljusa grågröna, #D3D8D2
constexpr uint16_t GRON = 0x0B87;       // statusgrön, #0D703F

// Värden som formar ögonen. De glider mot uttryckets värden.
enum {
  V_LID,      // övre ögonlock, andel av ögat som täcks
  V_LUTNING,  // lockets lutning, minus = yttre hörnet ner
  V_GLAD,     // undre lock i båge, när Lo ler med ögonen
  V_KIS,      // undre lock rakt
  V_RULL,     // hela ansiktet lutar, grader
  V_OLIKA,    // det ena ögat större än det andra
  V_LID_A,    // extra lock på det ena ögat
  V_KIS_A,    // extra kis på det ena ögat
  V_OPPEN,    // 1 = öppet, 0 = slutet
  V_BRED,     // ögats bredd, 1 = normal
  V_HOG,      // ögats höjd, 1 = normal
  V_Y,        // ögonen flyttas upp eller ner
  V_ANTAL
};

struct Utseende {
  const char *namn;
  float v[V_ANTAL];
  float hoppMin, hoppMax;     // sekunder mellan blickens hopp
  float blinkMin, blinkMax;   // sekunder mellan blinkningar
  float vidd;                 // hur långt blicken hoppar
  float andning;              // sekunder per andetag
  float gung;                 // andningens utslag i bildpunkter
  float lag;                  // blicken vilar så här långt ner
  float hallX, hallY;         // blicken vilar åt det här hållet
  float kval;                 // ögonen skälver
  float darr;                 // nervöst skak
  bool langsam;               // långsamma blinkningar
  bool nickar;                // nickar till då och då
  bool flackar;               // blicken far fram och tillbaka
  bool pratar;                // munnen syns
  bool ring;                  // statusringen lyser
  bool sover;
};

Utseende uttryck[ANTAL_UTTRYCK];

Utseende grund(const char *namn) {
  Utseende u;
  memset(&u, 0, sizeof(u));
  u.namn = namn;
  u.v[V_OPPEN] = 1.0f;
  u.v[V_BRED] = 1.0f;
  u.v[V_HOG] = 1.0f;
  u.hoppMin = 1.0f;
  u.hoppMax = 3.2f;
  u.blinkMin = 2.2f;
  u.blinkMax = 5.5f;
  u.vidd = 1.0f;
  u.andning = 4.2f;
  u.gung = 1.6f;
  return u;
}

void byggUttryck() {
  Utseende u;

  u = grund("Vaken");
  uttryck[VAKEN] = u;

  u = grund("Nyfiken");
  u.v[V_RULL] = 9.0f; u.v[V_OLIKA] = 0.09f; u.v[V_LID_A] = 0.12f; u.v[V_OPPEN] = 1.05f;
  u.hoppMin = 0.7f; u.hoppMax = 2.0f; u.blinkMin = 2.5f; u.blinkMax = 6.0f; u.vidd = 1.2f; u.andning = 3.6f;
  uttryck[NYFIKEN] = u;

  u = grund("Glad");
  u.v[V_GLAD] = 1.0f; u.v[V_OPPEN] = 0.92f; u.v[V_BRED] = 1.08f; u.v[V_Y] = -4.0f;
  u.hoppMin = 1.2f; u.hoppMax = 3.5f; u.blinkMin = 2.5f; u.blinkMax = 6.0f; u.vidd = 0.7f; u.andning = 2.4f; u.gung = 3.0f;
  uttryck[GLAD] = u;

  u = grund("Förvånad");
  u.v[V_BRED] = 1.14f; u.v[V_HOG] = 1.2f; u.v[V_Y] = -6.0f;
  u.hoppMin = 2.5f; u.hoppMax = 5.0f; u.blinkMin = 4.0f; u.blinkMax = 8.0f; u.vidd = 0.3f; u.andning = 3.0f;
  uttryck[FORVANAD] = u;

  u = grund("Skeptisk");
  u.v[V_LID] = 0.08f; u.v[V_LID_A] = 0.36f; u.v[V_KIS_A] = 0.24f; u.v[V_OLIKA] = 0.06f; u.v[V_RULL] = -5.0f;
  u.hoppMin = 2.2f; u.hoppMax = 4.5f; u.blinkMin = 3.0f; u.blinkMax = 7.0f; u.vidd = 0.35f; u.andning = 4.6f;
  u.hallX = 13.0f; u.hallY = -2.0f;
  uttryck[SKEPTISK] = u;

  u = grund("Trött");
  u.v[V_LID] = 0.46f; u.v[V_LUTNING] = -0.1f; u.v[V_RULL] = -3.0f;
  u.hoppMin = 2.5f; u.hoppMax = 5.5f; u.blinkMin = 1.6f; u.blinkMax = 3.6f; u.vidd = 0.6f; u.andning = 5.5f;
  u.lag = 6.0f; u.langsam = true; u.nickar = true;
  uttryck[TROTT] = u;

  u = grund("Gråter");
  u.v[V_LID] = 0.2f; u.v[V_LUTNING] = -0.17f; u.v[V_HOG] = 0.94f; u.v[V_Y] = 10.0f;
  u.hoppMin = 2.5f; u.hoppMax = 5.0f; u.blinkMin = 1.6f; u.blinkMax = 3.2f; u.vidd = 0.4f; u.andning = 3.2f;
  u.lag = 8.0f; u.kval = 1.0f; u.langsam = true;
  uttryck[GRATER] = u;

  u = grund("Svettas");
  u.v[V_LID] = 0.05f; u.v[V_LUTNING] = -0.07f; u.v[V_KIS] = 0.1f; u.v[V_BRED] = 0.94f; u.v[V_HOG] = 0.92f;
  u.hoppMin = 0.3f; u.hoppMax = 0.9f; u.blinkMin = 0.9f; u.blinkMax = 2.4f; u.andning = 1.6f;
  u.darr = 1.0f; u.flackar = true;
  uttryck[SVETTAS] = u;

  u = grund("Pratar");
  u.v[V_GLAD] = 0.12f;
  u.hoppMin = 1.5f; u.hoppMax = 3.5f; u.blinkMin = 2.2f; u.blinkMax = 5.0f; u.vidd = 0.6f;
  u.pratar = true;
  uttryck[PRATAR] = u;

  u = grund("Lyssnar");
  u.v[V_LID] = 0.06f; u.v[V_LUTNING] = 0.07f; u.v[V_OPPEN] = 1.04f;
  u.hoppMin = 3.5f; u.hoppMax = 7.0f; u.blinkMin = 3.0f; u.blinkMax = 7.0f; u.vidd = 0.35f; u.andning = 4.6f;
  u.ring = true;
  uttryck[LYSSNAR] = u;

  u = grund("Sover");
  u.v[V_RULL] = -4.0f; u.v[V_OPPEN] = 0.0f;
  u.andning = 6.5f; u.sover = true;
  uttryck[SOVER] = u;
}

// ---------------------------------------------------------------- hjälpare

inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }

// Mjuk övergång från 0 till 1.
float mjuk(float u) {
  if (u < 0.0f) u = 0.0f;
  if (u > 1.0f) u = 1.0f;
  return u * u * (3.0f - 2.0f * u);
}

// Går till 1 men skjuter lite över på vägen. Ger blicken ett litet ryck.
float medRyck(float u) {
  const float c = 1.4f;
  float w = u - 1.0f;
  return 1.0f + (c + 1.0f) * w * w * w + c * w * w;
}

uint32_t fro = 0x2F6E2B1u;

float slump() {   // 0 till 1
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}

float slump(float a, float b) { return a + slump() * (b - a); }

float varv(float fas) {   // håller en vinkel inom ett varv
  while (fas >= TAU) fas -= TAU;
  return fas;
}

// ---------------------------------------------------------------- tillstånd

int vald = 0;
float v[V_ANTAL];
float fart[V_ANTAL];          // bara för de värden som fjädrar

float ring = 0.0f;            // 0 till 1
float darr = 0.0f, kval = 0.0f;
float mun = 0.0f;             // 0 = ingen mun, 1 = hel mun
float ljud = 0.0f;            // hur mycket munnen är öppen just nu
float fasAndning = 0.0f, fasDarr1 = 0.0f, fasDarr2 = 0.0f, fasDarr3 = 0.0f, fasKval = 0.0f;
float fasPrat1 = 0.0f, fasPrat2 = 0.0f, fasPrat3 = 0.0f;

struct Blick {
  float x, y;                 // var blicken är nu
  float fx, fy, tx, ty;       // varifrån och vart
  float ts, td;               // när hoppet började och hur länge det tar
} blick;

struct Blink {
  float t0;
  bool dubbel, langsam;
} blink;

float nastaHopp, nastaBlink, nastaTar, nastaSvett, nastaNick, nick0;
float flackSida = 1.0f, tarSida = 1.0f;

bool pekNere = false;
float pekX = 0.0f, pekY = 0.0f;

float styrkaNu = 1.0f;        // uttryckets styrka, 0 till 1
bool tararPa = false, svettPa = false;
float hopp0 = -9.0f, hoppLangd = 0.7f;   // när Lo hoppade till, och hur länge
float kis0 = -9.0f;           // när Lo började kisa nöjt
bool malPa = false;           // blickens mål utifrån
float malX = 0.0f, malY = 0.0f;
bool lutPa = false;           // lutning utifrån på eller av, och hur många grader
float lutGrader = 0.0f;
float forskX = 0.0f, forskY = 0.0f;   // blickens förskjutning utifrån, bildpunkter
float ritadX = 0.0f, ritadY = 0.0f;   // blicken som den ritades senast, med förskjutningen

struct Oga {
  float cx, cy, ww, hh;       // mitt och storlek före blinkning
  float botten;               // ögats underkant, där tåren samlas
} ogon[2];

struct Droppe {
  bool aktiv, tar;            // tar = tår, annars svett
  float sida;                 // -1 eller 1
  float t0, dx, r, x, y;
};

constexpr int MAX_DROPPAR = 8;
Droppe droppar[MAX_DROPPAR];

// ---------------------------------------------------------------- former

// En form är det konvexa höljet av en eller två cirklar och upp till två raka
// kanter. Det räcker för kapslar (två cirklar och två sidor) och droppar (en
// cirkel och två kanter upp till spetsen). Ögonlocken är halvplan som klipper
// formen, och det glada ögats underkant är en rund urtagning.
struct Form {
  float ax, ay, bx, by, r;
  bool tva;
  uint8_t nSidor;
  float sx[2], sy0[2], sy1[2], sk[2];
  uint8_t nPlan;
  float pa[2], pb[2], pc[2];   // bara sidan pa*x + pb*y <= pc ritas
  bool hal;
  float hx, hy, hr;
  float y0, y1;                // rader som formen rör
  uint8_t vikt;                // styrka per delrad, 0 till 64
};

constexpr int MAX_FORMER = 32;
Form former[MAX_FORMER];
int antalFormer = 0;

float vridC = 1.0f, vridS = 0.0f;   // ansiktets lutning den här bilden
float vridGrader = 0.0f;

// Från ansiktets koordinater till skärmens. Ansiktet vrids kring mitten.
void tillSkarm(float x, float y, float &ux, float &uy) {
  float dx = x - MITT, dy = y - MITT;
  ux = MITT + dx * vridC - dy * vridS;
  uy = MITT + dx * vridS + dy * vridC;
}

Form *nyForm() {
  if (antalFormer >= MAX_FORMER) return nullptr;
  Form *f = &former[antalFormer++];
  memset(f, 0, sizeof(Form));
  f->vikt = 64;
  return f;
}

// Rak kant mellan två punkter på skärmen. Vågräta kanter behövs inte.
void laggSida(Form &f, float x0, float y0, float x1, float y1) {
  if (y1 < y0) {
    float t = x0; x0 = x1; x1 = t;
    t = y0; y0 = y1; y1 = t;
  }
  if (y1 - y0 < 0.001f || f.nSidor >= 2) return;
  int i = f.nSidor++;
  f.sx[i] = x0;
  f.sy0[i] = y0;
  f.sy1[i] = y1;
  f.sk[i] = (x1 - x0) / (y1 - y0);
}

// Kapsel mellan två punkter i ansiktets koordinater.
Form *kapsel(float ax, float ay, float bx, float by, float r) {
  Form *f = nyForm();
  if (f == nullptr) return nullptr;
  tillSkarm(ax, ay, f->ax, f->ay);
  tillSkarm(bx, by, f->bx, f->by);
  f->r = r;
  float dx = f->bx - f->ax, dy = f->by - f->ay;
  float langd = sqrtf(dx * dx + dy * dy);
  if (langd > 0.01f) {
    f->tva = true;
    float nx = -dy / langd * r, ny = dx / langd * r;
    laggSida(*f, f->ax + nx, f->ay + ny, f->bx + nx, f->by + ny);
    laggSida(*f, f->ax - nx, f->ay - ny, f->bx - nx, f->by - ny);
  }
  f->y0 = minf(f->ay, f->by) - r - 1.0f;
  f->y1 = maxf(f->ay, f->by) + r + 1.0f;
  return f;
}

// Halvplan i ansiktets koordinater. Punkterna där (p - P)·n <= 0 ritas.
void halvplan(Form &f, float nx, float ny, float px, float py) {
  float langd = sqrtf(nx * nx + ny * ny);
  if (langd < 0.000001f || f.nPlan >= 2) return;
  nx /= langd;
  ny /= langd;
  float a = nx * vridC - ny * vridS, b = nx * vridS + ny * vridC;
  float ux, uy;
  tillSkarm(px, py, ux, uy);
  int i = f.nPlan++;
  f.pa[i] = a;
  f.pb[i] = b;
  f.pc[i] = a * ux + b * uy;
}

// Droppe med mitten i (x, y). spets = 0 ger en rund droppe, 1 en droppe med
// spetsen uppåt.
void droppe(float x, float y, float r, float spets, float styrka) {
  Form *f = nyForm();
  if (f == nullptr) return;
  tillSkarm(x, y, f->ax, f->ay);
  f->r = r;
  f->vikt = (uint8_t)(styrka * 64.0f + 0.5f);
  f->y0 = f->ay - r - 1.0f;
  f->y1 = f->ay + r + 1.0f;
  float d = 1.0f + 1.2f * spets;
  if (d > 1.02f) {
    float vinkel = acosf(1.0f / d), sn = sinf(vinkel), cs = cosf(vinkel);
    float tx, ty, px, py;
    tillSkarm(x, y - r * d, tx, ty);
    tillSkarm(x + r * sn, y - r * cs, px, py);
    laggSida(*f, tx, ty, px, py);
    tillSkarm(x - r * sn, y - r * cs, px, py);
    laggSida(*f, tx, ty, px, py);
    f->y0 = minf(f->y0, ty - 1.0f);
    f->y1 = maxf(f->y1, ty + 1.0f);
  }
}

void laggOga(Oga &e, float oppen, float lid, float lutning, float kis, float glad, float bage, float sida) {
  float hh = e.hh * oppen;
  float ww = e.ww * (1.0f + 0.14f * (1.0f - minf(1.0f, oppen)));   // lite bredare när det sluts

  if (oppen < 0.12f) {   // slutet öga: en mjuk linje, ritad som sex korta kapslar
    e.botten = e.cy + 4.0f;
    float x0 = e.cx - ww / 2.0f, x1 = e.cx + ww / 2.0f;
    float yKant = e.cy + 2.0f, yMitt = e.cy + 2.0f + 9.0f * bage;
    float fx = x0, fy = yKant;
    for (int i = 1; i <= 6; ++i) {
      float u = (float)i / 6.0f, w = 1.0f - u;
      float x = w * w * x0 + 2.0f * u * w * e.cx + u * u * x1;
      float y = w * w * yKant + 2.0f * u * w * yMitt + u * u * yKant;
      kapsel(fx, fy, x, y, 2.5f);
      fx = x;
      fy = y;
    }
    return;
  }

  float x = e.cx - ww / 2.0f, y = e.cy - hh / 2.0f;
  e.botten = y + hh * (1.0f - maxf(0.0f, kis));
  Form *f = (hh >= ww)
      ? kapsel(e.cx, e.cy - (hh - ww) / 2.0f, e.cx, e.cy + (hh - ww) / 2.0f, ww / 2.0f)
      : kapsel(e.cx - (ww - hh) / 2.0f, e.cy, e.cx + (ww - hh) / 2.0f, e.cy, hh / 2.0f);
  if (f == nullptr) return;

  if (lid > 0.002f || fabsf(lutning) > 0.002f) {   // övre ögonlock: det under linjen ritas
    float yLock = y + hh * lid, k = -sida * lutning * ww;
    halvplan(*f, 2.0f * k, -(ww + 8.0f), x - 4.0f, yLock - k);
  }
  if (kis > 0.002f) halvplan(*f, 0.0f, 1.0f, x, y + hh * (1.0f - kis));   // undre lock, rakt
  if (glad > 0.002f) {   // undre lock i båge
    float radie = ww * 0.95f;
    tillSkarm(e.cx, y + hh + radie - glad * hh * 0.5f, f->hx, f->hy);
    f->hr = radie;
    f->hal = true;
  }
}

void laggDroppar(float t) {
  for (int i = 0; i < MAX_DROPPAR; ++i) {
    Droppe &d = droppar[i];
    if (!d.aktiv) continue;
    const Oga &e = ogon[d.sida < 0.0f ? 0 : 1];
    float a = t - d.t0, y, spets = 0.0f, styrka = 1.0f;
    if (d.tar) {
      if (a < 0.55f) {   // tåren samlas i ögats underkant
        d.r = 7.5f * mjuk(a / 0.55f);
        d.x = e.cx + d.dx * e.ww;
        d.y = e.botten - 2.0f + d.r * 0.6f;
        y = d.y;
      } else {           // den släpper och faller
        float f = a - 0.55f;
        y = d.y + 30.0f * f + 260.0f * f * f;
        spets = mjuk(f / 0.12f);
        if (y - 2.0f * d.r > (float)HOJD + 8.0f) { d.aktiv = false; continue; }
      }
    } else {
      if (a < 0.4f) {    // svettdroppen växer fram vid tinningen
        d.r = 6.0f * mjuk(a / 0.4f);
        d.x = e.cx + d.sida * (e.ww / 2.0f + 15.0f);
        d.y = e.cy - e.hh / 2.0f + 8.0f;
        y = d.y;
        spets = mjuk(a / 0.4f);
      } else {           // och glider långsamt ner
        float f = a - 0.4f;
        y = d.y + 36.0f * f + 28.0f * f * f;
        spets = 1.0f;
        styrka = 1.0f - mjuk((f - 1.0f) / 0.5f);
        if (f > 1.5f) { d.aktiv = false; continue; }
      }
    }
    if (d.r < 0.3f || styrka < 0.02f) continue;
    droppe(d.x, y, d.r, spets, styrka);
  }
}

void nyDroppe(bool tar, float sida, float t) {
  for (int i = 0; i < MAX_DROPPAR; ++i) {
    Droppe &d = droppar[i];
    if (d.aktiv) continue;
    d.aktiv = true;
    d.tar = tar;
    d.sida = sida;
    d.t0 = t;
    d.dx = slump(-0.14f, 0.14f);
    d.r = 0.0f;
    d.x = 0.0f;
    d.y = 0.0f;
    return;
  }
}

// ---------------------------------------------------------------- rörelse

float enBlink(float d, float stang, float hall, float oppna) {
  if (d < 0.0f) return 1.0f;
  if (d < stang) return 1.0f - mjuk(d / stang);
  if (d < stang + hall) return 0.0f;
  if (d < stang + hall + oppna) return mjuk((d - stang - hall) / oppna);
  return 1.0f;
}

// 1 = öppet öga, 0 = slutet.
float blinkVid(float t) {
  float stang = blink.langsam ? 0.14f : 0.07f;
  float hall = blink.langsam ? 0.08f : 0.03f;
  float oppna = blink.langsam ? 0.26f : 0.14f;
  float b = enBlink(t - blink.t0, stang, hall, oppna);
  if (blink.dubbel) b = minf(b, enBlink(t - blink.t0 - (stang + hall + oppna) - 0.05f, stang, hall, oppna));
  return b;
}

// Lo nickar till: locket sjunker, ögonen rycker upp, och sjunker tillbaka.
float nickVid(float d) {
  if (d < 0.0f || d > 3.4f) return 0.0f;
  if (d < 1.9f) return 0.5f * mjuk(d / 1.9f);
  if (d < 2.0f) return 0.5f - (d - 1.9f) / 0.1f;
  if (d < 2.5f) return -0.5f;
  return -0.5f * (1.0f - mjuk((d - 2.5f) / 0.9f));
}

void titta(float t, float x, float y, float tid) {
  blick.fx = blick.x;
  blick.fy = blick.y;
  blick.tx = maxf(-24.0f, minf(24.0f, x));
  blick.ty = maxf(-15.0f, minf(15.0f, y));
  blick.ts = t;
  blick.td = tid > 0.0f ? tid : slump(0.07f, 0.11f);
}

bool hopparNu(float t) { return t - hopp0 < hoppLangd; }

// Rytmen (blickens hopp, blinkningar, andning) följer uttrycket först när det
// är minst halvstarkt. När Lo hoppar till gäller Förvånads rytm.
const Utseende &rytm(float t) {
  if (hopparNu(t)) return uttryck[FORVANAD];
  return (styrkaNu >= 0.5f || uttryck[vald].sover) ? uttryck[vald] : uttryck[VAKEN];
}

void rorPaSig(float t, float dt) {
  const Utseende &bas = uttryck[VAKEN];
  const Utseende &grund = uttryck[vald];       // ringen, munnen, sömnen och nicken
  bool hp = hopparNu(t);
  const Utseende &form = hp ? uttryck[FORVANAD] : grund;
  const float fs = hp ? 1.0f : styrkaNu;        // formen blandas efter styrkan
  const Utseende &m = rytm(t);
  float k = 1.0f - expf(-dt / 0.13f);

  for (int i = 0; i < V_ANTAL; ++i) {
    float mal = bas.v[i] + fs * (form.v[i] - bas.v[i]);
    if (i == V_OPPEN || i == V_BRED || i == V_HOG) {
      // Fjäder: formen skjuter lite över och sätter sig. Korta delsteg håller den stabil.
      const float styvhet = 17.0f, dampning = 0.5f;
      int n = (int)ceilf(dt / 0.004f);
      if (n < 1) n = 1;
      float h = dt / (float)n;
      for (int j = 0; j < n; ++j) {
        fart[i] += (styvhet * styvhet * (mal - v[i]) - 2.0f * dampning * styvhet * fart[i]) * h;
        v[i] += fart[i] * h;
      }
    } else {
      v[i] += (mal - v[i]) * k;
    }
  }

  // Ringen tonar rakt på 0,4 sekunder och står sedan still.
  float ringMal = grund.ring ? 1.0f : 0.0f, ringSteg = dt / 0.4f;
  if (ring < ringMal) ring = minf(ringMal, ring + ringSteg);
  else if (ring > ringMal) ring = maxf(ringMal, ring - ringSteg);

  darr += (form.darr * fs - darr) * k;
  kval += (form.kval * fs - kval) * k;
  mun += ((grund.pratar ? 1.0f : 0.0f) - mun) * (1.0f - expf(-dt / 0.09f));

  // Låtsasprat: stavelser i ojämn takt, med pauser.
  fasPrat1 = varv(fasPrat1 + dt * 7.3f);
  fasPrat2 = varv(fasPrat2 + dt * 2.1f);
  fasPrat3 = varv(fasPrat3 + dt * 0.9f);
  float ra = 0.0f;
  if (grund.pratar && sinf(fasPrat3) > -0.55f)
    ra = fabsf(sinf(fasPrat1)) * (0.55f + 0.45f * sinf(fasPrat2 + 1.0f));
  ljud += (ra - ljud) * (1.0f - expf(-dt / 0.045f));

  fasAndning = varv(fasAndning + dt * TAU / m.andning);
  fasDarr1 = varv(fasDarr1 + dt * TAU * 11.0f);
  fasDarr2 = varv(fasDarr2 + dt * TAU * 17.3f);
  fasDarr3 = varv(fasDarr3 + dt * TAU * 13.1f);
  fasKval = varv(fasKval + dt * TAU * 6.3f);

  if (tararPa && t >= nastaTar) {
    if (slump() < 0.75f) tarSida = -tarSida;
    nyDroppe(true, tarSida, t);
    nastaTar = t + slump(1.2f, 2.6f);
  }
  if (svettPa && t >= nastaSvett) {
    nyDroppe(false, slump() < 0.75f ? 1.0f : -1.0f, t);
    nastaSvett = t + slump(1.5f, 2.8f);
  }
  if (grund.nickar && styrkaNu > 0.6f && t >= nastaNick) {
    nick0 = t;
    nastaNick = t + slump(7.0f, 11.0f);
  }

  if (!grund.sover) {
    // En blinkning som skulle börja under ett hopp väntar tills hoppet är över.
    // Annars döljs bara början av den, och resten syns direkt efter hoppet.
    if (t >= nastaBlink && !hp) {
      blink.t0 = t;
      blink.dubbel = slump() < 0.15f;
      blink.langsam = m.langsam;
      nastaBlink = t + slump(m.blinkMin, m.blinkMax);
    }
    if (pekNere) {   // blicken följer fingret
      if (fabsf(pekX - blick.tx) + fabsf(pekY - blick.ty) > 1.5f) titta(t, pekX, pekY, 0.08f);
      nastaHopp = t + 1.4f;
    } else if (malPa) {   // blicken går mot målet utifrån
      if (fabsf(malX - blick.tx) + fabsf(malY - blick.ty) > 1.5f) titta(t, malX, malY, 0.08f);
      nastaHopp = t + 1.4f;
    } else if (t >= nastaHopp) {
      if (m.flackar) {
        flackSida = -flackSida;
        titta(t, flackSida * slump(10.0f, 21.0f), slump(-3.0f, 3.0f), 0.06f);
      } else {
        float hx = m.hallX, hy = m.hallY + m.lag;
        bool stort = slump() < 0.3f;
        bool hem = (fabsf(blick.x - hx) + fabsf(blick.y - hy) > 9.0f) && slump() < 0.45f;
        if (hem) {
          titta(t, hx, hy, 0.0f);
        } else {
          titta(t, hx + slump(-1.0f, 1.0f) * (stort ? 20.0f : 8.0f) * m.vidd,
                hy + slump(-1.0f, 1.0f) * (stort ? 11.0f : 5.0f) * m.vidd, 0.0f);
        }
        if (stort && slump() < 0.5f && t - blink.t0 > 0.6f && !hp) {   // stora hopp får ofta en blinkning
          blink.t0 = t;
          blink.dubbel = false;
          blink.langsam = m.langsam;
        }
      }
      nastaHopp = t + slump(m.hoppMin, m.hoppMax);
    }
  } else if (fabsf(blick.tx) + fabsf(blick.ty) > 0.5f) {
    titta(t, 0.0f, 0.0f, 0.3f);
  }

  float u = minf(1.0f, (t - blick.ts) / blick.td), e = medRyck(u);
  blick.x = blick.fx + (blick.tx - blick.fx) * e;
  blick.y = blick.fy + (blick.ty - blick.fy) * e;
}

void byggFormer(float t) {
  const Utseende &m = rytm(t);                 // andningens utslag
  const bool sover = uttryck[vald].sover;
  antalFormer = 0;

  // Hela ansiktet vrids kring mitten. Vridningen görs på formernas hörn och
  // mittpunkter (tillSkarm), inte per bildpunkt: en cosf och en sinf per bild.
  // Med en lutning rör ögonen fler rader, cirka 160 · sin(vinkel) fler.
  vridGrader = lutPa ? lutGrader : v[V_RULL];
  float vinkel = vridGrader * (TAU / 360.0f);
  vridC = cosf(vinkel);
  vridS = sinf(vinkel);

  // Blicken som den ritas: blicken och förskjutningen utifrån. Förskjutningen
  // tar den inte längre ut än ±24 och ±15, men blickens eget ryck (medRyck)
  // får skjuta över som förut. Utan förskjutning blir det exakt blicken.
  float gx = blick.x, gy = blick.y;
  if (forskX != 0.0f) gx = maxf(minf(-24.0f, blick.x), minf(maxf(24.0f, blick.x), blick.x + forskX));
  if (forskY != 0.0f) gy = maxf(minf(-15.0f, blick.y), minf(maxf(15.0f, blick.y), blick.y + forskY));
  ritadX = gx;
  ritadY = gy;

  float andas = sinf(fasAndning);
  float b = (sover || hopparNu(t)) ? 1.0f : blinkVid(t);   // ingen blinkning när Lo hoppar till
  float sedanKis = t - kis0;                   // kisar nöjt, ovanpå uttrycket
  float kis = mjuk(sedanKis / 0.2f) * (1.0f - mjuk((sedanKis - 1.0f) / 0.5f));
  float vidgad = pekNere ? 0.07f : 0.0f;
  float djup = gx / 22.0f * 0.06f;   // ögat som blicken går mot blir lite större
  float nick = nickVid(t - nick0);
  float skakX = darr * (sinf(fasDarr1) * 1.3f + sinf(fasDarr2) * 0.7f);
  float skakY = darr * sinf(fasDarr3) * 0.8f;
  float skalv = 1.0f + kval * 0.014f * sinf(fasKval);
  float cy = OGA_Y + v[V_Y] - m.gung * andas + gy + skakY;

  for (int i = 0; i < 2; ++i) {
    float s = i == 0 ? -1.0f : 1.0f;
    float skala = 1.0f + s * djup + (i == 1 ? v[V_OLIKA] : -v[V_OLIKA] * 0.4f);
    Oga &e = ogon[i];
    e.cx = MITT + s * OGA_X + gx + skakX;
    e.cy = cy;
    e.ww = OGA_BREDD * v[V_BRED] * skala;
    e.hh = OGA_HOJD * v[V_HOG] * skala * (1.0f + 0.02f * andas) * skalv * (1.0f + 0.03f * ljud);
    laggOga(e, maxf(0.0f, v[V_OPPEN] + vidgad) * b,
            v[V_LID] + nick + (i == 0 ? v[V_LID_A] : 0.0f), v[V_LUTNING],
            v[V_KIS] + (i == 0 ? v[V_KIS_A] : 0.0f), maxf(v[V_GLAD], kis),
            sover ? 1.0f : 0.35f, s);
  }

  laggDroppar(t);

  if (mun > 0.03f) {   // munnen finns bara när Lo pratar
    float mw = (40.0f + 12.0f * ljud) * mun, mh = minf(mw, 6.0f + 24.0f * ljud);
    float mx = MITT + gx * 0.6f, my = MUN_Y + v[V_Y] * 0.5f + gy * 0.5f;
    kapsel(mx - (mw - mh) / 2.0f, my, mx + (mw - mh) / 2.0f, my, mh / 2.0f);
  }
}

// ---------------------------------------------------------------- rader

uint8_t radNu[HOJD], radForr[HOJD], radAndrad[HOJD];
int antalAndrade = 0, bandLage = 0;
bool allt = true;
int ringVikt = 0;   // ringens styrka i den bild som ritas, 0 till 64

uint16_t tack[BREDD + 1];   // täckning per bildpunkt i raden, 256 = helt täckt
int tackMin = BREDD, tackMax = -1;
uint16_t ogaOverSvart[33];  // ögats färg blandad över svart, 33 steg

inline uint16_t blanda(uint16_t bak, uint16_t fram, uint32_t a) {   // a: 0 till 32
  uint32_t b = (bak | ((uint32_t)bak << 16)) & 0x07E0F81Fu;
  uint32_t f = (fram | ((uint32_t)fram << 16)) & 0x07E0F81Fu;
  uint32_t ut = ((f * a + b * (32u - a)) >> 5) & 0x07E0F81Fu;
  return (uint16_t)(ut | (ut >> 16));
}

// Lägger täckningen från x0 till x1 i radbufferten. vikt är 64 för en hel delrad.
void laggTill(float x0, float x1, int vikt) {
  if (x0 < 0.0f) x0 = 0.0f;
  if (x1 > (float)BREDD) x1 = (float)BREDD;
  if (x1 <= x0) return;
  int i0 = (int)x0, i1 = (int)x1;
  if (i0 < tackMin) tackMin = i0;
  if (i0 == i1) {
    tack[i0] += (uint16_t)((float)vikt * (x1 - x0) + 0.5f);
    if (i0 > tackMax) tackMax = i0;
    return;
  }
  tack[i0] += (uint16_t)((float)vikt * ((float)(i0 + 1) - x0) + 0.5f);
  for (int i = i0 + 1; i < i1; ++i) tack[i] += (uint16_t)vikt;
  if (i1 < BREDD) {
    tack[i1] += (uint16_t)((float)vikt * (x1 - (float)i1) + 0.5f);
    if (i1 > tackMax) tackMax = i1;
  } else if (BREDD - 1 > tackMax) {
    tackMax = BREDD - 1;
  }
}

// Blandar in färgen där raden har täckning och tömmer radbufferten.
void blandaRad(uint16_t *rad, uint16_t farg, const uint16_t *overSvart) {
  for (int x = tackMin; x <= tackMax; ++x) {
    uint32_t c = tack[x];
    if (c == 0) continue;
    tack[x] = 0;
    uint32_t a = (c + 4u) >> 3;
    if (a > 32u) a = 32u;
    rad[x] = (overSvart != nullptr && rad[x] == BAK) ? overSvart[a] : blanda(rad[x], farg, a);
  }
  tackMin = BREDD;
  tackMax = -1;
}

// Formens vänstra och högra kant på höjden y. false om formen inte når dit.
bool kanter(const Form &f, float y, float &x0, float &x1) {
  float lo = 1.0e9f, hi = -1.0e9f, rr = f.r * f.r;
  float d = y - f.ay;
  if (d * d < rr) {
    float s = sqrtf(rr - d * d);
    lo = f.ax - s;
    hi = f.ax + s;
  }
  if (f.tva) {
    d = y - f.by;
    if (d * d < rr) {
      float s = sqrtf(rr - d * d);
      lo = minf(lo, f.bx - s);
      hi = maxf(hi, f.bx + s);
    }
  }
  for (int i = 0; i < f.nSidor; ++i) {
    if (y < f.sy0[i] || y > f.sy1[i]) continue;
    float x = f.sx[i] + (y - f.sy0[i]) * f.sk[i];
    lo = minf(lo, x);
    hi = maxf(hi, x);
  }
  if (hi <= lo) return false;

  for (int i = 0; i < f.nPlan; ++i) {   // ögonlocken klipper
    float a = f.pa[i], rest = f.pc[i] - f.pb[i] * y;
    if (fabsf(a) < 0.0001f) {
      if (rest < 0.0f) return false;
    } else if (a > 0.0f) {
      hi = minf(hi, rest / a);
    } else {
      lo = maxf(lo, rest / a);
    }
  }
  if (hi <= lo) return false;
  x0 = lo;
  x1 = hi;
  return true;
}

void tackaForm(const Form &f, int rad) {
  if ((float)(rad + 1) <= f.y0 || (float)rad > f.y1 || f.vikt == 0) return;
  for (int k = 0; k < 4; ++k) {
    float y = (float)rad + 0.125f + 0.25f * (float)k, x0, x1;
    if (!kanter(f, y, x0, x1)) continue;
    if (f.hal) {
      float d = y - f.hy, rr = f.hr * f.hr;
      if (d * d < rr) {   // urtagningen delar raden i en vänster och en höger bit
        float s = sqrtf(rr - d * d), h0 = f.hx - s, h1 = f.hx + s;
        if (h0 > x0) laggTill(x0, minf(h0, x1), f.vikt);
        if (h1 < x1) laggTill(maxf(h1, x0), x1, f.vikt);
        continue;
      }
    }
    laggTill(x0, x1, f.vikt);
  }
}

void tackaRing(int rad) {
  const float yttre2 = RING_YTTRE * RING_YTTRE, inre2 = RING_INRE * RING_INRE;
  for (int k = 0; k < 4; ++k) {
    float d = (float)rad + 0.125f + 0.25f * (float)k - MITT, d2 = d * d;
    if (d2 >= yttre2) continue;
    float ute = sqrtf(yttre2 - d2);
    if (d2 < inre2) {
      float inne = sqrtf(inre2 - d2);
      laggTill(MITT - ute, MITT - inne, ringVikt);
      laggTill(MITT + inne, MITT + ute, ringVikt);
    } else {
      laggTill(MITT - ute, MITT + ute, ringVikt);
    }
  }
}

}  // namespace

// ---------------------------------------------------------------- utåt

void start(uint32_t nyttFro) {
  fro = nyttFro != 0 ? nyttFro : 0x2F6E2B1u;
  byggUttryck();
  vald = 0;
  for (int i = 0; i < V_ANTAL; ++i) {
    v[i] = uttryck[VAKEN].v[i];
    fart[i] = 0.0f;
  }
  ring = darr = kval = mun = ljud = 0.0f;
  fasAndning = fasDarr1 = fasDarr2 = fasDarr3 = fasKval = 0.0f;
  fasPrat1 = fasPrat2 = fasPrat3 = 0.0f;
  blick.x = blick.y = blick.fx = blick.fy = blick.tx = blick.ty = 0.0f;
  blick.ts = 0.0f;
  blick.td = 0.09f;
  blink.t0 = -9.0f;
  blink.dubbel = false;
  blink.langsam = false;
  nastaHopp = 1.2f;
  nastaBlink = 2.4f;
  nastaTar = 0.8f;
  nastaSvett = 0.5f;
  nastaNick = 2.2f;
  nick0 = -99.0f;
  flackSida = tarSida = 1.0f;
  pekNere = false;
  styrkaNu = 1.0f;
  tararPa = svettPa = false;
  hopp0 = -9.0f;
  hoppLangd = 0.7f;
  kis0 = -9.0f;
  malPa = false;
  malX = malY = 0.0f;
  lutPa = false;
  lutGrader = 0.0f;
  forskX = forskY = 0.0f;
  ritadX = ritadY = 0.0f;
  vridGrader = 0.0f;
  for (int i = 0; i < MAX_DROPPAR; ++i) droppar[i].aktiv = false;
  for (int i = 0; i <= 32; ++i) ogaOverSvart[i] = blanda(BAK, OGA, (uint32_t)i);
  memset(tack, 0, sizeof(tack));
  tackMin = BREDD;
  tackMax = -1;
  memset(radNu, 0, sizeof(radNu));
  memset(radForr, 0, sizeof(radForr));
  memset(radAndrad, 0, sizeof(radAndrad));
  antalFormer = 0;
  antalAndrade = 0;
  bandLage = 0;
  ringVikt = 0;
  allt = true;
}

namespace {

// En sparad tid flyttas bakåt. Allt ansiktet jämför ligger inom några
// sekunder från nu, så en tid längre bak än LANGE_SEDAN betyder bara "länge
// sedan". Den stannar där, så att den inte växer för varje varv.
constexpr float LANGE_SEDAN = -100.0f;

void flytta(float &x, float d) {
  x -= d;
  if (x < LANGE_SEDAN) x = LANGE_SEDAN;
}

}  // namespace

float framat(float t, float dt) {
  t += dt;
  if (t >= KLOCKVARV) {   // t ligger nära KLOCKVARV, så avdraget blir exakt
    t -= KLOCKVARV;
    flyttaTiden(KLOCKVARV);
  }
  return t;
}

void flyttaTiden(float d) {
  flytta(blick.ts, d);
  flytta(blink.t0, d);
  flytta(nastaHopp, d);
  flytta(nastaBlink, d);
  flytta(nastaTar, d);
  flytta(nastaSvett, d);
  flytta(nastaNick, d);
  flytta(nick0, d);
  flytta(hopp0, d);
  flytta(kis0, d);
  for (int i = 0; i < MAX_DROPPAR; ++i) flytta(droppar[i].t0, d);
}

int antal() { return ANTAL_UTTRYCK; }

const char *namn(int i) { return (i >= 0 && i < ANTAL_UTTRYCK) ? uttryck[i].namn : ""; }

int valt() { return vald; }

void valj(int i, float t, bool blinka) {
  if (i < 0 || i >= ANTAL_UTTRYCK) return;
  vald = i;
  nastaHopp = t + 0.4f;
  nastaBlink = t + 1.2f;
  if (blinka && t - blink.t0 > 0.6f && !hopparNu(t)) {   // uttrycket byts under en blinkning
    blink.t0 = t;
    blink.dubbel = false;
    blink.langsam = false;
  }
  nick0 = -99.0f;
  nastaNick = t + 2.2f;
  nastaTar = t + 0.3f;
  nastaSvett = t + 0.3f;
}

void sattStyrka(float s) { styrkaNu = maxf(0.0f, minf(1.0f, s)); }

float styrka() { return styrkaNu; }

void tarar(bool pa) { tararPa = pa; }

void svett(bool pa) { svettPa = pa; }

void hoppaTill(float t, float langd) {
  hopp0 = t;
  hoppLangd = langd;
  blink.t0 = -9.0f;   // en pågående blinkning avbryts
  nastaHopp = t + 0.9f;
}

bool hoppar(float t) { return hopparNu(t); }

void kisaNojt(float t) { kis0 = t; }

void tittaDit(float t, float x, float y, float tid, float vila) {
  titta(t, x, y, tid);
  nastaHopp = t + vila;
}

void lugna() {
  hopp0 = -9.0f;
  kis0 = -9.0f;
  for (int i = 0; i < MAX_DROPPAR; ++i) droppar[i].aktiv = false;
}

void blickMal(bool pa, float x, float y) {
  malPa = pa;
  malX = maxf(-24.0f, minf(24.0f, x));
  malY = maxf(-15.0f, minf(15.0f, y));
}

void blickNu(float *x, float *y) {
  *x = blick.x;
  *y = blick.y;
}

void blickensMal(float *x, float *y) {
  *x = blick.tx;
  *y = blick.ty;
}

void lutning(bool pa, float grader) {
  lutPa = pa;
  if (!(grader == grader)) grader = 0.0f;   // inte ett tal
  lutGrader = maxf(-LUTNING_MAX, minf(LUTNING_MAX, grader));
}

float lutningNu() { return vridGrader; }

void blickForskjutning(float x, float y) {
  if (!(x == x)) x = 0.0f;   // inte ett tal
  if (!(y == y)) y = 0.0f;
  // Mer än hela blickens bredd behövs aldrig. Gränsen håller också orimliga tal borta.
  forskX = maxf(-48.0f, minf(48.0f, x));
  forskY = maxf(-30.0f, minf(30.0f, y));
}

void blickPaSkarmen(float *x, float *y) {
  *x = ritadX;
  *y = ritadY;
}

void pek(bool nere, float x, float y, float t) {
  if (nere) {
    float dx = x - MITT, dy = y - MITT;
    pekX = maxf(-22.0f, minf(22.0f, dx / MITT * 26.0f));
    pekY = maxf(-14.0f, minf(14.0f, (dy + 18.0f) / MITT * 18.0f));
    pekNere = true;
  } else if (pekNere) {
    pekNere = false;
    titta(t, 0.0f, 0.0f, 0.12f);
  }
}

void steg(float t, float dt) {
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.2f) dt = 0.2f;
  rorPaSig(t, dt);
  byggFormer(t);

  memset(radNu, 0, sizeof(radNu));
  for (int i = 0; i < antalFormer; ++i) {
    int r0 = (int)floorf(former[i].y0), r1 = (int)floorf(former[i].y1);
    if (r0 < 0) r0 = 0;
    if (r1 > HOJD - 1) r1 = HOJD - 1;
    for (int r = r0; r <= r1; ++r) radNu[r] = 1;
  }

  // När ringen tonar ändras nästan alla rader. Då ritas hela bilden om.
  int nyVikt = (int)(ring * 64.0f + 0.5f);
  bool hela = allt || nyVikt != ringVikt;
  ringVikt = nyVikt;
  allt = false;

  antalAndrade = 0;
  for (int r = 0; r < HOJD; ++r) {
    radAndrad[r] = (hela || radNu[r] || radForr[r]) ? 1 : 0;
    antalAndrade += radAndrad[r];
    radForr[r] = radNu[r];
  }
  bandLage = 0;
}

void allaRader() { allt = true; }

int andradeRader() { return antalAndrade; }

bool nastaBand(int maxRader, int *y0, int *rader) {
  while (bandLage < HOJD && !radAndrad[bandLage]) ++bandLage;
  if (bandLage >= HOJD || maxRader < 1) return false;
  int borjan = bandLage, n = 0;
  while (bandLage < HOJD && radAndrad[bandLage] && n < maxRader) {
    ++bandLage;
    ++n;
  }
  *y0 = borjan;
  *rader = n;
  return true;
}

void ritaRader(int y0, int rader, uint16_t *buf) {
  for (int j = 0; j < rader; ++j) {
    int y = y0 + j;
    uint16_t *rad = buf + j * BREDD;
    memset(rad, 0, BREDD * sizeof(uint16_t));   // BAK är svart
    if (y < 0 || y >= HOJD) continue;
    if (ringVikt > 0) {
      tackaRing(y);
      if (tackMax >= tackMin) blandaRad(rad, GRON, nullptr);
    }
    for (int i = 0; i < antalFormer; ++i) tackaForm(former[i], y);
    if (tackMax >= tackMin) blandaRad(rad, OGA, ogaOverSvart);
  }
}

}  // namespace ansikte
