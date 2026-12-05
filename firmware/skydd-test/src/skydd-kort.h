// skydd-kort: det som kopplar modulen skydd till kortet. Arduino-kod.
//
// - LagringNvs: de två platserna som två nycklar i kortets NVS-minne
//   (Preferences, namnrymden "skydd").
// - VakthundTwdt: ESP-IDF:s vakthund för uppgifter (task watchdog). Den
//   uppgift som anropar starta() bevakas, det vill säga huvudslingan.
// - orsakNu(): varför kortet startade, ur esp_reset_reason().
//
// Allt annat om skydd ligger i skydd.h, utan Arduino-kod.
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen är en kopia
// därifrån med samma kod. Ändra i firmware/lo och kopiera hit.

#pragma once

#include <Preferences.h>
#include "skydd.h"

class LagringNvs : public skydd::Lagring {
 public:
  bool borja();   // öppnar namnrymden. Svarar false om NVS inte går att öppna
  int las(int plats, uint8_t *data, int storlek) override;
  bool skriv(int plats, const uint8_t *data, int langd) override;

 private:
  Preferences prefs_;
  bool oppen_ = false;
};

class VakthundTwdt : public skydd::Vakthund {
 public:
  bool starta(uint32_t tidMs) override;
  void mata() override;

 private:
  bool startad_ = false;
};

skydd::Orsak orsakNu();
int orsakKodNu();   // ESP-IDF:s eget tal, för loggen
