// Skärmarna i texttestet: säkert läge, räknarna och en tavla med alla tecken.
// Byggs med text::Skylt. Ingen Arduino-kod, så de går att provköra på en dator.
//
// Texterna och platserna är exempel för att pröva typsnitten. Vad säkert läge
// faktiskt ska säga bestäms när modulen skydd skrivs i firmware/lo.
#pragma once

#include <stdint.h>

#include "text.h"
#include "typsnitt.h"

namespace skarmar {

enum Skarm { SAKERT_LAGE, RAKNARE, TECKENTAVLA, ANTAL_SKARMAR };

// Färger ur DR10, samma som skalet och statusringen.
constexpr uint16_t LJUS = text::rgb(0xD3, 0xD8, 0xD2);    // ögonens och skalets ljusa grågröna
constexpr uint16_t DAMPAD = text::rgb(0x89, 0x8C, 0x89);  // samma grågröna, svagare, för etiketter
constexpr uint16_t GUL = text::rgb(0xF1, 0xB7, 0x3A);     // statusgul, säkert läge

// Räknarna för omstarter, en per orsak (granskning-v1.md, del 5, Skydd).
struct Raknare {
  uint32_t stromfall, vakthund, krasch, vanlig;
};

const char *namn(int skarm);
bool medAnsikte(int skarm);   // säkert läge ritar ansiktet under texten

// Bygger skärmens text i s. Tar bort det som fanns.
void bygg(text::Skylt &s, int skarm, const typsnitt::Kandidat &k, const Raknare &r);

// Byter bara talen på räknarskärmen. Bara de rader som ändras blir ändrade.
void visaRaknare(text::Skylt &s, const Raknare &r);

// Ritar raderna y0 till y0 + rader - 1 i buf: först botten (ansiktet och den gula
// ringen i säkert läge, annars svart) och sedan texten. Varje rad ritas från noll.
// I säkert läge ska ansikte::steg ha körts först.
void ritaRader(const text::Skylt &s, int skarm, int y0, int rader, uint16_t *buf);

}  // namespace skarmar
