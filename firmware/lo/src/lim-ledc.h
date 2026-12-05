// Limmet mellan servo-modulen och processorns pulsgenerator (LEDC) på
// skärmkortet, Waveshare ESP32-S3-Touch-LCD-1.46.
//
// Flyttad hit från firmware/rorelse-test/skarmkort 2026-12-05. Där
// kompilerade den för skärmkortet i ett tillfälligt projekt med
// firmware/lo/platformio.ini, servo.* och en kort main.cpp, utan fel och utan
// varningar (-Wall -Wextra). Sedan dess är ledcAttach() bytt mot
// ledcAttachChannel() (se kommentaren om timern i lim-ledc.cpp), och det är
// inte kompilerat. INTE PROVAT PÅ KORTET. main.cpp anropar start() först när
// modulen huvud säger till, efter skyddets start och bakgrundsljuset.
//
// Vridservot sitter på GPIO12 (J9 stift 18), lutservot på GPIO13 (J9 stift 20),
// enligt B13. Pulsen är 50 Hz med 14 bitar (granskningen, del 5), samma steg
// som servo::stegFor räknar fram.
#pragma once

namespace lim {

// Kopplar pulsgeneratorn till båda pinnarna, utan puls. Anropas först när
// huvud säger till (huvud::Ut::kopplaIn): strömmen har stabiliserats, läget är
// avgjort och sensorn har lärt sig upprätt läge (granskningen, Start utan ryck).
// Svarar false om en pinne inte gick att koppla.
bool start();

// Pulsen för en axel (servo::VRID eller servo::LUT) i steg av 16384 per period.
// 0 tar bort pulsen: pinnen ligger låg och servot är släppt.
void puls(int axel, int steg);

}  // namespace lim
