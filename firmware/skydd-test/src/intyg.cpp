// intyg: när räknas en ny version som fungerande? Se intyg.h.

#include "intyg.h"

namespace intyg {

const char *namn(Lage l) {
  switch (l) {
    case Lage::behovsInte: return "behövs inte";
    case Lage::vantar: return "väntar på intyg";
    case Lage::intygad: return "intygad";
    case Lage::backar: return "backar";
  }
  return "okänt";
}

Intyg::Intyg(const Installningar &s) : s_(s) {}

void Intyg::start(bool nyVersion, uint32_t nuMs) {
  startMs_ = nuMs;
  lage_ = nyVersion ? Lage::vantar : Lage::behovsInte;
}

Beslut Intyg::tick(uint32_t nuMs, bool natUppe) {
  if (lage_ != Lage::vantar) return Beslut::inget;
  uint32_t tid = gatt(nuMs);
  if (tid >= s_.minstMs && natUppe) {
    lage_ = Lage::intygad;
    return Beslut::intyga;
  }
  if (tid >= s_.senastMs) {
    lage_ = Lage::backar;
    return Beslut::backa;
  }
  return Beslut::inget;
}

}  // namespace intyg
