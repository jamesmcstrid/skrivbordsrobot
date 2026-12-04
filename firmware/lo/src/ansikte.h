// Los ansikte: ögon, ögonlock, tårar, svett och mun.
// Utseendet följer skissen docs/ansikte-skiss.html (beslut B30), och sättet
// att styra det följer docs/beteende-skiss.html (förslag F3).
//
// Bygger på ansikte-testets ritkod med fyra tillägg:
//   1. Styrka: formen blandas mellan Vaken och uttrycket.
//   2. Korta reaktioner ovanpå grunduttrycket: hoppa till, kisa nöjt, titta dit.
//   3. Blicken går att styra och läsa utifrån (B10).
//   4. Byte av uttryck med eller utan blinkning.
//
// Filen använder ingen Arduino-kod, så ritningen går att provköra på en dator.
#pragma once

#include <stdint.h>

namespace ansikte {

constexpr int BREDD = 412;
constexpr int HOJD = 412;

// Uttrycken i den ordning de finns i ritkoden.
enum Uttryck {
  VAKEN, NYFIKEN, GLAD, FORVANAD, SKEPTISK, TROTT, GRATER, SVETTAS,
  PRATAR, LYSSNAR, SOVER,
  ANTAL_UTTRYCK
};

// Nollställer ansiktet. fro styr slumpen i blinkningar och blick.
// Klockan börjar på 0.
void start(uint32_t fro);

// Ansiktets klocka. Alla tider t nedan är sekunder i float. Långt från noll
// blir float för grovt: efter ett dygn är steget cirka 8 ms, efter trettio
// dygn 0,25 s, och då står klockan still när en bild på 33 ms läggs till.
// Därför går klockan ett varv var KLOCKVARV sekund. Vid varvet dras KLOCKVARV
// av från klockan och från alla tider ansiktet har sparat. Skillnaderna mellan
// tiderna blir desamma, så rörelserna blir desamma, hur länge Lo än står på.
constexpr float KLOCKVARV = 1024.0f;

// Lägger dt till klockan t och ger den nya tiden. Anropas en gång per bild,
// före steg. Den tid som kommer tillbaka är den som ges till steg, pek,
// hoppaTill och de andra fram till nästa bild.
float framat(float t, float dt);

// Flyttar alla tider ansiktet har sparat d sekunder bakåt. framat gör det
// själv vid varvet. Med ett negativt d flyttas de framåt, till exempel för
// att börja ett prov mitt i ett varv.
void flyttaTiden(float d);

int antal();                 // antal uttryck
const char *namn(int i);     // uttryckets namn
int valt();                  // vilket uttryck som visas

// Byter uttryck vid tiden t. Med blinka döljs bytet i en blinkning, om ingen
// blinkning har börjat de senaste 0,6 sekunderna. Utan blinka glider formen
// över direkt: när Lo hoppar till, somnar eller vaknar.
void valj(int i, float t, bool blinka = true);

// Hur starkt uttrycket visas, 0 till 1. Formen blandas mellan Vaken och
// uttrycket. Rytmen (blickens hopp, blinkningar, andning) följer uttrycket
// från 0,5, annars Vakens rytm. Trött nickar till först över 0,6.
void sattStyrka(float s);
float styrka();

// Tårar och svett slås på och av utifrån. Droppar som redan finns rinner klart.
void tarar(bool pa);
void svett(bool pa);

// Korta reaktioner ovanpå grunduttrycket.
// Hoppa till: Förvånads form fullt i langd sekunder, ingen blinkning, och en
// pågående blinkning avbryts.
void hoppaTill(float t, float langd);
bool hoppar(float t);
// Kisa nöjt: undre locket i båge, in på 0,2 s, kvar till 1,0 s, ut på 0,5 s.
void kisaNojt(float t);
// Titta dit: blicken går mot (x, y) på tid sekunder och blir kvar i minst vila
// sekunder innan den hoppar av sig själv igen.
void tittaDit(float t, float x, float y, float tid, float vila);
// Tar bort pågående reaktioner och droppar. Används när allt börjar om.
void lugna();

// Blicken. Enheten är bildpunkter på skärmen räknat från ögonens viloläge:
// x från -24 till 24 (plus är skärmens högra sida), y från -15 till 15 (plus
// är nedåt). Med ett mål utifrån går blicken dit och hoppar inte av sig
// själv. Utan mål hoppar den som förut. Ett finger på skärmen går före målet.
void blickMal(bool pa, float x, float y);
void blickNu(float *x, float *y);        // var blicken är just nu
void blickensMal(float *x, float *y);    // vart blicken är på väg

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
