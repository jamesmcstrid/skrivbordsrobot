// Los läten: korta, mjuka ljud som räknas fram direkt på kortet.
// Förslag, inte beslutat. Samma tabell och samma räknesätt som i
// docs/laten-skiss.html, så att det som hörs i webbläsaren är det kortet spelar.
//
// Ren C++ utan Arduino-kod och utan dynamiskt minne. Allt räknas med heltal,
// så att JavaScript och C++ ger exakt samma prov. Ljudet räknas fram i block:
// anropa fyll() med en buffert i taget och skicka den till högtalaren.

#pragma once
#include <stdint.h>

namespace laten {

constexpr int SAMPLINGSTAKT = 44100;   // prov per sekund, samma som Waveshares exempel
constexpr int MAX_MS = 600;            // inget läte är längre än så
constexpr int MAX_PROV = MAX_MS * SAMPLINGSTAKT / 1000;

int antalLaten();
const char *latetsId(int late);        // till exempel "hoppar"
const char *latetsNamn(int late);      // till exempel "Hoppar till"
int langd(int late);                   // antal prov

int antalKlanger();
const char *klangensId(int klang);     // till exempel "tra"
const char *klangensNamn(int klang);   // till exempel "Trä"

// Ett läte som spelas. Allt som behövs ligger här, inget reserveras.
struct Spelare {
  int8_t late = -1, klang = 0;
  bool klar = true;
  int del = 0;
  int64_t k = 0, n = 0;                 // prov i delen, och delens längd
  int64_t stegN = 0, a = 0, stegA = 0, r = 0, stegR = 0, r0 = 0;
  int64_t styrkaQ = 0, brusQ = 0, volymQ = 0;
  int64_t tonQ[4] = {0, 0, 0, 0};
  int64_t fmI = 0, fmD = 0, fmEnv = 0;
  int64_t slagD = 0, slagEnv = 0;
  int64_t vibQ = 0;
  uint32_t vibSteg = 0, vibFas = 0;
  uint32_t fas = 0;
  uint32_t brusFro = 0;
  int64_t lp1 = 0, lp2 = 0;
  uint32_t klippta = 0;                 // prov som fick klippas. Ska vara 0
  int64_t fq = 0, holje = 0;            // senaste tonhöjd (Hz i Q16) och styrkans hölje (Q16), för kurvor
};

// Börjar ett läte. styrka är 0 till 100 procent.
void starta(Spelare &s, int late, int klang, int styrka);

// Nästa prov. Efter slutet blir det nollor.
int16_t prov(Spelare &s);

// Fyller antal prov. Efter slutet fylls resten med nollor.
// Svarar med hur många av proven som hörde till lätet.
int fyll(Spelare &s, int16_t *ut, int antal);

inline bool spelar(const Spelare &s) { return !s.klar; }

}  // namespace laten
