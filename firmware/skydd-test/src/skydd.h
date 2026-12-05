// skydd: räknare för omstarter, säkert läge och vakthund (B18, granskningen del 5).
//
// Ren C++ utan Arduino-kod och utan dynamiskt minne. Lagringen och vakthunden
// kommer utifrån som gränssnitt, och klockan som tiden i millisekunder i varje
// anrop. Då går modulen att provköra på en dator (test/skydd-prov.cpp).
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen är en kopia
// därifrån med samma kod. Ändra i firmware/lo och kopiera hit.
//
// Reglerna:
//
// 1. Varje start räknas en gång, på orsaken till att kortet startade.
// 2. Onormala orsaker är strömfall, vakthund, krasch, oanmäld omstart från
//    programmet och annat. Vanliga är ström på, anmäld omstart från
//    programmet och omstart via USB.
// 2b. En omstart från programmet räknas bara som vanlig om programmet anmälde
//    den i förväg med anmalOmstart(). Annars kan en felväg i vår egen kod som
//    slutar i en omstart gå runt utan att säkert läge slår till. Anmälan
//    sparas i samma post som räknarna, läses och raderas vid varje start,
//    vilken orsaken än är. Beslutat 2026-12-05.
// 3. Raden är antalet onormala omstarter i följd. En onormal start ökar den
//    med ett. Den nollställs av
//      - en vanlig start (laddaren ur och i, anmäld omstart efter
//        uppdatering, flashning via USB),
//      - en minut utan omstart i vanligt läge,
//      - nollstall().
// 4. Säkert läge: raden är minst tre när kortet startar. Läget bestäms en gång
//    per start och ändras inte under drift.
// 5. I säkert läge nollställer tiden inte raden. En krasch i säkert läge ger
//    säkert läge igen. Lo kommer ur säkert läge genom en vanlig start, eller
//    genom nollstall() följt av en omstart.
//
// Raden ökar alltså bara till tre om omstart två och tre kom inom en minut
// efter start. Det är granskningens "tre onormala omstarter inom en minut
// efter start".
//
// Lagringen har två platser. Varje sparning skrivs som en post med löpnummer
// och kontrollsumma till den plats som inte har den nyaste posten. Försvinner
// strömmen mitt i en skrivning finns den förra posten kvar på den andra
// platsen. En start skriver en post, och en till efter en minut om raden
// inte redan är noll. En anmälan skriver en post.

#pragma once

#include <stdint.h>

namespace skydd {

constexpr uint32_t VAKTHUND_MS = 5000;   // så länge får huvudslingan hänga (granskningen: 5 sekunder)

// Varför kortet startade. Limfilen översätter processorns egna orsaker hit.
enum class Orsak : uint8_t {
  stromPa = 0,   // strömmen kom tillbaka: laddaren sattes i. Vanlig
  program,       // anmäld omstart från programmet: efter en uppdatering, en backning eller ett kommando. Vanlig
  usb,           // datorn startade om kortet via USB: flashning eller monitorn. Vanlig
  stromfall,     // spänningen sjönk för lågt medan kortet gick (brownout). Onormal
  vakthund,      // huvudslingan eller något annat hängde sig. Onormal
  krasch,        // programmet kraschade. Onormal
  annat,         // en orsak som inte ska förekomma. Onormal
  oanmald,       // omstart från programmet som inte anmäldes i förväg. Onormal
};
constexpr int ANTAL_ORSAKER = 8;

const char *namn(Orsak o);
bool onormal(Orsak o);

// ESP-IDF:s orsak (esp_reset_reason(), typen esp_reset_reason_t i
// esp_system.h, ESP-IDF 5.3.2) översatt till Orsak. Talen står här så att
// översättningen går att prova på datorn. skydd-kort.cpp kontrollerar vid
// bygget att de stämmer med ESP-IDF.
//
//   0 UNKNOWN     annat        8 DEEPSLEEP   program (används inte)
//   1 POWERON     stromPa      9 BROWNOUT    stromfall
//   2 EXT         stromPa     10 SDIO        annat
//   3 SW          program *   11 USB         usb
//   4 PANIC       krasch      12 JTAG        usb
//   5 INT_WDT     vakthund    13 EFUSE       annat
//   6 TASK_WDT    vakthund    14 PWR_GLITCH  stromfall
//   7 WDT         vakthund    15 CPU_LOCKUP  krasch
//
// * program blir oanmald i Skydd::start() om ingen anmälan fanns.
//
// På ESP32-S3 ger både laddaren i och knappen RST (stiftet CHIP_PU) POWERON
// (reset_reason.c för esp32s3 i ESP-IDF 5.3.2: RESET_REASON_CHIP_POWER_ON).
// Datorns omstart via kortets egen USB ger USB (RESET_REASON_CORE_USB_UART
// och CORE_USB_JTAG).
Orsak orsakUrKod(int espKod);

enum class Lage : uint8_t {
  vanligt = 0,
  sakert,        // inga servon. Wi-Fi och uppdatering går som vanligt
};

const char *namn(Lage l);

struct Installningar {
  uint8_t grans = 3;                   // så många onormala omstarter i rad ger säkert läge
  uint32_t minutMs = 60000;            // så länge utan omstart nollställer raden
  uint32_t vakthundMs = VAKTHUND_MS;
};

constexpr int POST_LANGD = 48;   // byte per sparad post
constexpr int PLATSER = 2;

// Två platser som var och en rymmer en post. En skrivning får lämna platsen
// halvskriven om strömmen försvinner. Den andra platsen får inte påverkas.
class Lagring {
 public:
  virtual ~Lagring() = default;
  // Läser plats 0 eller 1 till data, högst storlek byte. Svarar antalet lästa
  // byte, 0 om platsen är tom eller inte går att läsa.
  virtual int las(int plats, uint8_t *data, int storlek) = 0;
  // Skriver langd byte till plats 0 eller 1. Svarar false om det inte gick.
  virtual bool skriv(int plats, const uint8_t *data, int langd) = 0;
};

// En timer som startar om kortet om mata() uteblir längre än tiden.
class Vakthund {
 public:
  virtual ~Vakthund() = default;
  virtual bool starta(uint32_t tidMs) = 0;
  virtual void mata() = 0;
};

// Det som sparas.
struct Rakning {
  uint32_t perOrsak[ANTAL_ORSAKER];   // antal starter per orsak
  uint8_t rad;                        // onormala omstarter i följd
  uint8_t anmald;                     // 1: programmet har anmält att det startar om
};

class Skydd {
 public:
  Skydd(Lagring &lagring, Vakthund &vakthund, const Installningar &s = Installningar());

