// intyg: när räknas en ny version som fungerande? (B18, granskningen del 5:
// Uppdatering och vägen tillbaka.)
//
// En version som kommit via nätet startar som "ny". Den måste själv intyga att
// den fungerar: nätet uppe och en minut utan omstart. Startar kortet om innan
// dess väljer startprogrammet den gamla versionen. Kommer nätet aldrig upp ger
// versionen upp efter tre minuter och begär själv den gamla tillbaka. Annars
// satt Lo fast med en version som inte går att uppdatera. Tre minuter är
// bekräftat av Dennis 2026-12-05.
//
// Ren C++ utan Arduino-kod. Här finns bara beslutet. Anropen till
// startprogrammet görs i nat.cpp. Provas i test/intyg-prov.cpp.
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen är en kopia
// därifrån med samma kod. Ändra i firmware/lo och kopiera hit.

#pragma once

#include <stdint.h>

namespace intyg {

struct Installningar {
  uint32_t minstMs = 60000;     // så länge ska versionen ha gått utan omstart (granskningen: en minut)
  uint32_t senastMs = 180000;   // är nätet inte uppe då backar versionen själv (bekräftat av Dennis 2026-12-05)
};

enum class Lage : uint8_t {
  behovsInte = 0,   // versionen är redan intygad, eller flashad via USB
  vantar,           // ny version som inte är intygad än
  intygad,          // intyget gavs under den här starten
  backar,           // versionen har gett upp och begärt den gamla tillbaka
};

const char *namn(Lage l);

enum class Beslut : uint8_t {
  inget = 0,
  intyga,   // säg till startprogrammet att versionen fungerar
  backa,    // säg till startprogrammet att ta den gamla versionen, och starta om
};

class Intyg {
 public:
  explicit Intyg(const Installningar &s = Installningar());

  // En gång per start. nyVersion: startprogrammet säger att den här versionen
  // väntar på intyg.
  void start(bool nyVersion, uint32_t nuMs);

  // Varje varv. natUppe: Wi-Fi är anslutet och uppdateringen via nätet lyssnar.
  // Svarar intyga eller backa högst en gång per start.
  Beslut tick(uint32_t nuMs, bool natUppe);

  Lage lage() const { return lage_; }
  // Tiden sedan start(), i millisekunder.
  uint32_t gatt(uint32_t nuMs) const { return static_cast<uint32_t>(nuMs - startMs_); }
  const Installningar &installningar() const { return s_; }

 private:
  Installningar s_;
  Lage lage_ = Lage::behovsInte;
  uint32_t startMs_ = 0;
};

}  // namespace intyg
