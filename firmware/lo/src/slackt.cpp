// slackt: trippeltryck på skärmen släcker Lo, och tänder Lo igen. Se slackt.h.

#include "slackt.h"

namespace slackt {
namespace {

uint32_t ms(float sek) { return sek <= 0.0f ? 0u : static_cast<uint32_t>(sek * 1000.0f + 0.5f); }

Trippel trippel;
bool slackt_ = false;
bool avBud_ = false;   // släckt av ett bud utifrån (B40)

}  // namespace

Trippel::Trippel(const Installningar &s) : s_(s) {}

void Trippel::nollstall() { t_ = Tillstand(); }

bool Trippel::slut(uint32_t nu) {
  Tillstand &t = t_;
  t.nere = false;
  t.tyst = false;
  if (!t.giltig || t.sedd - t.land > ms(s_.tryckMax)) {   // för lång, ett drag, eller under spärren
    t.rad = 0;
    return false;
  }
  if (t.rad > 0 && t.land - t.forraLand > ms(s_.mellanMax)) t.rad = 0;   // för lång paus: det här är första trycket
  t.rad += 1;
  t.forraLand = t.land;
  if (t.rad < s_.antal) return false;
  t.rad = 0;
  t.sparrad = true;
  t.sparrFran = nu;
  return true;
}

bool Trippel::pek(bool nere, float x, float y, uint32_t nu) {
  Tillstand &t = t_;
  bool bytt = false;

  // Är den pågående beröringen slut? Det krävs minst ett prov utan finger,
  // och att uppehållet har varat glappMin. Annars kan två prov med fingret
  // nere som råkar komma glest se ut som två tryck.
  if (t.nere && (t.tyst || !nere) && nu - t.sedd >= ms(s_.glappMin)) bytt = slut(nu);

  // Spärren släpper när tiden har gått och inget finger ligger kvar.
  if (t.sparrad && !t.nere && nu - t.sparrFran >= ms(s_.sparr)) t.sparrad = false;

  if (nere) {
    if (!t.nere) {   // fingret landar
      t.nere = true;
      t.giltig = !t.sparrad;
      t.land = nu;
      t.landX = x;
      t.landY = y;
    } else {
      float dx = x - t.landX, dy = y - t.landY;
      if (dx * dx + dy * dy > s_.flyttMax * s_.flyttMax) t.giltig = false;
      if (nu - t.land > ms(s_.tryckMax)) t.giltig = false;
    }
    t.sedd = nu;
    t.tyst = false;
  } else if (t.nere) {
    t.tyst = true;   // beröringen är slut om inget finger kommer inom glappMin
  } else if (t.rad > 0 && nu - t.forraLand > ms(s_.mellanMax)) {
    t.rad = 0;       // nästa tryck kom inte i tid
  }
  return bytt;
}

void start(bool slackt) {
  trippel.nollstall();
  slackt_ = slackt;
  avBud_ = false;
}

bool pek(bool nere, float x, float y, uint32_t tidMs) {
  if (!trippel.pek(nere, x, y, tidMs)) return false;
  slackt_ = !slackt_;
  avBud_ = false;
  return true;
}

void satt(bool slackt) {
  slackt_ = slackt;
  avBud_ = false;
  trippel.nollstall();
}

bool bud(bool slack) {
  if (slack) {
    if (slackt_) return false;   // redan släckt: den som släckte bestämmer
    slackt_ = true;
    avBud_ = true;
    return true;
  }
  if (!slackt_ || !avBud_) return false;
  slackt_ = false;
  avBud_ = false;
  return true;
}

bool avBud() { return slackt_ && avBud_; }

bool ar() { return slackt_; }

}  // namespace slackt
