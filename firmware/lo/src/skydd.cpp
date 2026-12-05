// skydd: räknare för omstarter, säkert läge och vakthund. Se skydd.h.

#include "skydd.h"

namespace skydd {

namespace {

// Postens form, alla tal med minsta byten först:
//   0..3    "LoSk"
//   4       version
//   5       raden
//   6       anmälan: 0 eller 1
//   7       noll
//   8..11   löpnummer
//   12..43  åtta räknare
//   44..47  CRC-32 över byte 0..43
constexpr uint8_t MAGI[4] = {'L', 'o', 'S', 'k'};
constexpr uint8_t VERSION = 2;   // 2: anmälan och räknaren oanmald (2026-12-05)
constexpr int RAKNARE_VID = 12;
constexpr int CRC_VID = RAKNARE_VID + 4 * ANTAL_ORSAKER;

static_assert(CRC_VID + 4 == POST_LANGD, "postens längd stämmer inte med innehållet");

void skriv32(uint8_t *p, uint32_t v) {
  p[0] = static_cast<uint8_t>(v);
  p[1] = static_cast<uint8_t>(v >> 8);
  p[2] = static_cast<uint8_t>(v >> 16);
  p[3] = static_cast<uint8_t>(v >> 24);
}

uint32_t las32(const uint8_t *p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
         (static_cast<uint32_t>(p[3]) << 24);
}

// CRC-32 som i zip och Ethernet (polynom 0xEDB88320), bit för bit.
uint32_t crc32(const uint8_t *data, int langd) {
  uint32_t c = 0xFFFFFFFFu;
  for (int i = 0; i < langd; ++i) {
    c ^= data[i];
    for (int b = 0; b < 8; ++b) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return ~c;
}

int plats(Orsak o) {
  int i = static_cast<int>(o);
  return (i >= 0 && i < ANTAL_ORSAKER) ? i : static_cast<int>(Orsak::annat);
}

}  // namespace

const char *namn(Orsak o) {
  switch (o) {
    case Orsak::stromPa: return "ström på";
    case Orsak::program: return "anmäld omstart från programmet";
    case Orsak::usb: return "omstart via USB";
    case Orsak::stromfall: return "strömfall";
    case Orsak::vakthund: return "vakthund";
    case Orsak::krasch: return "krasch";
    case Orsak::annat: return "annat";
    case Orsak::oanmald: return "oanmäld omstart från programmet";
  }
  return "annat";
}

bool onormal(Orsak o) {
  switch (o) {
    case Orsak::stromPa:
    case Orsak::program:
    case Orsak::usb:
      return false;
    case Orsak::stromfall:
    case Orsak::vakthund:
    case Orsak::krasch:
    case Orsak::annat:
    case Orsak::oanmald:
      return true;
  }
  return true;
}

Orsak orsakUrKod(int espKod) {
  switch (espKod) {
    case 1:
    case 2: return Orsak::stromPa;
    case 3:
    case 8: return Orsak::program;
    case 4:
    case 15: return Orsak::krasch;
    case 5:
    case 6:
    case 7: return Orsak::vakthund;
    case 9:
    case 14: return Orsak::stromfall;
    case 11:
    case 12: return Orsak::usb;
    default: return Orsak::annat;   // 0, 10, 13 och okända tal
  }
}

const char *namn(Lage l) { return l == Lage::vanligt ? "vanligt läge" : "säkert läge"; }

void packa(const Rakning &r, uint32_t lopnummer, uint8_t *post) {
  for (int i = 0; i < 4; ++i) post[i] = MAGI[i];
  post[4] = VERSION;
  post[5] = r.rad;
  post[6] = r.anmald ? 1 : 0;
  post[7] = 0;
  skriv32(post + 8, lopnummer);
  for (int i = 0; i < ANTAL_ORSAKER; ++i) skriv32(post + RAKNARE_VID + 4 * i, r.perOrsak[i]);
  skriv32(post + CRC_VID, crc32(post, CRC_VID));
}

bool packaUpp(const uint8_t *post, int langd, Rakning *r, uint32_t *lopnummer) {
  if (langd != POST_LANGD) return false;
  for (int i = 0; i < 4; ++i)
    if (post[i] != MAGI[i]) return false;
  if (post[4] != VERSION) return false;
  if (las32(post + CRC_VID) != crc32(post, CRC_VID)) return false;
  if (post[6] > 1 || post[7] != 0) return false;
  r->rad = post[5];
  r->anmald = post[6];
  *lopnummer = las32(post + 8);
  for (int i = 0; i < ANTAL_ORSAKER; ++i) r->perOrsak[i] = las32(post + RAKNARE_VID + 4 * i);
  return true;
}

Skydd::Skydd(Lagring &lagring, Vakthund &vakthund, const Installningar &s)
    : lagring_(lagring), vakthund_(vakthund), s_(s) {}

// Läser båda platserna och tar den giltiga posten med högst löpnummer.
// Nästa sparning går till den andra platsen.
void Skydd::ladda() {
  Rakning funnen[PLATSER] = {};
  uint32_t nummer[PLATSER] = {0, 0};
  bool giltig[PLATSER] = {false, false};
  lastaPoster_ = 0;
  for (int p = 0; p < PLATSER; ++p) {
    uint8_t post[POST_LANGD] = {};
    int langd = lagring_.las(p, post, POST_LANGD);
    giltig[p] = packaUpp(post, langd, &funnen[p], &nummer[p]);
    if (giltig[p]) ++lastaPoster_;
  }
  int nyast = -1;
  if (giltig[0] && giltig[1])
    nyast = static_cast<int32_t>(nummer[0] - nummer[1]) >= 0 ? 0 : 1;
  else if (giltig[0])
    nyast = 0;
  else if (giltig[1])
    nyast = 1;

  if (nyast < 0) {
    r_ = Rakning();
    lopnummer_ = 0;
    nastaPlats_ = 0;
  } else {
    r_ = funnen[nyast];
    lopnummer_ = nummer[nyast];
    nastaPlats_ = nyast ^ 1;
  }
}

bool Skydd::spara() {
  uint8_t post[POST_LANGD];
  packa(r_, lopnummer_ + 1, post);
  if (!lagring_.skriv(nastaPlats_, post, POST_LANGD)) {
    // Platsen kan vara halvskriven. Den andra har kvar den förra posten, och
    // nästa försök går till samma plats igen.
    lagringsfel_ = true;
    return false;
  }
  lopnummer_ += 1;
  nastaPlats_ ^= 1;
  return true;
}

Lage Skydd::start(Orsak orsak, uint32_t nuMs) {
  orsak_ = static_cast<Orsak>(plats(orsak));
  startMs_ = nuMs;
  minutKlar_ = false;
  lagringsfel_ = false;

  ladda();
  radFore_ = r_.rad;
  // Anmälan gäller bara den här starten. Den raderas i posten som sparas nedan.
  anmaldFore_ = r_.anmald != 0;
  r_.anmald = 0;
  if (orsak_ == Orsak::program && !anmaldFore_) orsak_ = Orsak::oanmald;

  uint32_t &antal = r_.perOrsak[plats(orsak_)];
  if (antal != UINT32_MAX) antal += 1;

  if (onormal(orsak_)) {
    if (r_.rad != UINT8_MAX) r_.rad += 1;
  } else {
    r_.rad = 0;
  }
  lage_ = r_.rad >= s_.grans ? Lage::sakert : Lage::vanligt;
  startad_ = true;

  // Går sparningen inte finns en gammal anmälan kvar. Ett försök till, till
  // samma plats. Går inte heller det syns det i lagringsfel().
  if (!spara() && anmaldFore_) spara();
  vakthund_.starta(s_.vakthundMs);
  return lage_;
}

bool Skydd::tick(uint32_t nuMs) {
  vakthund_.mata();
  if (!startad_ || minutKlar_) return false;
  if (static_cast<uint32_t>(nuMs - startMs_) < s_.minutMs) return false;
  minutKlar_ = true;
  // I säkert läge står raden kvar: bara en vanlig start tar Lo därifrån.
  if (lage_ == Lage::vanligt && r_.rad != 0) {
    r_.rad = 0;
    spara();
  }
  return true;
}

void Skydd::mata() { vakthund_.mata(); }

bool Skydd::anmalOmstart() {
  if (!startad_) return false;   // lagringen är inte läst än
  r_.anmald = 1;
  return spara();
}

void Skydd::angraOmstart() {
  if (!startad_ || r_.anmald == 0) return;
  r_.anmald = 0;
  spara();
}

void Skydd::nollstall() {
  if (!startad_) return;   // lagringen är inte läst än
  uint8_t anmald = r_.anmald;
  r_ = Rakning();
  r_.anmald = anmald;   // en väntande anmälan står kvar
  spara();
}

uint32_t Skydd::starter() const {
  uint32_t summa = 0;
  for (int i = 0; i < ANTAL_ORSAKER; ++i) {
    uint32_t n = r_.perOrsak[i];
    summa = (UINT32_MAX - summa < n) ? UINT32_MAX : summa + n;
  }
  return summa;
}

uint32_t Skydd::onormala() const {
  uint32_t summa = 0;
  for (int i = 0; i < ANTAL_ORSAKER; ++i) {
    if (!onormal(static_cast<Orsak>(i))) continue;
    uint32_t n = r_.perOrsak[i];
    summa = (UINT32_MAX - summa < n) ? UINT32_MAX : summa + n;
  }
  return summa;
}

}  // namespace skydd
