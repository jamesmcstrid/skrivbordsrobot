// Limmet mot ESP32Servo 3.0.6. Se lim-esp32servo.h.
//
// Funktionerna är samma som i firmware/servo-test (setPeriodHertz, attach)
// och de som står i bibliotekets ESP32Servo.h för version 3.0.6:
//   setTimerWidth(int)  timerns upplösning i bitar. Gäller först när servot
//                       är kopplat: attach() sätter tillbaka 10 bitar.
//   writeTicks(int)     pulsen i timerns steg, begränsad till min och max
//   release()           skriver 0 till pulsgeneratorn: ingen puls, pinnen kvar
// attach() och setTimerWidth() skickar ingen puls själva.

#include "lim-esp32servo.h"

#include <ESP32Servo.h>

namespace lim {

namespace {

Servo servot;
int senast = -1;   // senast skickade steg, så att samma värde inte skrivs varje gång

}  // namespace

void start(int pinne) {
  servot.setPeriodHertz(50);           // 20 000 mikrosekunder, som i servo-modulen
  servot.attach(pinne, 500, 2400);     // samma gränser som servotestet och servo::K.pulsMin och pulsMax
  servot.setTimerWidth(14);            // 16384 steg per period, efter attach
  servot.release();
  senast = 0;
}

void puls(int steg) {
  if (steg == senast) return;
  senast = steg;
  if (steg <= 0)
    servot.release();
  else
    servot.writeTicks(steg);
}

}  // namespace lim