  // En gång per start, när strömmen har hunnit stabiliseras. Läser lagringen,
  // läser och raderar anmälan, räknar starten, bestämmer läget, sparar och
  // startar vakthunden. Orsak::program utan anmälan räknas som oanmald.
  Lage start(Orsak orsak, uint32_t nuMs);

  // Anmäler att programmet strax startar om med flit, och sparar. Anropas
  // direkt före omstarten. Svarar false om anmälan inte gick att spara: då
  // räknas omstarten som onormal, vilket är det säkra hållet.
  bool anmalOmstart();

  // Tar tillbaka en anmälan när omstarten inte blev av.
  void angraOmstart();

  // Varje varv i huvudslingan. Matar vakthunden. Svarar true det varv då en
  // minut har gått utan omstart.
  bool tick(uint32_t nuMs);

  // Matar bara vakthunden. För arbete som håller huvudslingan upptagen med
  // flit, till exempel en uppdatering som tar emot data.
  void mata();

  // Nollställer räknarna och raden och sparar. Läget ändras först vid nästa start.
  void nollstall();

  Lage lage() const { return lage_; }
  // Den tydliga flaggan: servona får bara röras när den är sann.
  bool servonTillatna() const { return startad_ && lage_ == Lage::vanligt; }

  Orsak orsak() const { return orsak_; }
  const Rakning &rakning() const { return r_; }
  uint8_t rad() const { return r_.rad; }
  uint8_t radForeStart() const { return radFore_; }   // raden som den var sparad före den här starten
  bool anmaldVidStart() const { return anmaldFore_; }   // en anmälan fanns när kortet startade
  bool anmald() const { return r_.anmald != 0; }        // en anmälan väntar på omstarten
  uint8_t grans() const { return s_.grans; }
  uint32_t starter() const;      // alla starter
  uint32_t onormala() const;     // starter med onormal orsak
  bool minutenKlar() const { return minutKlar_; }
  bool lagringsfel() const { return lagringsfel_; }   // en sparning har misslyckats sedan start
  int lastaPoster() const { return lastaPoster_; }    // giltiga poster i lagringen vid start: 0, 1 eller 2
  uint32_t lopnummer() const { return lopnummer_; }   // antal sparningar genom tiderna

 private:
  void ladda();
  bool spara();

  Lagring &lagring_;
  Vakthund &vakthund_;
  Installningar s_;
  Rakning r_ = {};
  uint32_t lopnummer_ = 0;
  int nastaPlats_ = 0;
  int lastaPoster_ = 0;
  Orsak orsak_ = Orsak::annat;
  Lage lage_ = Lage::sakert;   // tills start() har körts
  uint8_t radFore_ = 0;
  bool anmaldFore_ = false;
  uint32_t startMs_ = 0;
  bool startad_ = false;
  bool minutKlar_ = false;
  bool lagringsfel_ = false;
};

// Packar och packar upp en post. Öppna för proven.
void packa(const Rakning &r, uint32_t lopnummer, uint8_t *post);
bool packaUpp(const uint8_t *post, int langd, Rakning *r, uint32_t *lopnummer);

}  // namespace skydd
