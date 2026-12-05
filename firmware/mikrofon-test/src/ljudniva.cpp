// Ljudnivå ur block av ljudprov. Se ljudniva.h.

#include "ljudniva.h"

#include <math.h>

namespace ljudniva {

namespace {

constexpr float SKALA = 1.0f / static_cast<float>(FULL_NIVA);
constexpr float FONSTER_S = 1.0f / FONSTER_PER_SEKUND;
// Under det här räknas ett tal som noll, så att filtret och utjämningen inte
// hamnar i mycket små tal som processorn räknar långsamt med.
constexpr float NASTAN_NOLL = 1.0e-20f;

void nollaSekund(Matare &m) {
  m.iSekund = 0;
  m.summaSekund = 0.0;
  m.klipptaNu = 0;
  m.minProv = INT32_MAX;
  m.maxProv = INT32_MIN;
}

void fonsterKlart(Matare &m) {
  float effekt = m.summaFonster / static_cast<float>(m.fonster);
  m.summaSekund += static_cast<double>(m.summaFonster);
  m.summaFonster = 0.0f;
  m.iFonster = 0;

  // Utjämning i effekt: snabbt upp, långsamt ner. Det första fönstret sätter
  // värdet direkt.
  if (m.ut.fonster == 0) {
    m.jamnEffekt = effekt;
  } else {
    float k = effekt > m.jamnEffekt ? m.kUpp : m.kNer;
    m.jamnEffekt += (effekt - m.jamnEffekt) * k;
  }
  if (m.jamnEffekt < NASTAN_NOLL) m.jamnEffekt = 0.0f;

  m.ut.nu = effektTillDb(effekt);
  m.ut.jamn = effektTillDb(m.jamnEffekt);

  // Toppvärdet hålls en stund och faller sedan, men aldrig under nivån.
  if (m.ut.fonster == 0 || m.ut.nu >= m.ut.topp) {
    m.ut.topp = m.ut.nu;
    m.toppAlder = 0.0f;
  } else {
    m.toppAlder += FONSTER_S;
    if (m.toppAlder > TOPP_HALL_S) m.ut.topp -= TOPP_FALL_DB_S * FONSTER_S;
  }
  if (m.ut.topp < m.ut.jamn) m.ut.topp = m.ut.jamn;
  ++m.ut.fonster;

  if (++m.iSekund < FONSTER_PER_SEKUND) return;
  double prov = static_cast<double>(m.fonster) * FONSTER_PER_SEKUND;
  m.ut.sekund = effektTillDb(static_cast<float>(m.summaSekund / prov));
  m.ut.klippta = m.klipptaNu;
  m.ut.ingaData = m.minProv == m.maxProv;
  ++m.ut.sekunder;
  nollaSekund(m);
}

}  // namespace

float effektTillDb(float effekt) {
  if (!(effekt > 5.0e-13f)) return GOLV_DB;   // också om talet inte är ett tal
  float db = 10.0f * log10f(2.0f * effekt);
  return db < GOLV_DB ? GOLV_DB : db;
}

float dbTillEffekt(float db) { return 0.5f * powf(10.0f, db * 0.1f); }

void start(Matare &m, int takt) {
  if (takt < FONSTER_PER_SEKUND) takt = FONSTER_PER_SEKUND;
  m.takt = takt;
  m.fonster = takt / FONSTER_PER_SEKUND;
  // Filtret som tar bort likspänning: y = g * (x - förra x) + r * y.
  // g gör att förstärkningen är 1 vid de högsta frekvenserna.
  m.dcR = expf(-6.2831853f * BRYTFREKVENS_HZ / static_cast<float>(takt));
  m.dcG = 0.5f * (1.0f + m.dcR);
  m.kUpp = 1.0f - expf(-FONSTER_S / UPP_TID_S);
  m.kNer = 1.0f - expf(-FONSTER_S / NER_TID_S);
  m.forsta = true;
  m.forraProv = 0;
  m.y = 0.0f;
  m.iFonster = 0;
  m.summaFonster = 0.0f;
  nollaSekund(m);
  m.jamnEffekt = 0.0f;
  m.toppAlder = 0.0f;
  m.ut.nu = GOLV_DB;
  m.ut.jamn = GOLV_DB;
  m.ut.topp = GOLV_DB;
  m.ut.sekund = GOLV_DB;
  m.ut.fonster = 0;
  m.ut.sekunder = 0;
  m.ut.klippta = 0;
  m.ut.ingaData = false;
}

bool mata(Matare &m, const int32_t *prov, int antal) {
  bool nytt = false;
  for (int i = 0; i < antal; ++i) {
    int32_t x = prov[i];
    // Full nivå räknas som klippt. Värden utanför 24 bitar ska inte finnas,
    // men hålls inom gränserna så att skillnaden nedan aldrig spiller över.
    if (x >= FULL_NIVA - 1) {
      x = FULL_NIVA - 1;
      ++m.klipptaNu;
    } else if (x <= -FULL_NIVA) {
      x = -FULL_NIVA;
      ++m.klipptaNu;
    }
    if (x < m.minProv) m.minProv = x;
    if (x > m.maxProv) m.maxProv = x;

    // Det första provet blir filtrets utgångsläge, så att en fast
    // likspänning inte ger en stöt i början.
    if (m.forsta) {
      m.forraProv = x;
      m.forsta = false;
    }
    // Skillnaden räknas i heltal och är därför exakt.
    float d = static_cast<float>(x - m.forraProv) * SKALA;
    m.forraProv = x;
    m.y = m.dcG * d + m.dcR * m.y;
    if (m.y < NASTAN_NOLL && m.y > -NASTAN_NOLL) m.y = 0.0f;
    m.summaFonster += m.y * m.y;

    if (++m.iFonster == m.fonster) {
      fonsterKlart(m);
      nytt = true;
    }
  }
  return nytt;
}

// ---------------------------------------------------------------------------
// Kanalval
// ---------------------------------------------------------------------------

void start(Kanalval &k) {
  k.kanal = KANAL_HOGER;
  k.ramar = 0;
  k.inteNoll[KANAL_VANSTER] = 0;
  k.inteNoll[KANAL_HOGER] = 0;
  k.avgjord = false;
  k.harData = false;
}

bool kanalKoll(Kanalval &k, const int32_t *stereo, int ramar, int takt) {
  for (int i = 0; i < ramar; ++i) {
    if (provUrOrd(stereo[2 * i + KANAL_VANSTER]) != 0) ++k.inteNoll[KANAL_VANSTER];
    if (provUrOrd(stereo[2 * i + KANAL_HOGER]) != 0) ++k.inteNoll[KANAL_HOGER];
  }
  k.ramar += static_cast<uint32_t>(ramar);
  if (k.ramar < static_cast<uint32_t>(takt)) return false;

  int annan = k.kanal == KANAL_HOGER ? KANAL_VANSTER : KANAL_HOGER;
  bool bytt = false;
  k.harData = k.inteNoll[k.kanal] > 0;
  if (!k.harData && k.inteNoll[annan] > 0) {
    k.kanal = annan;
    k.harData = true;
    bytt = true;
  }
  k.avgjord = true;
  k.ramar = 0;
  k.inteNoll[KANAL_VANSTER] = 0;
  k.inteNoll[KANAL_HOGER] = 0;
  return bytt;
}

// ---------------------------------------------------------------------------
// Jämförelsen
// ---------------------------------------------------------------------------

namespace {

void tomSekunder(Jamforelse &j) {
  j.antal = 0;
  j.plats = 0;
}

}  // namespace

void start(Jamforelse &j) {
  for (float &s : j.sek) s = GOLV_DB;
  tomSekunder(j);
  j.hoppa = 0;
  j.mater = false;
  j.harReferens = false;
  j.referens = GOLV_DB;
}

void sattReferens(Jamforelse &j, float db) {
  j.referens = db;
  j.harReferens = true;
  j.mater = false;
  j.hoppa = 0;
}

void taBortReferens(Jamforelse &j) {
  j.harReferens = false;
  j.referens = GOLV_DB;
  j.mater = false;
  j.hoppa = 0;
}

void borjaMata(Jamforelse &j) {
  j.mater = true;
  j.hoppa = HOPPA_SEKUNDER;
  tomSekunder(j);
}

void fingerNere(Jamforelse &j) {
  if (!j.mater) return;
  j.hoppa = HOPPA_SEKUNDER;
  tomSekunder(j);
}

void avbrytMatning(Jamforelse &j) {
  j.mater = false;
  j.hoppa = 0;
}

bool nySekund(Jamforelse &j, float sekundDb) {
  if (j.mater && j.hoppa > 0) {
    --j.hoppa;
    tomSekunder(j);
    return false;
  }
  j.sek[j.plats] = sekundDb;
  j.plats = (j.plats + 1) % JAMFOR_SEKUNDER;
  if (j.antal < JAMFOR_SEKUNDER) ++j.antal;
  if (!j.mater) return false;

  float m = GOLV_DB, spridning = 0.0f;
  if (!medel(j, &m, &spridning)) return false;
  // En referens måste vara stadig, och den får inte vara tystnad.
  if (spridning > STADIG_DB || m <= GOLV_DB + 1.0f) return false;
  j.referens = m;
  j.harReferens = true;
  j.mater = false;
  return true;
}

bool medel(const Jamforelse &j, float *db, float *spridning) {
  if (j.antal < JAMFOR_SEKUNDER) return false;
  float summa = 0.0f, lagst = j.sek[0], hogst = j.sek[0];
  for (float s : j.sek) {
    summa += dbTillEffekt(s);
    if (s < lagst) lagst = s;
    if (s > hogst) hogst = s;
  }
  if (db != nullptr) *db = effektTillDb(summa / JAMFOR_SEKUNDER);
  if (spridning != nullptr) *spridning = hogst - lagst;
  return true;
}

bool skillnad(const Jamforelse &j, float *db) {
  if (!j.harReferens || j.mater) return false;
  float m = GOLV_DB;
  if (!medel(j, &m, nullptr)) return false;
  if (db != nullptr) *db = m - j.referens;
  return true;
}

Bedomning bedom(float skillnadDb) {
  if (skillnadDb >= GRANS_LIKA_DB) return HOGRE;
  if (skillnadDb > -GRANS_LIKA_DB) return LIKA;
  if (skillnadDb > -GRANS_MYCKET_DB) return LAGRE;
  return MYCKET_LAGRE;
}

int prickar(float skillnadDb) {
  float storlek = skillnadDb < 0.0f ? -skillnadDb : skillnadDb;
  if (!(storlek < static_cast<float>(PRICKAR_MAX))) return PRICKAR_MAX;   // också om talet inte är ett tal
  return static_cast<int>(storlek + 0.5f);
}

}  // namespace ljudniva
