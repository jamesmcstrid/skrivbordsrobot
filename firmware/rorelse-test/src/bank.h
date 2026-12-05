// bank: bänkprogrammets kommandon och logg, utan Arduino-kod.
//
// main.cpp läser rader från seriell monitor och ger dem till rad(), anropar
// steg() 50 gånger per sekund och skickar puls() till servot med limfilen.
// Allt annat sker här, så att programmet går att provköra på en dator
// (test/bank-prov.cpp).
//
// På bänken sitter ett servo i taget (docs/testbank.html). V och L väljer
// vilken axel servot på G18 spelar: vridningens eller lutningens mittläge,
// gränser och fart. Den andra axeln räknas som vanligt men skickas inte.
#pragma once

#include "servo.h"

namespace bank {

typedef void (*Skriv)(const char *rad);

// Nollställer servo, rorelse och bänken och skriver hjälpen. Servot får ingen
// puls förrän ett kommando ger det.
void start(Skriv skriv);

// Ett kommando, en rad utan radslut. Se hjalp() i bank.cpp.
void rad(const char *text);

// Ett steg i tiden, dt sekunder. Anropas 50 gånger per sekund.
void steg(servo::Tal dt);

int vald();    // servo::VRID eller servo::LUT
int puls();    // pulsen till servot på bänken i steg av 16384 per period. 0 är ingen puls

}  // namespace bank
