// bud-kort: uttaget där buden kommer in på kortet. Se bud-kort.h.
//
// Arduino-ESP32 3.1.1, libraries/Network/src/NetworkUdp.cpp: parsePacket()
// frågar först uttaget om något väntar och svarar annars 0 direkt. Finns ett
// datagram läses det till en egen buffert, som måste tömmas (read) eller
// kastas (clear) innan nästa går att hämta.

#include "bud-kort.h"

#include <Arduino.h>
#include <WiFiUdp.h>

#include "bud.h"

namespace budkort {

namespace {

WiFiUDP udp;
bool oppen = false;
bool nyss = false;         // öppnades, inte utskrivet än
bool felNu = false;        // gick inte att öppna, inte utskrivet än
uint32_t nastaForsok = 0;  // millis då uttaget får prövas igen efter ett fel

}  // namespace

int las(bool uppe, uint8_t *data, int storlek) {
  if (!uppe) {
    if (oppen) {   // nätet försvann: stäng, och öppna på nytt när det är tillbaka
      udp.stop();
      oppen = false;
    }
    return 0;
  }
  if (!oppen) {
    uint32_t nu = millis();
    if (static_cast<int32_t>(nu - nastaForsok) < 0) return 0;
    oppen = udp.begin(bud::PORT) != 0;
    if (oppen) {
      nyss = true;
    } else {
      felNu = true;
      nastaForsok = nu + 30000u;   // försök igen om en halv minut
    }
    return 0;
  }
  if (data == nullptr || storlek <= 0) return 0;
  int n = udp.parsePacket();
  if (n <= 0) return 0;
  int fick = udp.read(data, static_cast<size_t>(n < storlek ? n : storlek));
  udp.clear();   // resten av ett för långt datagram kastas
  return fick > 0 ? fick : 0;
}

bool lyssnar() { return oppen; }

bool oppnadesNu() {
  bool v = nyss;
  nyss = false;
  return v;
}

bool misslyckades() {
  bool v = felNu;
  felNu = false;
  return v;
}

}  // namespace budkort
