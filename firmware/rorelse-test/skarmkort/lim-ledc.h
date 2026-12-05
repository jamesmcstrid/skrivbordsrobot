// Limmet mellan servo-modulen och processorns pulsgenerator (LEDC) på
// skärmkortet, Waveshare ESP32-S3-Touch-LCD-1.46.
//
// KOMPILERAT 2026-12-05, INTE PROVAT. Filen används inte av bänkprogrammet och
// ligger utanför src/ så att PlatformIO inte bygger den här. Den kompilerade
// för skärmkortet i ett tillfälligt projekt med firmware/lo/platformio.ini,
// servo.* och en kort main.cpp, utan fel och utan varningar (-Wall -Wextra).
// Den är skriven för att flyttas till firmware/lo/ när servona kopplas till
// skärmkortet i etapp 3 (B17), och ska provas på kortet då. Se den öppna
// frågan om timern i lim-ledc.cpp.
//
// Vridservot sitter på GPIO12 (J9 stift 18), lutservot på GPIO13 (J9 stift 20),
// enligt B13. Pulsen är 50 Hz med 14 bitar (granskningen, del 5), samma steg
// som servo::stegFor räknar fram.
#pragma once

namespace lim {

// Kopplar pulsgeneratorn till båda pinnarna, utan puls. Anropas först när
// strömmen har stabiliserats och lutningen är läst (granskningen, Start utan ryck).
// Svarar false om en pinne inte gick att koppla.
bool start();

// Pulsen för en axel (servo::VRID eller servo::LUT) i steg av 16384 per period.
// 0 tar bort pulsen: pinnen ligger låg och servot är släppt.
void puls(int axel, int steg);

}  // namespace lim
