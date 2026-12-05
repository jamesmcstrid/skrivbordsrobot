// Limmet mot LEDC på skärmkortet. Se lim-ledc.h.
//
// Skrivet för Arduino-ESP32 3.1.1 (pioarduino 53.03.11), samma som resten av
// firmware/lo. INTE KOMPILERAT sedan bytet till ledcAttachChannel och inte
// provat på kortet, se lim-ledc.h. Två funktioner används:
//   ledcAttachChannel(pinne, frekvens, bitar, kanal)  kopplar pinnen till kanalen.
//                                     Ur esp32-hal-ledc.h i 3.1.1, används inte
//                                     någon annanstans i repot
//   ledcWrite(pinne, steg)            pulsens längd i steg. 0 är ingen puls. Finns
//                                     i Waveshares src/waveshare/Display_SPD2010.cpp
// ESP32-S3 har högst 14 bitar i LEDC, och det är det som används.
// Bakgrundsljuset (Display_SPD2010.cpp) har en egen kanal med annan frekvens,
// kopplad med ledcAttach().
//
// Timern, avgjort 2026-12-05 mot esp32-hal-ledc.c i 3.1.1: ledcAttach() tar
// lägsta lediga kanal, och kanal n använder timer (n / 2) % 4, så kanal 0 och 1
// delar timer. Med ledcAttach() här skulle vridservot kunna hamna på kanal 1
// bredvid bakgrundsljuset på kanal 0 (20 kHz, 10 bitar) och ställa om timern
// till 50 Hz och 14 bitar, så att skärmen blinkar. Därför kopplas servona med
// ledcAttachChannel() till kanal 2 och 3. De delar timer 1, och båda vill ha
// 50 Hz och 14 bitar. Bakgrundsljuset får då kanal 0 eller 1 och timer 0 för
// sig själv, oavsett vilket som startas först. Inte provat på kortet.

#include "lim-ledc.h"

#include <Arduino.h>

#include "servo.h"

namespace lim {

namespace {

const int PINNE[2] = {12, 13};     // servo::VRID och servo::LUT (B13)
const uint32_t FREKVENS = 50;      // Hz: 20 000 mikrosekunder, som i servo::K.periodUs
const uint8_t BITAR = 14;          // 16384 steg, som i servo::K.stegPerPeriod
const uint8_t KANAL[2] = {2, 3};   // delar timer 1, skild från bakgrundsljusets timer 0
bool kopplad[2] = {false, false};
int senast[2] = {-1, -1};

}  // namespace

bool start() {
  bool ok = true;
  for (int i = 0; i < 2; ++i) {
    kopplad[i] = ledcAttachChannel(PINNE[i], FREKVENS, BITAR, KANAL[i]);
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
