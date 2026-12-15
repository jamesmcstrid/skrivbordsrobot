// dygn-kort: klockan på kortet (B41). Arduino-kod.
//
// Klockan hämtas från nätet med SNTP, som ingår i ramverket. Hämtningen
// startas första gången Wi-Fi är uppe och sköter sig sedan själv. Utan nät
// ställs klockan aldrig, och då är det alltid dag för Lo (dygn.h).
//
// Kortet har en egen klockkrets (docs/bom.md nämner RTC-avbrott på GPIO9), men
// den läses inte här. Efter en omstart är klockan därför inte ställd förrän
// nätet har svarat. Att läsa klockkretsen är ett öppet beslut.
//
// Tidszonen och servrarna står här. Lo skickar en fråga om tiden till
// servrarna ungefär en gång i timmen. Det är den enda trafik Lo själv
// startar ut från ditt nät.
//
// Inte provat på kortet.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace dygnkort {

// Svensk tid med sommartid, skriven som POSIX vill ha den: normaltid CET en
// timme före UTC, sommartid CEST från sista söndagen i mars klockan 02 till
// sista söndagen i oktober klockan 03.
constexpr const char *TIDSZON = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr const char *SERVER_1 = "pool.ntp.org";
constexpr const char *SERVER_2 = "time.cloudflare.com";

// Varje bild. uppe: Wi-Fi är anslutet. Startar hämtningen av tiden första
// gången nätet är uppe. Svarar true den gången.
bool tick(bool uppe);

// Klockan nu: sekunder sedan midnatt i lokal tid, och dagens nummer (år
// gånger 1000 plus dagen på året, till exempel 2026348). Svarar false, och
// ger -1 och 0, tills klockan är ställd.
bool nu(float *sekunder, uint32_t *dag);

// Klockan som text för monitorn: "2026-12-14 14.32.05", eller "inte ställd".
void text(char *buf, size_t n);

}  // namespace dygnkort
