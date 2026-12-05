// Limmet mellan servo-modulen och biblioteket ESP32Servo, för testbänken med
// ESP32 WROOM-32 (docs/testbank.html, firmware/servo-test).
//
// Pulsen kommer från servo-modulen i steg av 16384 per period vid 50 Hz
// (14 bitar, 1,22 mikrosekunder per steg). Biblioteket ställs på samma
// upplösning, så att stegen skickas som de är, utan avrundning till
// mikrosekunder.
#pragma once

namespace lim {

// Kopplar servot på pinnen. Ingen puls skickas förrän puls() får ett steg.
void start(int pinne);

// Pulsen i steg av 16384 per period. 0 tar bort pulsen (servot släpps).
void puls(int steg);

}  // namespace lim
