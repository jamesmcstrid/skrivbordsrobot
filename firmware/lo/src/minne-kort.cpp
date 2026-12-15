// minne-kort: minnets plats på kortet. Se minne-kort.h.

#include "minne-kort.h"

namespace {
const char *const NYCKEL = "post";
}

bool MinneNvs::borja() {
  oppen_ = prefs_.begin("minne", false);
  return oppen_;
}

int MinneNvs::las(uint8_t *data, int storlek) {
  if (!oppen_ || data == nullptr || storlek <= 0) return 0;
  if (!prefs_.isKey(NYCKEL)) return 0;   // första starten
  size_t langd = prefs_.getBytesLength(NYCKEL);
  if (langd == 0 || langd > static_cast<size_t>(storlek)) return 0;
  return static_cast<int>(prefs_.getBytes(NYCKEL, data, static_cast<size_t>(storlek)));
}

// NVS skriver en post i taget med kontrollsumma: försvinner strömmen mitt i
// finns det gamla värdet kvar. Posten har dessutom sin egen kontrollsumma.
bool MinneNvs::skriv(const uint8_t *data, int langd) {
  if (!oppen_ || data == nullptr || langd <= 0) return false;
  return prefs_.putBytes(NYCKEL, data, static_cast<size_t>(langd)) == static_cast<size_t>(langd);
}
