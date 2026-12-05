// ring: en statusring längs skärmens kant och en prick, utan text.
//
// Ringens färg visar läget. En del av ringen kan vara matt, så att ringen
// fylls medurs från toppen medan en uppdatering tas emot. Pricken sitter uppe
// eller nere och blinkar så länge huvudslingan går.
//
// Ren C++ utan Arduino-kod. Ritar hela rader till en buffert, som ansiktet i
// firmware/lo, och bara de rader som ändrats. Provas i test/ring-prov.cpp.

#pragma once

#include <stdint.h>

namespace ring {

constexpr int BREDD = 412;
constexpr int HOJD = 412;

// Mått i bildpunkter från skärmens mitt.
constexpr int YTTRE = 203;          // ringens ytterkant
constexpr int INRE = 185;           // ringens innerkant
constexpr int PRICK_AVSTAND = 150;  // prickens mitt, rakt upp eller rakt ner
constexpr int PRICK_RADIE = 9;

constexpr int FULL = 1024;          // fylld = FULL betyder hela ringen

constexpr uint16_t rgb(int r, int g, int b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3));
}

constexpr uint16_t SVART = 0x0000;

struct Bild {
  uint16_t farg = SVART;    // den fyllda delen av ringen, RGB565
  uint16_t matt = SVART;    // resten av ringen
  uint16_t fylld = FULL;    // 0 till FULL: så stor del av ringen som är fylld, medurs från toppen
  uint16_t prick = SVART;   // prickens färg. Svart när den är släckt
  uint8_t nere = 0;         // 0: pricken sitter uppe, 1: nere
};

// Börjar om: svart bild, och alla rader ska ritas.
void start();

// Ny bild. Bara de rader som ändras märks för omritning.
void satt(const Bild &b);

// Nästa band av rader som ska ritas, högst maxRader. Svarar false när inget
// återstår.
bool nastaBand(int maxRader, int *y0, int *rader);

// Ritar raderna y0 till y0 + rader - 1 till buf, BREDD punkter per rad.
void ritaRader(int y0, int rader, uint16_t *buf);

}  // namespace ring
