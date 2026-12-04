// Text på Los runda skärm, ritad rad för rad på samma sätt som ansiktet.
//
// En Skylt är några korta textbitar med typsnitt, färg och plats. Den ritar
// ovanpå det som redan finns i bufferten, så ansiktet ritas först och texten
// sist. Skylten håller reda på vilka rader som ändrats när en text byts, så att
// bara de raderna behöver ritas om.
//
// Filen använder ingen Arduino-kod och ingen dynamisk minnesallokering, så den
// går att provköra på en dator.
#pragma once

#include <stdint.h>

#include "typsnitt.h"

namespace text {

constexpr int BREDD = 412;
constexpr int HOJD = 412;
constexpr float MITT = 206.0f;            // skärmens mitt, samma som i ansiktet
constexpr float STATUSRING_INRE = 196.5f; // statusringens innerkant, samma som i ansiktet
constexpr float TEXT_RADIE = 184.0f;      // text hålls innanför den här cirkeln, 12 punkter från ringen

constexpr int MAX_BITAR = 10;   // textbitar per skylt
constexpr int MAX_BYTE = 48;    // byte per textbit, med å, ä och ö som två byte var
constexpr int MAX_TECKEN = 40;  // tecken per textbit

enum Justering : uint8_t {
  VANSTER,   // x är där pennan börjar
  MITTEN,    // x är mitten av det tecknen täcker
  HOGER,     // x är där pennan slutar. Siffror är lika breda, så tal hamnar rätt under varandra
};

// RGB565 ur vanliga färgkoder, till exempel rgb(0xF1, 0xB7, 0x3A).
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

// Pennans väg för texten i bildpunkter, med kerning. Tecken som saknas räknas som ?.
float bredd(const typsnitt::Typsnitt &ts, const char *text);

// Hur bred text får vara mellan raderna y0 och y1 - 1 för att rymmas innanför
// TEXT_RADIE, om den står mitt på skärmen. 0 om raderna ligger utanför.
float platsBredd(int y0, int y1);

// Tecknet för kod, eller ? om typsnittet saknar det. nullptr bara om ? också saknas.
const typsnitt::Tecken *hitta(const typsnitt::Typsnitt &ts, uint16_t kod);

class Skylt {
 public:
  Skylt();

  // Tar bort alla textbitar. Raderna där de stod blir ändrade.
  void tom();

  // Lägger till en textbit. baslinje är raden som bokstäverna står på.
  // Svarar med bitens nummer, eller -1 om skylten är full.
  int lagg(const typsnitt::Typsnitt &ts, const char *text, int x, int baslinje, Justering just, uint16_t farg);

  // Byter text eller färg. Ändrar inget om det är samma som förut.
  void byt(int bit, const char *text);
  void bytFarg(int bit, uint16_t farg);

  int antalBitar() const { return antal; }
  const char *textFor(int bit) const;

  // Det som tecknen täcker i biten: x0 till x1 - 1 och y0 till y1 - 1. false om biten är tom.
  bool ruta(int bit, int *x0, int *y0, int *x1, int *y1) const;

  // Längsta avståndet från skärmens mitt till ett hörn av någon teckenruta.
  // Är det högst TEXT_RADIE ligger all text innanför cirkeln med marginal.
  float ytterstaRadie() const;
  bool ryms() const { return ytterstaRadie() <= TEXT_RADIE; }

  // Rader att rita om. Ändringar samlas tills de hämtas med nastaBand.
  void allaRader();                 // markerar alla rader som har text
  int andradeRader() const;
  bool radAndrad(int y) const;
  // Ger nästa sammanhängande bit av ändrade rader, högst maxRader åt gången,
  // och räknar dem som hämtade. Svarar false när inga ändrade rader finns kvar.
  bool nastaBand(int maxRader, int *y0, int *rader);

  // Ritar texten i raderna y0 till y0 + rader - 1 ovanpå det som finns i buf,
  // BREDD bildpunkter per rad, RGB565. Rör bara bildpunkter som tecknen täcker.
  void ritaRader(int y0, int rader, uint16_t *buf) const;

 private:
  struct Bit {
    const typsnitt::Typsnitt *ts;
    char text[MAX_BYTE];
    int16_t x, baslinje;
    Justering just;
    uint16_t farg;
    uint8_t antal;                     // tecken
    const typsnitt::Tecken *tecken[MAX_TECKEN];
    int16_t px[MAX_TECKEN];            // var varje tecken ritas, pennans läge i bildpunkter
    int16_t x0, y0, x1, y1;            // det tecknen täcker
  };

  void stall(Bit &b);                 // räknar ut tecknens platser
  void markera(const Bit &b);         // markerar bitens rader som ändrade

  Bit bitar[MAX_BITAR];
  int antal;
  uint8_t andrad[HOJD];
  int lage;                           // var nastaBand letar
};

}  // namespace text
