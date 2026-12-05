// sinnen: pekytan och rörelsesensorn blir händelser. Se sinnen.h.

#include "sinnen.h"

#include <math.h>

namespace sinnen {

namespace {

constexpr float GRADER = 57.29578f;
constexpr float BIAS_MAX_AVVIKELSE = 10.0f;  // grader/s. Snabbare vridning lärs aldrig in som nollpunkt
constexpr float BIAS_STILLA_FORE = 0.3f;     // s med lugn acceleration innan nollpunkten lärs
constexpr float BIAS_REDO = 1.0f;            // s inlärning innan rörelsesensorn ger händelser
constexpr float BIAS_SNABB_TID = 3.0f;       // s med snabb inlärning efter start
constexpr float BIAS_SNABB_TAU = 0.5f;
constexpr float LUCKA = 0.2f;                // s. Längre glapp mellan proven: börja om filtren
constexpr float VANDNING_COS = -0.3f;        // riktningen har bytt håll om cos(vinkel) är under det
constexpr float GLOM = 60.0f;                // s. Äldre märken av finger och servo glöms, se sensor()

// Sekunder från a till b. Tål att millisekunderna slår runt.
inline float sek(uint32_t fran, uint32_t till) {
  return static_cast<float>(static_cast<int32_t>(till - fran)) * 0.001f;
}

inline float langd3(const float v[3]) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

inline float avst(float x0, float y0, float x1, float y1) {
  float dx = x1 - x0, dy = y1 - y0;
  return sqrtf(dx * dx + dy * dy);
}

// Hur mycket ett lågpassfilter med tidskonstanten tau ska flytta sig under dt.
inline float andel(float dt, float tau) {
  if (tau <= 0.0f) return 1.0f;
  return dt / (tau + dt);
}

}  // namespace

const char *namn(Handelse h) {
  switch (h) {
    case Handelse::peta: return "peta";
    case Handelse::klapp: return "klapp";
    case Handelse::knuff: return "knuff";
    case Handelse::lyft: return "lyft";
    case Handelse::ner: return "ner";
    case Handelse::skaka: return "skaka";
    case Handelse::valt: return "valt";
    case Handelse::upp: return "upp";
    default: return "ingen";
  }
}

Sinnen::Sinnen(const Installningar &s) : s_(s) { nollstall(); }

void Sinnen::nollstall() {
  t_ = Tillstand();
  float u[3] = {s_.uppX, s_.uppY, s_.uppZ};
  float l = langd3(u);
  if (l > 0.1f) {
    for (int i = 0; i < 3; ++i) t_.upp[i] = u[i] / l;
    t_.harUpp = true;
  }
}

void Sinnen::lagg(Handelse h, uint32_t t) {
  if (t_.koAntal == KO) {   // full kö: den äldsta händelsen får ge plats
    t_.koForst = (t_.koForst + 1) % KO;
    --t_.koAntal;
  }
  int i = (t_.koForst + t_.koAntal) % KO;
  t_.ko[i] = h;
  t_.koTid[i] = t;
  ++t_.koAntal;
}

bool Sinnen::nasta(Handelse *h, uint32_t *tidMs) {
  if (t_.koAntal == 0) return false;
  if (h) *h = t_.ko[t_.koForst];
  if (tidMs) *tidMs = t_.koTid[t_.koForst];
  t_.koForst = (t_.koForst + 1) % KO;
  --t_.koAntal;
  return true;
}

Finger Sinnen::finger() const {
  Finger f;
  f.nere = t_.nere;
  f.x = t_.fx;
  f.y = t_.fy;
  f.landadeMs = t_.landMs;
  return f;
}

Lage Sinnen::lage() const {
  Lage l;
  l.redo = t_.harUpp && t_.biasLart >= BIAS_REDO;
  l.lyft = t_.lyft;
  l.valt = t_.valt;
  l.skakar = t_.skakar;
  l.stot = t_.stot;
  l.vrid = t_.vrid;
  l.vinkel = t_.vinkel;
  l.stillaS = t_.stilla;
  l.biasX = t_.bias[0];
  l.biasY = t_.bias[1];
  l.biasZ = t_.bias[2];
  l.skurTid = t_.iSkur ? sek(t_.skurStart, t_.senast) : 0.0f;
  l.skurTopp = t_.iSkur ? t_.skurTopp : 0.0f;
  l.skurVrid = t_.iSkur ? t_.skurVrid : 0.0f;
  int a = vandningarI(t_.vAcc, t_.senast), g = vandningarI(t_.vGyro, t_.senast);
  l.vandningar = a > g ? a : g;
  return l;
}

bool Sinnen::senasteSkur(Skur *s) {
  if (!t_.nySkur) return false;
  t_.nySkur = false;
  if (s) *s = t_.skur;
  return true;
}

bool Sinnen::senasteBeroring(Beroring *b) {
  if (!t_.nyBeroring) return false;
  t_.nyBeroring = false;
  if (b) *b = t_.beroring;
  return true;
}

void Sinnen::sattUpprattNu() {
  float l = langd3(t_.gLangsam);
  if (l < 0.3f) return;
  for (int i = 0; i < 3; ++i) t_.upp[i] = t_.gLangsam[i] / l;
  t_.harUpp = true;
}

float Sinnen::vinkelTill(const float g[3]) const {
  if (!t_.harUpp) return 0.0f;
  float l = langd3(g);
  if (l < 0.05f) return 90.0f;   // fritt fall: ingen riktning
  float c = (g[0] * t_.upp[0] + g[1] * t_.upp[1] + g[2] * t_.upp[2]) / l;
  if (c > 1.0f) c = 1.0f;
  if (c < -1.0f) c = -1.0f;
  return acosf(c) * GRADER;
}

// ---------------------------------------------------------------- Pekytan

void Sinnen::pek(const Pekprov &p) {
  Tillstand &t = t_;
  if (p.nere) {
    t.fingerNagonGang = true;
    if (!t.nere) {   // fingret landar
      t.nere = true;
      t.jx = t.landX = t.ankX = p.x;
      t.jy = t.landY = t.ankY = p.y;
      t.drag = 0.0f;
      t.nastaKlapp = s_.klappForst;
      t.maxAvst = 0.0f;
      t.klappad = false;
      t.landMs = p.tidMs;
    } else {
      // Läget jämnas ut, så att ett darrigt finger inte blir ett drag.
      float k = andel(sek(t.fingerSenast, p.tidMs), s_.pekTau);
      t.jx += k * (p.x - t.jx);
      t.jy += k * (p.y - t.jy);
      float franLand = avst(t.landX, t.landY, t.jx, t.jy);
      if (franLand > t.maxAvst) t.maxAvst = franLand;
      // Drag räknas först när fingret lämnat darrcirkeln runt landningen,
      // och sedan i steg om minst dragSteg.
      float steg = avst(t.ankX, t.ankY, t.jx, t.jy);
      if (t.maxAvst >= s_.darrRadie && steg >= s_.dragSteg) {
        t.drag += steg;
        t.ankX = t.jx;
        t.ankY = t.jy;
      }
      while (t.drag >= t.nastaKlapp) {
        lagg(Handelse::klapp, p.tidMs);
        t.nastaKlapp += s_.klappSteg;
        t.klappad = true;
      }
    }
    t.fingerSenast = p.tidMs;
    t.fx = p.x;
    t.fy = p.y;
    t.sedd = p.tidMs;
  } else if (t.nere && sek(t.sedd, p.tidMs) >= s_.slappTid) {   // fingret har lyft
    t.nere = false;
    const float langd = sek(t.landMs, t.sedd);
    Beroringsdom dom = Beroringsdom::peta;
    if (t.klappad) dom = Beroringsdom::klapp;
    else if (t.maxAvst > s_.petaMaxAvstand) dom = Beroringsdom::forLangt;
    else if (langd > s_.petaMaxTid) dom = Beroringsdom::forLang;
    if (dom == Beroringsdom::peta) lagg(Handelse::peta, p.tidMs);
    t.beroring = {p.tidMs, langd, t.maxAvst, t.drag, dom};
    t.nyBeroring = true;
  }
}

// ---------------------------------------------------------------- Skakning

void Sinnen::vandning(Vandningar &v, const float vek[3], float storlek, float troskel, uint32_t nu) {
  if (v.harRikt && sek(v.senastStark, nu) > s_.skakaFonster) {
    // Inget starkt på ett helt fönster: alla sparade vändningar är för gamla.
    // De tas bort här, så att deras tider aldrig hinner slå runt.
    v.harRikt = false;
    v.antal = 0;
  }
  if (storlek < troskel || storlek <= 0.0f) return;
  float n[3] = {vek[0] / storlek, vek[1] / storlek, vek[2] / storlek};
  if (v.harRikt) {
    float c = n[0] * v.rikt[0] + n[1] * v.rikt[1] + n[2] * v.rikt[2];
    if (c < VANDNING_COS) {
      constexpr int N = sizeof(v.tider) / sizeof(v.tider[0]);
      if (v.antal == N) {   // flytta fram, den äldsta försvinner
        for (int i = 1; i < N; ++i) v.tider[i - 1] = v.tider[i];
        --v.antal;
      }
      v.tider[v.antal++] = nu;
      t_.skakaSenast = nu;
    }
  }
  for (int i = 0; i < 3; ++i) v.rikt[i] = n[i];
  v.harRikt = true;
  v.senastStark = nu;
}

bool Sinnen::skakningI(const Vandningar &v, uint32_t nu) const {
  int antal = 0;
  uint32_t forsta = 0, sista = 0;
  for (int i = 0; i < v.antal; ++i) {
    if (sek(v.tider[i], nu) > s_.skakaFonster) continue;
    if (antal == 0) forsta = v.tider[i];
    sista = v.tider[i];
    ++antal;
  }
  return antal >= s_.skakaVandningar && sek(forsta, sista) >= s_.skakaMinSpann;
}

// Hur många vändningar som ligger inom fönstret. För loggen.
int Sinnen::vandningarI(const Vandningar &v, uint32_t nu) const {
  int antal = 0;
  for (int i = 0; i < v.antal; ++i)
    if (sek(v.tider[i], nu) <= s_.skakaFonster) ++antal;
  return antal;
}

// ---------------------------------------------------------------- Rörelsesensorn

void Sinnen::sensor(const Sensorprov &p, bool servonRor) {
  Tillstand &t = t_;
  const float a[3] = {p.ax, p.ay, p.az};
  const float wRa[3] = {p.gx, p.gy, p.gz};

  if (t.forsta) {
    for (int i = 0; i < 3; ++i) t.gSnabb[i] = t.gLangsam[i] = a[i];
    t.senast = p.tidMs;
    t.forsta = false;
    return;
  }
  float dt = sek(t.senast, p.tidMs);
  t.senast = p.tidMs;
  if (dt <= 0.0f) return;
  if (dt > LUCKA) {   // glapp i proven: börja om filtren, men behåll det inlärda
    for (int i = 0; i < 3; ++i) t.gSnabb[i] = t.gLangsam[i] = a[i];
    t.iSkur = false;
    t.stilla = 0.0f;
    t.accStilla = 0.0f;
    return;
  }

  // Stöten mäts mot det snabba filtret innan det flyttas.
  float h[3], w[3];
  for (int i = 0; i < 3; ++i) {
    h[i] = a[i] - t.gSnabb[i];
    w[i] = wRa[i] - t.bias[i];
  }
  t.stot = langd3(h);
  t.vrid = langd3(w);
  const float kS = andel(dt, s_.tauSnabb), kL = andel(dt, s_.tauLangsam);
  for (int i = 0; i < 3; ++i) {
    t.gSnabb[i] += kS * (a[i] - t.gSnabb[i]);
    t.gLangsam[i] += kL * (a[i] - t.gLangsam[i]);
  }

  // Gyrots nollpunkt lärs när accelerationen är lugn och vridningen liten.
  t.accStilla = t.stot < s_.stillaAcc ? t.accStilla + dt : 0.0f;
  if (t.accStilla >= BIAS_STILLA_FORE && t.vrid < BIAS_MAX_AVVIKELSE && !servonRor) {
    float k = andel(dt, t.biasLart < BIAS_SNABB_TID ? BIAS_SNABB_TAU : s_.tauBias);
    for (int i = 0; i < 3; ++i) t.bias[i] += k * (wRa[i] - t.bias[i]);
    t.biasLart += dt;
  }

  float stillaFore = t.stilla;
  const bool stillaNu = t.stot < s_.stillaAcc && t.vrid < s_.stillaGyro;
  if (!stillaNu && t.stilla > 0.0f) {
    t.stillaBrot = t.stilla;
    t.stillaBrotMs = p.tidMs;
  }
  t.stilla = stillaNu ? t.stilla + dt : 0.0f;
  // Sensorns lågpassfilter gör en stöt mjuk i början. Ett prov kan hamna
  // mellan stilla och aktiv och bryta stillheten strax innan skuren börjar.
  // Då räknas stillheten som var före det provet.
  if (stillaFore == 0.0f && t.stillaBrot > 0.0f && sek(t.stillaBrotMs, p.tidMs) <= s_.knuffUppgang)
    stillaFore = t.stillaBrot;

  if (servonRor) {
    t.servoNagonGang = true;
    t.servoSlut = p.tidMs;
  }
  // Tiderna är millisekunder i 32 bitar och jämförs som int32. Ett märke som
  // är äldre än 24 dygn skulle se nytt ut igen, och då spärras knuff och lyft.
  // Därför glöms märkena av finger och servo när de är gamla.
  if (t.fingerNagonGang && !t.nere && sek(t.fingerSenast, p.tidMs) > GLOM) t.fingerNagonGang = false;
  if (t.servoNagonGang && sek(t.servoSlut, p.tidMs) > GLOM) t.servoNagonGang = false;
  if (t.stillaBrot > 0.0f && sek(t.stillaBrotMs, p.tidMs) > GLOM) t.stillaBrot = 0.0f;
  const bool servoSparr = servonRor || (t.servoNagonGang && sek(t.servoSlut, p.tidMs) < s_.servoEfter);

  // Upprätt läge lärs in första gången Lo står still efter start.
  if (!t.harUpp && t.biasLart >= BIAS_REDO && t.stilla >= s_.uppLarTid && !servoSparr) sattUpprattNu();

  t.vinkel = vinkelTill(t.gLangsam);
  t.vinkelSnabb = vinkelTill(t.gSnabb);
  if (!t.harUpp || t.biasLart < BIAS_REDO) return;   // inte redo än

  rorelse(p.tidMs, dt, h, w, stillaFore, servoSparr);
}

// Vält, skakning, knuff, lyft och ner. Körs när nollpunkt och upprätt läge är kända.
void Sinnen::rorelse(uint32_t nu, float dt, const float h[3], const float w[3], float stillaFore,
                     bool servoSparr) {
  Tillstand &t = t_;

  // Vält märks alltid, också när servona rör sig.
  if (!t.valt) {
    if (t.vinkel > s_.valtVinkel) {
      if (!t.valtKandidat) {
        t.valtKandidat = true;
        t.valtSedan = nu;
      } else if (sek(t.valtSedan, nu) >= s_.valtTid) {
        lagg(Handelse::valt, nu);
        t.valt = true;
        t.valtKandidat = false;
        t.lyft = false;
        t.iSkur = false;
        t.skakar = false;
        t.vAcc = Vandningar();
        t.vGyro = Vandningar();
        return;
      }
    } else {
      t.valtKandidat = false;
    }
  } else {
    // Medan Lo ligger händer inget annat. Upp kommer när Lo står still och upprätt.
    if (t.vinkel < s_.uppVinkel && t.stilla >= s_.uppTid) {
      lagg(Handelse::upp, nu);
      t.valt = false;
    }
    return;
  }

  // Skakning: starka stötar eller vridningar som byter riktning flera gånger.
  // Läses också när servona rör sig. Trösklarna ligger långt över servonas fart.
  vandning(t.vAcc, h, t.stot, s_.skakaAcc, nu);
  vandning(t.vGyro, w, t.vrid, s_.skakaGyro, nu);
  if (t.skakar) {
    if (sek(t.skakaSenast, nu) >= s_.skakaPaus) {
      t.skakar = false;
      t.vAcc = Vandningar();
      t.vGyro = Vandningar();
    }
  } else if (skakningI(t.vAcc, nu) || skakningI(t.vGyro, nu)) {
    t.skakar = true;
    if (!t.lyft && !servoSparr) {   // den som skakar Lo har lyft den
      lagg(Handelse::lyft, nu);
      t.lyft = true;
    }
    lagg(Handelse::skaka, nu);
  }

  // Ner: still och upprätt en stund efter ett lyft.
  if (t.lyft && t.stilla >= s_.nerTid && t.vinkel < s_.uppVinkel) {
    lagg(Handelse::ner, nu);
    t.lyft = false;
  }

  // B15: knuff och lyft läses bara när servona står still.
  if (servoSparr) {
    t.iSkur = false;
    return;
  }

  const bool aktiv = t.stot > s_.aktivAcc || t.vrid > s_.aktivGyro;
  if (aktiv) {
    if (!t.iSkur) {   // en skur av rörelse börjar
      t.iSkur = true;
      t.skurStart = nu;
      t.skurStillaFore = stillaFore >= s_.knuffStillaFore;
      t.skurFinger = false;
      t.skurTopp = 0.0f;
      t.skurVrid = 0.0f;
    }
    t.skurSenast = nu;
  }
  if (!t.iSkur) return;

  if (t.stot > t.skurTopp) t.skurTopp = t.stot;
  t.skurVrid += t.vrid * dt;
  if (t.nere) t.skurFinger = true;

  // Lyft: rörelsen håller på, och Lo har vridits eller fått en stark stöt.
  if (!t.lyft && sek(t.skurStart, nu) >= s_.lyftTid && t.vinkelSnabb < s_.lyftMaxVinkel &&
      (t.skurVrid >= s_.lyftVrid || t.skurTopp >= s_.lyftAcc)) {
    lagg(Handelse::lyft, nu);
    t.lyft = true;
  }

  // Skuren är slut. Var den kort och kom efter stillhet är den en knuff.
  if (!aktiv && sek(t.skurSenast, nu) >= s_.skurTyst) {
    t.iSkur = false;
    // Ett finger nära skuren gör stöten till en beröring.
    if (t.fingerNagonGang && sek(t.fingerSenast, t.skurStart) <= s_.pekSparr) t.skurFinger = true;
    // Knuff bara om inget av det här hindrar. Skälet sparas för loggen.
    const float langd = sek(t.skurStart, t.skurSenast);
    Skurdom dom = Skurdom::knuff;
    if (t.lyft) dom = Skurdom::lyft;
    else if (t.skurFinger) dom = Skurdom::finger;
    else if (!t.skurStillaFore) dom = Skurdom::inteStilla;
    else if (langd > s_.knuffMaxTid) dom = Skurdom::forLang;
    else if (t.skurTopp < s_.knuffAcc) dom = Skurdom::forSvag;
    else if (t.vinkelSnabb >= s_.valtVinkel) dom = Skurdom::lutar;
    if (dom == Skurdom::knuff) lagg(Handelse::knuff, nu);
    t.skur = {nu, langd, t.skurTopp, t.skurVrid, dom};
    t.nySkur = true;
  }
}

}  // namespace sinnen
