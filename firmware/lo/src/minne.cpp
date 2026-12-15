// minne: det Lo minns över tid. Se minne.h.

#include "minne.h"

#include <cmath>

namespace minne {

namespace {

constexpr uint8_t MARKE = 'L';
constexpr uint8_t VERSION = 1;
constexpr float SKALA = 10000.0f;   // tryggheten sparas som heltal, -10000 till 10000

// CRC-16/CCITT-FALSE.
uint16_t crc16(const uint8_t *d, int n) {
  uint16_t c = 0xFFFF;
  for (int i = 0; i < n; ++i) {
    c ^= static_cast<uint16_t>(d[i]) << 8;
    for (int b = 0; b < 8; ++b) c = (c & 0x8000) ? static_cast<uint16_t>((c << 1) ^ 0x1021) : static_cast<uint16_t>(c << 1);
  }
  return c;
}

float inom(float v) { return v < -1.0f ? -1.0f : v > 1.0f ? 1.0f : v; }

void skriv16(uint8_t *d, uint16_t v) {
  d[0] = static_cast<uint8_t>(v);
  d[1] = static_cast<uint8_t>(v >> 8);
}
void skriv32(uint8_t *d, uint32_t v) {
  for (int i = 0; i < 4; ++i) d[i] = static_cast<uint8_t>(v >> (8 * i));
}
uint16_t las16(const uint8_t *d) { return static_cast<uint16_t>(d[0] | (d[1] << 8)); }
uint32_t las32(const uint8_t *d) {
  return static_cast<uint32_t>(d[0]) | (static_cast<uint32_t>(d[1]) << 8) | (static_cast<uint32_t>(d[2]) << 16) |
         (static_cast<uint32_t>(d[3]) << 24);
}

}  // namespace

// Posten: märke, version, trygghet (int16), klappar (u32), dagar (u16),
// senaste dag (u32), kontrollsumma (u16). Minsta byten först.
void packa(const Post &p, uint8_t ut[POST_LANGD]) {
  ut[0] = MARKE;
  ut[1] = VERSION;
  float t = inom(p.trygghet) * SKALA;
  skriv16(ut + 2, static_cast<uint16_t>(static_cast<int16_t>(t < 0.0f ? t - 0.5f : t + 0.5f)));
  skriv32(ut + 4, p.klappar);
  skriv16(ut + 8, p.dagar);
  skriv32(ut + 10, p.senasteDag);
  skriv16(ut + 14, crc16(ut, 14));
}

bool tolka(const uint8_t *data, int langd, Post *p) {
  if (data == nullptr || langd != POST_LANGD) return false;
  if (data[0] != MARKE || data[1] != VERSION) return false;
  if (las16(data + 14) != crc16(data, 14)) return false;
  int16_t t = static_cast<int16_t>(las16(data + 2));
  if (t < -10000 || t > 10000) return false;
  if (p != nullptr) {
    p->trygghet = static_cast<float>(t) / SKALA;
    p->klappar = las32(data + 4);
    p->dagar = las16(data + 8);
    p->senasteDag = las32(data + 10);
  }
  return true;
}

Minne::Minne(const Installningar &s) : s_(s) {}

bool Minne::start(Lagring *lagring, uint32_t nuMs) {
  lagring_ = lagring;
  uint8_t d[POST_LANGD + 4] = {0};
  int n = lagring_ != nullptr ? lagring_->las(d, sizeof(d)) : 0;
  Post p;
  fanns_ = tolka(d, n, &p);
  p_ = fanns_ ? p : Post();
  sparad_ = p_;
  fel_ = false;
  handelseAndrad_ = false;
  klappVila_ = 0.0f;
  glomTid_ = 0.0f;
  senastSkrivet_ = nuMs;
  skrivningar_ = 0;
  return fanns_;
}

void Minne::andra(float d) {
  p_.trygghet = inom(p_.trygghet + d);
  handelseAndrad_ = true;
}

// Modellen räknar en knuff som hårdhänt när tålamodet före var under
// knuffHard, och drar sedan knuffTalamod. Efteråt är tålamodet alltså under
// knuffHard - knuffTalamod precis när knuffen var hårdhänt.
bool Minne::hardKnuff(const beteende::Tillstand &efter) {
  return efter.talamod < beteende::K.knuffHard - beteende::K.knuffTalamod;
}

bool Minne::tjat(const beteende::Tillstand &efter) { return efter.talamod < beteende::K.petaSlut; }

void Minne::handelse(beteende::Handelse h, const beteende::Tillstand &efter) {
  switch (h) {
    case beteende::KLAPP:
      if (p_.klappar < 0xFFFFFFFFu) ++p_.klappar;
      if (klappVila_ <= 0.0f) {   // ett drag över skärmen ger flera klappar: de räknas som en
        andra(s_.klapp);
        klappVila_ = s_.klappVila;
      }
      break;
    case beteende::SKAKA: andra(s_.skaka); break;
    case beteende::VALT: andra(s_.valt); break;
    case beteende::KNUFF:
      if (hardKnuff(efter)) andra(s_.hard);
      break;
    case beteende::PETA:
      if (tjat(efter)) andra(s_.tjat);   // tålamodet är slut
      break;
    default: break;
  }
}

// Glömskan ändrar tryggheten lite hela tiden. Den får inte ge en skrivning
// var tionde minut, så den sparas först efter sparaSteg. Det en händelse
// ändrar sparas däremot vid nästa tillfälle.
bool Minne::andrad() const {
  return handelseAndrad_ || std::fabs(p_.trygghet - sparad_.trygghet) >= s_.sparaSteg || p_.dagar != sparad_.dagar ||
         p_.senasteDag != sparad_.senasteDag || p_.klappar - sparad_.klappar >= s_.sparaKlappar;
}

bool Minne::bild(float dt, uint32_t dag, uint32_t nuMs) {
  if (dt < 0.0f) dt = 0.0f;
  if (klappVila_ > 0.0f) klappVila_ -= dt;

  // Glömskan räknas i steg: i float är ett steg per bild för litet för att synas.
  glomTid_ += dt;
  if (glomTid_ >= s_.glomSteg) {
    p_.trygghet *= std::exp(-glomTid_ / s_.glomska);
    glomTid_ = 0.0f;
  }

  if (dag != 0 && dag != p_.senasteDag) {   // en ny dag med Lo igång
    p_.senasteDag = dag;
    if (p_.dagar < 0xFFFFu) ++p_.dagar;
  }

  if (!andrad() || nuMs - senastSkrivet_ < s_.sparaMellanMs) return false;
  return spara(nuMs);
}

bool Minne::spara(uint32_t nuMs) {
  bool olika = p_.trygghet != sparad_.trygghet || p_.klappar != sparad_.klappar || p_.dagar != sparad_.dagar ||
               p_.senasteDag != sparad_.senasteDag;
  if (!olika) return false;
  uint8_t d[POST_LANGD];
  packa(p_, d);
  senastSkrivet_ = nuMs;   // också när det går fel: försök inte igen varje bild
  if (lagring_ == nullptr) return false;
  if (!lagring_->skriv(d, POST_LANGD)) {
    fel_ = true;
    return false;
  }
  fel_ = false;
  sparad_ = p_;
  handelseAndrad_ = false;
  ++skrivningar_;
  return true;
}

void Minne::sattTrygghet(float v) {
  p_.trygghet = inom(v);
  handelseAndrad_ = true;
}

}  // namespace minne
