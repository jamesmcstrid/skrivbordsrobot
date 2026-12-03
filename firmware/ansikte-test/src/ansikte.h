// Los ansikte för animeringstestet: ögon, ögonlock, tårar, svett och mun.
// Utseendet följer skissen docs/ansikte-skiss.html (beslut B30).
//
// Filen använder ingen Arduino-kod, så ritningen går att provköra på en dator.
#pragma once

#include <stdint.h>

namespace ansikte {

constexpr int BREDD = 412;
constexpr int HOJD = 412;

// Nollställer ansiktet. fro styr slumpen i blinkningar och blick.
void start(uint32_t fro);

int antal();                 // antal uttryck
const char *namn(int i);     // uttryckets namn
int valt();                  // vilket uttryck som visas
void valj(int i, float t);   // byter uttryck vid tiden t, under en blinkning

// Finger på skärmen. x och y är skärmens koordinater, 0 till 411.
void pek(bool nere, float x, float y, float t);

// Räknar fram bilden vid tiden t (sekunder). dt är tiden sedan förra bilden.
// Efteråt går det att fråga vilka rader som ändrats och rita dem.
void steg(float t, float dt);

// Markerar hela bilden som ändrad. Används före första bilden.
void allaRader();

// Antal rader som ändrats sedan förra bilden.
int andradeRader();

// Ger nästa sammanhängande bit av ändrade rader, högst maxRader åt gången.
// Svarar false när alla bitar är hämtade.
bool nastaBand(int maxRader, int *y0, int *rader);

// Ritar raderna y0 till y0 + rader - 1 i buf, BREDD bildpunkter per rad,
// RGB565. Varje rad ritas från noll, så buf behöver inte vara tömd.
void ritaRader(int y0, int rader, uint16_t *buf);

}  // namespace ansikte
