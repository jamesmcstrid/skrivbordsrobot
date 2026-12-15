// dygn: Los dygnsrytm. Se dygn.h.

#include "dygn.h"

#include <cmath>

namespace dygn {

namespace {

// Resten av a delat med 24, alltid 0 till 24.
float varv(float a) {
  a = std::fmod(a, 24.0f);
  return a < 0.0f ? a + 24.0f : a;
}

}  // namespace

float natt(const Installningar &s, float timme) {
  // Tiden sedan skymningen började, och nattens längd från nattFran till nattTill.
  float sedan = varv(timme - (s.nattFran - s.skymning));
  float langd = varv(s.nattTill - s.nattFran);
  if (sedan < s.skymning) return s.skymning > 0.0f ? sedan / s.skymning : 1.0f;
  sedan -= s.skymning;
  if (sedan < langd) return 1.0f;
  sedan -= langd;
  if (sedan < s.gryning) return 1.0f - sedan / s.gryning;
  return 0.0f;
}

Rytm::Rytm(const Installningar &s) : s_(s) {}

void Rytm::start(uint32_t fro) {
  fro_ = fro != 0 ? fro : 0x2545F491u;
  natt_ = 0.0f;
  kand_ = false;
  varNatt_ = false;
  vantarMorgon_ = false;
  morgon_ = false;
  kvar_ = -1.0f;
}

float Rytm::slump() {
  fro_ ^= fro_ << 13;
  fro_ ^= fro_ >> 17;
  fro_ ^= fro_ << 5;
  return (static_cast<float>(fro_ >> 8) + 1.0f) * (1.0f / 16777216.0f);
}

bool Rytm::bild(float dt, float sekunder, bool sover) {
  if (dt < 0.0f) dt = 0.0f;
  if (sekunder < 0.0f) {   // klockan är inte ställd: alltid dag, och Lo vaknar inte till själv
    kand_ = false;
    natt_ = 0.0f;
    varNatt_ = false;
    vantarMorgon_ = false;
    kvar_ = -1.0f;
    return false;
  }
  kand_ = true;
  float timme = varv(sekunder / 3600.0f);
  natt_ = dygn::natt(s_, timme);
  bool arNatt = natt_ >= s_.nattGrans;
  bool morgon = varNatt_ && !arNatt;   // natten tog slut i den här bilden
  varNatt_ = arNatt;

  if (!sover || arNatt) {   // vaken, eller natt: ingen väckning väntar
    kvar_ = -1.0f;
    vantarMorgon_ = false;
    return false;
  }
  if (morgon) {
    kvar_ = slump() * s_.morgonInom;   // första gången efter natten: snart
    vantarMorgon_ = true;
  } else if (kvar_ < 0.0f) {
    // Lo somnade nyss, eller klockan blev just ställd. Tiden dras ur en
    // exponentialfördelning, så att väckningarna inte kommer i takt.
    float medel = timme >= s_.kvallFran || timme < s_.nattTill ? s_.kvallMellan : s_.dagMellan;
    float v = -medel * std::log(slump());
    if (v < s_.mellanMin) v = s_.mellanMin;
    if (v > medel * s_.mellanMaxGanger) v = medel * s_.mellanMaxGanger;
    kvar_ = v;
  }
  kvar_ -= dt;
  if (kvar_ > 0.0f) return false;
  kvar_ = -1.0f;
  morgon_ = vantarMorgon_;
  vantarMorgon_ = false;
  return true;
}

}  // namespace dygn
