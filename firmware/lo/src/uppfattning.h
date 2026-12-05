// uppfattning: sinnena kopplade till beteendet.
//
// Här möts pekytan, rörelsesensorn, sinnen och kopplingen. main.cpp läser
// pekytan och sensorn och lämnar råvärdena hit med tiden i mikrosekunder.
// Varje bild går händelserna från sinnen vidare till beteendet, och fingret
// till blicken.
//
// Ingen Arduino-kod, så kedjan från råvärden till uttryck går att provköra på
// en dator (test/kedja-prov.cpp och test/takt-prov.cpp).
//
// Två regler:
// - Sensorn läses när dags() säger det, också mellan banden när bilden
//   ritas. sensor() ändrar bara sinnens tillstånd, aldrig ansiktet.
// - bild() anropas en gång per bild, före koppling::bild och aldrig mitt i
//   ritningen. Först då når händelserna beteendet och ansiktet.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "beteende.h"
#include "sensorlasning.h"
#include "sinnen.h"

namespace uppfattning {

// Börjar om. sensorFinns säger om rörelsesensorn svarade vid start.
// Utan sensor känner Lo bara pekytan.
void start(uint32_t nuUs, bool sensorFinns);

// Finns sensorn, och svarar den fortfarande?
bool sensorFinns();

// Ska sensorn läsas nu? Fråga ofta. Svarar false när sensorn saknas.
bool dags(uint32_t nuUs);

// Ser läsningen halvläst ut? Då ska sensorn läsas en gång till direkt, och
// båda läsningarna lämnas till sensor(). Se sensorlasning.h.
bool behoverOmlasning(const int16_t ra[6]);

// En lyckad läsning som började vid nuUs. ra är sensorns sex tal (ax, ay, az,
// gx, gy, gz), igen en ny läsning direkt efter eller nullptr. Halvlästa
// värden lagas, talen skalas och går till sinnen. servonRor är flaggan i
// B15: knuff och lyft läses inte medan den är satt.
void sensor(int16_t ra[6], const int16_t *igen, uint32_t nuUs, bool servonRor);

// En misslyckad läsning. Svarar true en gång: när sensorn räknas som borta.
bool sensorFel();

// Pekytan lästes vid nuUs: fingret nere eller inte, och var.
void pek(bool nere, float x, float y, uint32_t nuUs);

// En gång per bild, före koppling::bild. t är ansiktets klocka. Händelserna
// i sinnens kö går till beteendet, och fingret till blicken. Svarar hur
// många händelser som gick vidare.
int bild(float t);

// Händelsen i beteendet som svarar mot händelsen från sinnen.
beteende::Handelse tillBeteende(sinnen::Handelse h);

// Sant medan bild() lämnar en händelse från sinnen till beteendet. Då vet
// den som lyssnar på kopplingen att händelsen inte kom från en tangent.
bool franSinnen();

// Sinnens klocka i millisekunder. Räknas fram ur mikrosekunderna, så den
// slår inte runt när micros() gör det efter 71 minuter.
uint32_t ms();

// För loggen.
sinnen::Lage lage();
sinnen::Finger finger();
sensorlasning::Prov senasteProv();
const sensorlasning::Matning &matning();
void nollaMatning();
bool senasteSkur(sinnen::Skur *s);
bool senasteBeroring(sinnen::Beroring *b);
void sattUpprattNu();

// Loggrader utan radslut, med decimalkomma. Svarar längden.
int loggrad(char *buf, size_t n);                                  // sensorns värden och sinnens läge
int matningsrad(char *buf, size_t n, uint32_t tidUs);              // hur läsningen gått under tidUs
int skurrad(char *buf, size_t n, const sinnen::Skur &s);           // varför en stöt blev knuff eller inte
int beroringsrad(char *buf, size_t n, const sinnen::Beroring &b);  // varför en beröring blev peta, klapp eller inget

}  // namespace uppfattning
