// nat: Wi-Fi, uppdatering via nätet och vägen tillbaka (B18, granskningen
// del 5: Uppdatering och vägen tillbaka). Arduino-kod.
//
// Uppgifterna kommer ur hemligt.ini genom verktyg/hemligt.py, som skriver dem
// till hemligt-uppgifter.h under .pio. Finns inte filen står Wi-Fi av.
//
// Vägen tillbaka bygger på startprogrammets rollback (se README.md, Vägen
// tillbaka). En version som kommit via nätet startar som "väntar på intyg".
// Beslutet om när den fungerar fattas i intyg.h, utan Arduino-kod. Här görs
// bara anropen till startprogrammet.
//
// Uppdateringen tar emot data inne i tick() och håller huvudslingan i upp
// till en halv minut. Under tiden anropas vidFramsteg, som ska mata
// vakthunden och får rita.
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen är en kopia
// därifrån med samma kod. Ändra i firmware/lo och kopiera hit.

#pragma once

#include <stdint.h>
#include "intyg.h"

namespace nat {

enum class Wifi : uint8_t {
  av = 0,     // ingen hemligt.ini, eller wifi_namn tomt
  ansluter,   // väntar på nätet
  uppe,       // ansluten och har adress
};

const char *namn(Wifi w);

// klart och totalt i byte. totalt är 0 i det första anropet om storleken inte är känd.
typedef void (*Framsteg)(uint32_t klart, uint32_t totalt);

// Anmälan av en avsiktlig omstart (skydd::Skydd::anmalOmstart) och ångern
// när omstarten inte blev av. nat anropar anmälan direkt före varje omstart
// det gör själv: efter en lyckad uppdatering och när versionen backar.
typedef bool (*Anmal)();
typedef void (*Angra)();

// En gång, efter att skydd har startat. Läser startprogrammets läge för den
// här versionen och startar Wi-Fi om uppgifterna finns.
void start(uint32_t nuMs, Framsteg vidFramsteg, Anmal anmal, Angra angra);

// Varje varv i huvudslingan.
void tick(uint32_t nuMs);

Wifi wifi();
bool uppdateringLyssnar();          // Wi-Fi uppe och uppdatering via nätet igång
bool uppdaterar();                  // en uppdatering tas emot just nu
intyg::Lage intygLage();
uint32_t intygGatt(uint32_t nuMs);  // tiden sedan start, för ringen
bool forraBackades();               // startprogrammet har backat en version som inte intygades

// Skriver Wi-Fi-läget och versionens läge i seriell monitor. Aldrig lösenord.
void skrivLage(uint32_t nuMs);

}  // namespace nat
