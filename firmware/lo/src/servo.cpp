// servo: puls till två servon. Se servo.h.
//
// Raderna följer skissens kod i samma ordning, så att översättningen går att
// läsa bredvid blocket RORELSE i docs/beteende-skiss.html, där servo-delen
// har samma namn som här.

#include "servo.h"

#include <cmath>

namespace servo {

const Konstanter K = Konstanter();

namespace {

struct Axeltillstand {
  Tal vinkel, fart, mal;   // läge, fart och mål (grader, grader per sekund)
  bool puls;               // servot får puls
  bool ror;                // en rörelse pågår
  bool forsta;             // nästa puls är den första efter återtag
  bool hall;               // håll emot: släpp inte
  bool slapp;              // släpp när servot står still, också om slappIVila är av
  Tal stilla;              // sekunder stilla med puls
  Tal us;                  // pulsen som skickas, mikrosekunder
  int steg;                // och i steg av 16384. Noll är ingen puls
  Tal mittUs, usPerGrad;
  int riktning;
  Tal p0, s, u0, a1, vp, t1, t2, t3, d1, d2, tid;   // rörelsens plan
};

struct Gemensamt {
  bool stoppad;
  Tal minFart;
  bool slappIVila;
};

Axeltillstand axlar[ANTAL_AXLAR];
Gemensamt gemensamt;

inline Tal minst(Tal a, Tal b) { return a < b ? a : b; }
inline Tal storst(Tal a, Tal b) { return a > b ? a : b; }
inline Tal klamp(Tal v, Tal a, Tal b) { return v < a ? a : v > b ? b : v; }
inline Tal belopp(Tal v) { return v < 0 ? -v : v; }
// Falskt för oändligt och för det som inte är ett tal. Skissen skriver v - v === 0.
inline bool andligt(Tal v) { return std::isfinite(v); }

void nyAxel(int i) {
  Axeltillstand &x = axlar[i];
  x.vinkel = K.vila[i];
  x.fart = 0;
  x.mal = K.vila[i];
  x.puls = false;
  x.ror = false;
  x.forsta = false;
  x.hall = false;
  x.slapp = false;
  x.stilla = 0;
  x.us = 0;
  x.steg = 0;
  x.mittUs = K.mittUs[i];
  x.usPerGrad = K.usPerGrad[i];
  x.riktning = 1;
  x.p0 = 0; x.s = 1; x.u0 = 0; x.a1 = 0; x.vp = 0;
  x.t1 = 0; x.t2 = 0; x.t3 = 0; x.d1 = 0; x.d2 = 0; x.tid = 0;
}

inline bool axelFinns(int i) { return i == VRID || i == LUT; }

// Pulsen för en vinkel, i steg av stegPerPeriod. Den hålls inom
// mjukvarugränsen och inom det servot tål, också efter avrundningen till hela
// steg.
int stegForAxel(int i, Tal grader) {
  const Axeltillstand &x = axlar[i];
  Tal k = K.stegPerPeriod / K.periodUs, lutning = x.riktning * x.usPerGrad;
  Tal a = x.mittUs + lutning * K.mjukMin[i], b = x.mittUs + lutning * K.mjukMax[i];
  Tal lag = storst(K.pulsMin, minst(a, b)), hog = minst(K.pulsMax, storst(a, b));
  Tal us = x.mittUs + lutning * klamp(grader, K.mjukMin[i], K.mjukMax[i]);
  if (!andligt(us)) return 0;   // ska inte kunna hända: ingen puls
  int steg = (int)std::floor(us * k + (Tal)0.5);
  int stegMin = (int)std::ceil(lag * k), stegMax = (int)std::floor(hog * k);
  return steg < stegMin ? stegMin : steg > stegMax ? stegMax : steg;
}

void puls(int i) {
  Axeltillstand &x = axlar[i];
  int steg = x.puls ? stegForAxel(i, x.vinkel) : 0;
  if (x.puls && steg == 0) {   // ingen giltig puls: släpp
    x.puls = false;
    x.ror = false;
    x.fart = 0;
  }
  x.steg = steg;
  x.us = steg * K.periodUs / K.stegPerPeriod;
}

// Läget och farten när planens tid är x.tid.
void folj(int i) {
  Axeltillstand &x = axlar[i];
  Tal acc = K.acc[i], t = x.tid, u, d;
  if (t < x.t1) {
    u = x.u0 + x.a1 * t;
    d = x.u0 * t + x.a1 * t * t / 2;
  } else if (t < x.t1 + x.t2) {
    u = x.vp;
    d = x.d1 + x.vp * (t - x.t1);
  } else if (t < x.t1 + x.t2 + x.t3) {
    t = t - x.t1 - x.t2;
    u = x.vp - acc * t;
    d = x.d1 + x.d2 + x.vp * t - acc * t * t / 2;
  } else {   // framme: stilla på målet
    x.vinkel = x.mal;
    x.fart = 0;
    x.ror = false;
    x.stilla = 0;
    return;
  }
  // Planen slutar inom mjukvarugränsen, men avrundningen kan lägga läget en
  // hårsmån utanför på vägen. Det hålls innanför.
  x.vinkel = klamp(x.p0 + x.s * d, K.mjukMin[i], K.mjukMax[i]);
  x.fart = x.s * u;
}

}  // namespace

void nollstall() {
  gemensamt.stoppad = false;
  gemensamt.minFart = K.minFart;
  gemensamt.slappIVila = K.slappIVila;
  nyAxel(VRID);
  nyAxel(LUT);
}

bool kalibrera(int i, Tal mittUs, Tal usPerGrad, int riktning) {
  if (!axelFinns(i)) return false;
  if (!andligt(mittUs) || !andligt(usPerGrad)) return false;
  if (riktning != 1 && riktning != -1) return false;
  if (usPerGrad < K.usPerGradMin || usPerGrad > K.usPerGradMax) return false;
  Tal a = mittUs + riktning * usPerGrad * K.mjukMin[i], b = mittUs + riktning * usPerGrad * K.mjukMax[i];
  if (minst(a, b) < K.pulsMin || storst(a, b) > K.pulsMax) return false;
  Axeltillstand &x = axlar[i];
  if (x.ror) return false;   // inte mitt i en rörelse
  x.mittUs = mittUs;
  x.usPerGrad = usPerGrad;
  x.riktning = riktning;
  return true;
}

void kalibrering(int i, Tal *mittUs, Tal *usPerGrad, int *riktning) {
  if (!axelFinns(i)) i = VRID;
  if (mittUs != nullptr) *mittUs = axlar[i].mittUs;
  if (usPerGrad != nullptr) *usPerGrad = axlar[i].usPerGrad;
  if (riktning != nullptr) *riktning = axlar[i].riktning;
}

void sattMinFart(Tal fart) {
  if (!andligt(fart)) return;
  gemensamt.minFart = klamp(fart, K.minFartLagst, minst(K.maxFart[VRID], K.maxFart[LUT]));
}

Tal minFart() { return gemensamt.minFart; }

void sattSlappIVila(bool pa) { gemensamt.slappIVila = pa; }

bool slappIVila() { return gemensamt.slappIVila; }

int stegFor(int i, Tal grader) {
  if (!axelFinns(i)) return 0;
  return stegForAxel(i, grader);
}

// Rörelsen har tre faser: fart upp eller ner till toppfarten, jämn fart, och
// broms till stillastående. Ett nytt mål mitt i en rörelse planeras från läget
// och farten just nu, så att kurvan böjer av utan hack.
Svar gaTill(int i, Tal grader, Tal fart) {
  if (!axelFinns(i)) return OGILTIGT;
  if (gemensamt.stoppad) return STOPPAT;
  if (grader != grader || !(fart > 0)) return OGILTIGT;   // inte ett tal, eller ingen fart
  Axeltillstand &x = axlar[i];
  Tal acc = K.acc[i], mal = grader;
  Svar svar = OK;
  if (mal > K.mjukMax[i]) {
    mal = K.mjukMax[i];
    svar = BEGRANSAT;
  }
  if (mal < K.mjukMin[i]) {
    mal = K.mjukMin[i];
    svar = BEGRANSAT;
  }
  if (fart > K.maxFart[i]) fart = K.maxFart[i];
  if (fart < gemensamt.minFart) return FOR_LANGSAM;
  Tal stopp = x.vinkel + x.fart * belopp(x.fart) / (2 * acc);   // där huvudet stannar om det bromsar nu
  Tal s = mal > stopp ? 1 : mal < stopp ? -1 : x.fart > 0 ? 1 : x.fart < 0 ? -1 : 0;
  if (s == 0) return svar;                                      // redan framme och stilla
  Tal u0 = s * x.fart, lang = s * (mal - x.vinkel);             // farten och sträckan i rörelsens riktning
  Tal vp = std::sqrt(storst(0, acc * lang + u0 * u0 / 2));      // toppfarten om ingen fartgräns fanns
  if (vp > fart) vp = fart;
  if (storst(belopp(u0), vp) < gemensamt.minFart) return FOR_LITEN;   // för liten rörelse för servot: görs på skärmen (B10)
  Tal a1 = vp >= u0 ? acc : -acc, t1 = (vp - u0) / a1;
  Tal d1 = u0 * t1 + a1 * t1 * t1 / 2, d3 = vp * vp / (2 * acc), d2 = storst(0, lang - d1 - d3);
  x.p0 = x.vinkel; x.s = s; x.u0 = u0; x.a1 = a1; x.vp = vp;
  x.t1 = t1; x.t2 = vp > 0 ? d2 / vp : 0; x.t3 = vp / acc; x.d1 = d1; x.d2 = d2; x.tid = 0;
  x.mal = mal;
  x.ror = true;
  x.slapp = false;
  x.stilla = 0;
  if (!x.puls) {   // ta tillbaka: första pulsen där huvudet står
    x.puls = true;
    x.forsta = true;
  }
  return svar;
}

void hall(int i, bool pa) {
  if (!axelFinns(i) || gemensamt.stoppad) return;
  Axeltillstand &x = axlar[i];
  x.hall = pa;
  if (!pa) return;
  x.slapp = false;
  if (!x.puls) {
    x.puls = true;
    x.forsta = true;
    x.stilla = 0;
  }
}

void slapp(int i) {
  if (!axelFinns(i)) return;
  axlar[i].hall = false;
  axlar[i].slapp = true;
}

void matt(int i, Tal grader) {
  if (!axelFinns(i) || !andligt(grader)) return;
  Axeltillstand &x = axlar[i];
  if (x.puls) return;
  x.vinkel = klamp(grader, K.mjukMin[i], K.mjukMax[i]);
  x.mal = x.vinkel;
}

void nodstopp() {
  gemensamt.stoppad = true;
  for (int i = 0; i < 2; i++) {
    Axeltillstand &x = axlar[i];
    x.puls = false;
    x.ror = false;
    x.forsta = false;
    x.hall = false;
    x.slapp = false;
    x.fart = 0;
    x.mal = x.vinkel;
  }
}

void aterstall() { gemensamt.stoppad = false; }

bool stoppad() { return gemensamt.stoppad; }

void steg(Tal dt) {
  if (!(dt > 0)) dt = 0;
  if (dt > K.maxDt) dt = K.maxDt;
  for (int i = 0; i < 2; i++) {
    Axeltillstand &x = axlar[i];
    if (x.puls) {
      if (x.forsta) {   // första pulsen efter återtag ligger där huvudet står
        x.forsta = false;
      } else if (x.ror) {
        x.tid += dt;
        folj(i);
      } else {
        x.stilla += dt;
        if (!x.hall && (gemensamt.slappIVila || x.slapp) && x.stilla >= K.slappVanta) {
          x.puls = false;
          x.slapp = false;
        }
      }
    }
    puls(i);
  }
}

Lage lage(int i) {
  if (!axelFinns(i)) i = VRID;
  const Axeltillstand &x = axlar[i];
  Lage l;
  l.vinkel = x.vinkel;
  l.fart = x.fart;
  l.mal = x.mal;
  l.puls = x.puls;
  l.ror = x.ror;
  l.hall = x.hall;
  l.steg = x.steg;
  l.us = x.us;
  return l;
}

bool ror() { return axlar[VRID].ror || axlar[LUT].ror; }

bool harPuls() { return axlar[VRID].puls || axlar[LUT].puls; }

const char *namn(Svar s) {
  switch (s) {
    case OK: return "ok";
    case BEGRANSAT: return "begränsat till mjukvarugränsen";
    case FOR_LITEN: return "för liten rörelse för servot";
    case FOR_LANGSAM: return "för långsamt för servot";
    case STOPPAT: return "stoppat";
    case OGILTIGT: return "ogiltigt";
  }
  return "";
}

const char *axelnamn(int i) { return i == LUT ? "lut" : "vrid"; }

}  // namespace servo
