// Typsnitt för text på Los skärm. Tabellerna i typsnitt.cpp görs av
// typsnitt/skapa-typsnitt.py och ska inte ändras för hand.
//
// Varje tecken är en liten bitmapp med täckning, fyra bitar per bildpunkt
// (0 = ingen, 15 = helt täckt). Bildpunkterna ligger rad för rad, två per byte,
// den första i de höga bitarna. Bitmappen är beskuren till det tecknet täcker.
#pragma once

#include <stdint.h>

namespace typsnitt {

struct Tecken {
  uint16_t kod;      // Unicode, till exempel 0x00E5 för å
  uint16_t steg;     // hur långt pennan flyttas efter tecknet, i 1/16 bildpunkt
  uint8_t b, h;      // bitmappens bredd och höjd
  int8_t x, y;       // bitmappens övre vänstra hörn, räknat från pennan på baslinjen
  uint32_t start;    // var bitmappen börjar i bild[], i byte
};

struct Kern {        // avstånd mellan två bestämda tecken, till exempel T och a
  uint16_t forsta, andra;
  int16_t steg;      // i 1/16 bildpunkt, minus = närmare
};

struct Typsnitt {
  const char *namn;
  uint8_t storlek;      // bildpunkter per em
  int8_t ovan, under;   // typsnittets höjd över och under baslinjen
  uint8_t radavstand;   // föreslaget avstånd mellan baslinjer
  uint8_t versal;       // höjden på ett H
  uint8_t xhojd;        // höjden på ett x
  uint16_t antalTecken;
  const Tecken *tecken; // sorterade efter kod
  const uint8_t *bild;
  uint16_t antalKern;
  const Kern *kern;     // sorterade efter forsta och sedan andra
  uint32_t flash;       // ungefär hur många byte typsnittet tar i flash
};

struct Kandidat {
  const char *namn;
  const Typsnitt *stor;
  const Typsnitt *liten;
};

extern const Kandidat KANDIDATER[];
extern const int ANTAL_KANDIDATER;

}  // namespace typsnitt
