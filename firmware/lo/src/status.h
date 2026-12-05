// status: statusringen och en kort text ovanpå ansiktet (B7, B18, B33).
//
// Ringens färg är ett val som main.cpp gör, med valj() eller direkt med
// satt(). Varje färg har en text på två rader under ögonen, eftersom färg
// aldrig ska bära information ensam. I vanligt läge är ringen av, och
// ansiktets egen ring (uttrycket Lyssnar) syns som förut.
//
// Modulen ritar ovanpå ansiktets rader och slår ihop ansiktets och sina egna
// ändrade rader, så att varje rad ritas en gång per bild. Den ändrar inget i
// ansikte.h eller ansikte.cpp och använder bara deras öppna funktioner
// (nastaBand och ritaRader). Ringen kan flyttas in i ansiktet senare.
//
// Texten ritas med text.h och typsnitt.h, som är oförändrade kopior från
// firmware/text-test. Typsnittet är inte valt än, se TYPSNITT nedan.
//
// Ren C++ utan Arduino-kod och utan dynamiskt minne. Provas i
// test/status-prov.cpp.

#pragma once

#include <stdint.h>

#include "typsnitt.h"

namespace status {

constexpr int BREDD = 412;
constexpr int HOJD = 412;
constexpr int FULL = 1024;   // fylld = FULL betyder hela ringen

// Vilket av typsnitten i typsnitt::KANDIDATER som används: 0 Inter,
// 1 Nunito, 2 Atkinson Hyperlegible Next. Valet är ett öppet beslut (B31).
constexpr int TYPSNITT = 0;

// Textens baslinjer, samma som säkert läge i firmware/text-test. Ögonen
// slutade på rad 242 där (text-test, README).
constexpr int BASLINJE_RUBRIK = 306;
constexpr int BASLINJE_RAD2 = 344;

// Ringens val.
enum Ring : uint8_t {
  AV = 0,     // vanligt läge: ingen statusring och ingen text
  SAKERT,     // gul: säkert läge, servona är av
  VANTAR,     // grön, fylls medurs: ny version via nätet som väntar på intyg
  TAR_EMOT,   // ljus grågrön, fylls medurs: en uppdatering tas emot
  BACKAR,     // röd: versionen har gett upp och backar till den förra
  ANTAL_RINGAR
};

const char *namn(Ring r);
uint16_t farg(Ring r);         // den fyllda delen, RGB565, ur paletten DR10 (B24)
uint16_t matt(Ring r);         // resten av ringen när den inte är full
const char *rubrik(Ring r);    // rad ett, stor storlek. Tom när ringen är av
const char *rad2(Ring r);      // rad två, liten storlek. Tom när ringen är av

// Det som avgör ringen.
struct Lage {
  bool sakert = false;    // skydd: säkert läge
  bool vantar = false;    // intyg: ny version som väntar på intyg
  bool backar = false;    // intyg: versionen har gett upp
  bool tarEmot = false;   // nat: en uppdatering tas emot just nu
};

// Ordningen: tar emot, backar, säkert läge, väntar, av. Samma som ringen i
// firmware/skydd-test.
Ring valj(const Lage &l);

// klart av totalt som fyllnad, 0 till FULL. totalt 0 ger 0.
uint16_t andel(uint32_t klart, uint32_t totalt);

// Ringen av, ingen text och alla rader att rita. kandidat: se TYPSNITT.
void start(int kandidat = TYPSNITT);

// Byter ring, fyllnad och text. Bara de rader som ändras märks. En ny ring
// märker hela ringen. En ny fyllnad märker bara bågen som ändrats.
void satt(Ring r, uint16_t fylld = FULL);
Ring ring();
uint16_t fylld();

// Hur bred en rad får vara, mitt på skärmen, för att rymmas innanför
// text::TEXT_RADIE, räknat på typsnittets hela höjd (ovan och under). Rad
// två har 216 till 227 punkter, beroende på typsnittet.
float plats(const typsnitt::Typsnitt &ts, int baslinje);
// Texten för r ryms på sina två rader med typsnittet kandidat.
bool ryms(Ring r, int kandidat);

// En gång per bild, efter ansikte::steg (koppling::bild): hämtar ansiktets
// ändrade rader och statusens egna.
void samla();

// Nästa sammanhängande band av rader att rita, högst maxRader. Svarar false
// när inget återstår.
bool nastaBand(int maxRader, int *y0, int *rader);

// Ritar raderna y0 till y0 + rader - 1 i buf, BREDD punkter per rad:
// ansiktet, ringen och sist texten. Varje rad ritas från noll.
void ritaRader(int y0, int rader, uint16_t *buf);

// Bara ringen och texten, ovanpå det som redan finns i buf.
void ritaOvanpa(int y0, int rader, uint16_t *buf);

}  // namespace status
