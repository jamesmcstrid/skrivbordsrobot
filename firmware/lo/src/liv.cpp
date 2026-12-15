// liv: det som händer Lo utan att någon rör vid den. Se liv.h.

#include "liv.h"

#include "ansikte.h"
#include "koppling.h"
#include "slackt.h"

namespace liv {

namespace {

const char *const UTIFRAN = "utifrån";
const char *const DYGNET = "dygnet";

// Ett steg i en scen. Blicken i ansiktets enheter: x plus är skärmens högra
// sida, y plus är nedåt. (0, -3) är att se på den som sitter framför.
struct Steg {
  float vid;     // sekunder efter scenens början
  bool kisa;     // kisa nöjt i stället för att flytta blicken
  float x, y;    // vart blicken går
  float tid;     // hur fort den går dit
  float vila;    // hur länge den blir kvar
};

// Alla mått är GISSADE och ska ses på kortet. Varje blick blir kvar (vila)
// tills nästa steg tar över, så att ansiktets egna blickhopp inte kommer emellan.
const Steg SER_SIG_OM[] = {
    {0.9f, false, -15.0f, -1.0f, 0.12f, 1.7f},
    {2.5f, false, 15.0f, -2.0f, 0.14f, 1.7f},
    {4.1f, false, 0.0f, 0.0f, 0.12f, 0.8f},
};
const Steg SER_PA_DIG[] = {
    {1.0f, false, 0.0f, -3.0f, 0.12f, 2.5f},
    {2.0f, true, 0.0f, 0.0f, 0.0f, 0.0f},
};
// Skygg: snabba blickar åt sidorna, och till slut nedåt i stället för på dig.
const Steg SPANAR[] = {
    {0.6f, false, -17.0f, 0.0f, 0.06f, 0.8f},
    {1.3f, false, 17.0f, 0.0f, 0.06f, 0.8f},
    {2.0f, false, -10.0f, 3.0f, 0.06f, 1.0f},
    {2.9f, false, 0.0f, 2.0f, 0.10f, 0.8f},
};
// Morgon: ser på dig och kisar, ser sig om, och ser på dig igen.
const Steg MORGON[] = {
    {1.2f, false, 0.0f, -3.0f, 0.14f, 3.3f},
    {2.2f, true, 0.0f, 0.0f, 0.0f, 0.0f},
    {4.4f, false, -14.0f, -1.0f, 0.12f, 1.7f},
    {6.0f, false, 14.0f, -2.0f, 0.14f, 1.7f},
    {7.6f, false, 0.0f, -3.0f, 0.12f, 1.5f},
};

struct Manus {
  const Steg *steg;
  int antal;
};

Manus manus(Scen s) {
  switch (s) {
    case Scen::serSigOm: return {SER_SIG_OM, static_cast<int>(sizeof(SER_SIG_OM) / sizeof(SER_SIG_OM[0]))};
    case Scen::serPaDig: return {SER_PA_DIG, static_cast<int>(sizeof(SER_PA_DIG) / sizeof(SER_PA_DIG[0]))};
    case Scen::spanar: return {SPANAR, static_cast<int>(sizeof(SPANAR) / sizeof(SPANAR[0]))};
    case Scen::morgon: return {MORGON, static_cast<int>(sizeof(MORGON) / sizeof(MORGON[0]))};
    case Scen::ingen: break;
  }
  return {nullptr, 0};
}

Installningar inst;
minne::Minne minnet_;
dygn::Rytm rytm_;
bud::Mottagare mottagare_;

const char *kalla_ = nullptr;
bool lataNatt_ = false;

Scen scen_ = Scen::ingen;
int stegNr_ = 0;          // nästa steg i scenen
float scenTid_ = 0.0f;    // sekunder sedan scenen började. Räknas i dt, så att den håller när klockan går ett varv
float spegel_ = 1.0f;     // -1: scenen spelas spegelvänd

uint32_t fro_ = 0x1B873593u;

float slump() {   // 0 till 1
  fro_ ^= fro_ << 13;
  fro_ ^= fro_ >> 17;
  fro_ ^= fro_ << 5;
  return static_cast<float>(fro_ >> 8) * (1.0f / 16777216.0f);
}

Scen valjScen(bool morgon) {
  float trygg = minnet_.trygghet();
  float s = slump();
  if (trygg < inst.skyggUnder) return s < 0.7f ? Scen::spanar : Scen::serSigOm;
  if (morgon) return Scen::morgon;
  if (trygg > inst.tryggOver) return s < 0.6f ? Scen::serPaDig : Scen::serSigOm;
  return s < 0.75f ? Scen::serSigOm : Scen::serPaDig;
}

void borjaScen(Scen s) {
  scen_ = s;
  stegNr_ = 0;
  scenTid_ = 0.0f;
  spegel_ = slump() < 0.5f ? -1.0f : 1.0f;
}

void spelaScen(float t, float dt) {
  if (scen_ == Scen::ingen) return;
  if (beteende::tillstand().sover) {   // somnade om mitt i scenen
    scen_ = Scen::ingen;
    return;
  }
  scenTid_ += dt;
  Manus m = manus(scen_);
  while (stegNr_ < m.antal && scenTid_ >= m.steg[stegNr_].vid) {
    const Steg &g = m.steg[stegNr_];
    if (g.kisa) ansikte::kisaNojt(t);
    else ansikte::tittaDit(t, g.x * spegel_, g.y, g.tid, g.vila);
    ++stegNr_;
  }
  if (stegNr_ >= m.antal) scen_ = Scen::ingen;
}

void ge(beteende::Handelse h, float t, const char *varifran) {
  kalla_ = varifran;
  koppling::handelse(h, t);
  kalla_ = nullptr;
}

}  // namespace

const char *namn(Scen s) {
  switch (s) {
    case Scen::ingen: return "ingen";
    case Scen::serSigOm: return "ser sig om";
    case Scen::serPaDig: return "ser på dig";
    case Scen::spanar: return "spanar";
    case Scen::morgon: return "morgon";
  }
  return "";
}

bool start(minne::Lagring *lagring, uint32_t fro, uint32_t nuMs) {
  fro_ = fro != 0 ? fro : 0x1B873593u;
  kalla_ = nullptr;
  lataNatt_ = false;
  scen_ = Scen::ingen;
  stegNr_ = 0;
  scenTid_ = 0.0f;
  spegel_ = 1.0f;
  mottagare_.nollstall();
  rytm_.start(fro_ * 2654435761u + 11u);
  return minnet_.start(lagring, nuMs);
}

Kom datagram(const uint8_t *data, int langd, uint32_t nuMs, float t) {
  Kom k;
  k.sort = mottagare_.tag(data, langd, nuMs);
  beteende::Handelse h;
  if (bud::tillBeteende(k.sort, &h)) ge(h, t, UTIFRAN);
  else if (k.sort == bud::Sort::slack) k.slacktBytt = slackt::bud(true);
  else if (k.sort == bud::Sort::tand) k.slacktBytt = slackt::bud(false);
  return k;
}

Ut bild(float t, float dt, const Klocka &k, uint32_t nuMs) {
  Ut ut;
  if (dt < 0.0f) dt = 0.0f;
  // Dygnet: natten till beteendet, och väckningen.
  float sekunder = lataNatt_ ? 3.0f * 3600.0f : k.sekunder;
  if (rytm_.bild(dt, sekunder, beteende::tillstand().sover)) {
    vackNu(t, rytm_.morgon());
    ut.vaknade = true;
  }
  beteende::sattNatt(rytm_.natt());
  // Minnet: sparas när det är dags, och tryggheten till beteendet.
  ut.sparade = minnet_.bild(dt, k.dag, nuMs);
  beteende::sattTrygg(minnet_.trygghet());
  spelaScen(t, dt);
  return ut;
}

void vidHandelse(beteende::Handelse h, bool franSinnen) {
  if (franSinnen) minnet_.handelse(h, beteende::tillstand());
  // Något hände: Lo svarar på det i stället för att spela klart scenen.
  if (kalla_ != DYGNET) scen_ = Scen::ingen;
}

const char *kalla() { return kalla_; }

void vackNu(float t, bool morgon) {
  ge(beteende::VAKNA, t, DYGNET);
  borjaScen(valjScen(morgon));
}

void lataNatt(bool pa) { lataNatt_ = pa; }

bool latsasNatt() { return lataNatt_; }

void andraTrygghet(float d) { minnet_.sattTrygghet(minnet_.trygghet() + d); }

bool spara(uint32_t nuMs) { return minnet_.spara(nuMs); }

Scen scen() { return scen_; }

const minne::Minne &minnet() { return minnet_; }

const dygn::Rytm &rytmen() { return rytm_; }

const bud::Mottagare &mottagaren() { return mottagare_; }

const Installningar &installningar() { return inst; }

}  // namespace liv
