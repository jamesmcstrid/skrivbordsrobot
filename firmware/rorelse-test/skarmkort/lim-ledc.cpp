// Limmet mot LEDC på skärmkortet. Se lim-ledc.h.
//
// ALDRIG KOMPILERAT. Skrivet för Arduino-ESP32 3.1.1 (pioarduino 53.03.11),
// samma som firmware/lo och firmware/ljud-test. Bara två funktioner används,
// och båda finns i Waveshares drivrutin i firmware/ljud-test/src/waveshare/
// Display_SPD2010.cpp, som kompilerar med den versionen:
//   ledcAttach(pinne, frekvens, bitar)  kopplar pinnen till en ledig kanal
//   ledcWrite(pinne, steg)              pulsens längd i steg. 0 är ingen puls
// ESP32-S3 har högst 14 bitar i LEDC, och det är det som används.
// Bakgrundsljuset (Display_SPD2010.cpp) har en egen kanal med annan frekvens.
// Att de två inte delar timer kontrolleras när filen kompileras.

#include "lim-ledc.h"

#include <Arduino.h>

#include "servo.h"

namespace lim {

namespace {

const int PINNE[2] = {12, 13};     // servo::VRID och servo::LUT (B13)
const uint32_t FREKVENS = 50;      // Hz: 20 000 mikrosekunder, som i servo::K.periodUs
const uint8_t BITAR = 14;          // 16384 steg, som i servo::K.stegPerPeriod
bool kopplad[2] = {false, false};
int senast[2] = {-1, -1};

}  // namespace

bool start() {
  bool ok = true;
  for (int i = 0; i < 2; ++i) {
    kopplad[i] = ledcAttach(PINNE[i], FREKVENS, BITAR);
    if (kopplad[i]) {
      ledcWrite(PINNE[i], 0);
      senast[i] = 0;
    } else {
      ok = false;
    }
  }
  return ok;
}

void puls(int axel, int steg) {
  if (axel != servo::VRID && axel != servo::LUT) return;
  if (!kopplad[axel]) return;
  if (steg < 0) steg = 0;
  if (steg == senast[axel]) return;
  senast[axel] = steg;
  ledcWrite(PINNE[axel], (uint32_t)steg);
}

}  // namespace lim
