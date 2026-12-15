// bud-kort: uttaget där buden kommer in på kortet (B40). Arduino-kod.
//
// Ett UDP-uttag på bud::PORT. Det öppnas första gången Wi-Fi är uppe, stängs
// när nätet försvinner och öppnas igen när det kommer tillbaka. Tolkningen,
// dubbletterna och spärren ligger i bud.h, utan Arduino-kod, och kopplingen
// till beteendet i liv.h.
//
// Inte provat på kortet.
#pragma once

#include <stdint.h>

namespace budkort {

// Anropas varje bild tills den svarar 0. uppe: Wi-Fi är anslutet
// (nat::wifi() == nat::Wifi::uppe). Hämtar nästa datagram till data, högst
// storlek byte, och svarar längden. Ett längre datagram kapas, och svarar
// storlek. Ge därför en buffert som är större än bud::LANGST, så att ett
// kapat datagram aldrig ser ut som ett bud. Svarar 0 när inget väntar.
int las(bool uppe, uint8_t *data, int storlek);

bool lyssnar();        // uttaget är öppet
bool oppnadesNu();     // sant en gång, efter att uttaget har öppnats
bool misslyckades();   // sant en gång, efter att uttaget inte gick att öppna

}  // namespace budkort
