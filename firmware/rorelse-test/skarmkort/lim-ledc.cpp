// Limmet mot LEDC på skärmkortet. Se lim-ledc.h.
//
// KOMPILERAT 2026-12-05 för skärmkortet, se lim-ledc.h. Inte provat på kortet.
// Skrivet för Arduino-ESP32 3.1.1 (pioarduino 53.03.11),
// samma som firmware/lo och firmware/ljud-test. Bara två funktioner används,
// och båda finns i Waveshares drivrutin i firmware/ljud-test/src/waveshare/
// Display_SPD2010.cpp, som kompilerar med den versionen:
//   ledcAttach(pinne, frekvens, bitar)  kopplar pinnen till en ledig kanal
//   ledcWrite(pinne, steg)              pulsens längd i steg. 0 är ingen puls
// ESP32-S3 har högst 14 bitar i LEDC, och det är det som används.
// Bakgrundsljuset (Display_SPD2010.cpp) har en egen kanal med annan frekvens.
//
// ÖPPEN FRÅGA, inte rättad: kompileringen kan inte visa om kanalerna delar
// timer. Enligt esp32-hal-ledc.c i 3.1.1 tar ledcAttach() lägsta lediga
// kanal, och kanal n använder timer (n / 2) % 4, så kanal 0 och 1 delar timer.
// Startas bakgrundsljuset först får det kanal 0 (20 kHz, 10 bitar), och
// vridservot får kanal 1 och ställer om samma timer till 50 Hz och 14 bitar.
// Bakgrundsljuset skulle då blinka i 50 Hz och lysa svagare. Ett sätt är
// ledcAttachChannel() med kanal 2 och 3, som delar timer 1 och har samma
// frekvens. Avgörs när filen flyttas till firmware/lo.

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
