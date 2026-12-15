// minne-kort: minnets plats på kortet (B41). Arduino-kod.
//
// Posten ligger som en nyckel i kortets NVS-minne (Preferences, namnrymden
// "minne"), skild från skyddets räknare i namnrymden "skydd". Reglerna och
// posten ligger i minne.h, utan Arduino-kod.
//
// Inte provat på kortet.
#pragma once

#include <Preferences.h>

#include "minne.h"

class MinneNvs : public minne::Lagring {
 public:
  bool borja();   // öppnar namnrymden. Svarar false om NVS inte går att öppna
  int las(uint8_t *data, int storlek) override;
  bool skriv(const uint8_t *data, int langd) override;

 private:
  Preferences prefs_;
  bool oppen_ = false;
};
