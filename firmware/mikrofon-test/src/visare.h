// Skärmbilden för mikrofontestet: ljudnivån som en båge längs kanten, och
// jämförelsen mot referensen i mitten. Ingen text.
//
//   Bågen     går medurs från klockan 7 (-90 dB) över klockan 12 (-45 dB)
//             till klockan 5 (0 dB). Den tända delen är den utjämnade nivån.
//             Ett vitt streck på bågen är det hållna toppvärdet.
//   Strecken  innanför bågen sitter var tionde dB. Var tredje är ljusare:
//             -90, -60, -30 och 0 dB.
//   Markörer  innanför bågen: en turkos för medelvärdet över den senaste
//             sekunden, och en längre rosa för referensen.
//   Mitten    visar skillnaden mot referensen som färg, och prickarna runt
//             mitten visar den i hela dB, en prick per dB, som en urtavla.
//
// Filen använder ingen Arduino-kod och inget dynamiskt minne, så bilden går
// att rita och kontrollera på en dator (test/).
#pragma once

#include <stdint.h>

#include "ljudniva.h"

namespace visare {

constexpr int BREDD = 412;
constexpr int HOJD = 412;

// Bågen är delad i steg. Skalan går från SKALA_MIN_DB till SKALA_MAX_DB,
// alltså 0,25 dB per steg.
constexpr int STEG = 360;
constexpr float SKALA_MIN_DB = -90.0f;
constexpr float SKALA_MAX_DB = 0.0f;

enum Mitt : uint8_t {
  INGEN_REFERENS,   // mörkgrå
  MATER_SVAG,       // grå: en referens mäts in. Växlar med MATER_STARK
  MATER_STARK,      // vit
  LIKA,             // grön: mindre än 3 dB från referensen
  LAGRE,            // gul: 3 till 6 dB lägre
  MYCKET_LAGRE,     // röd: minst 6 dB lägre
  HOGRE,            // blå: minst 3 dB högre
};

enum Spar : uint8_t {
  VANLIGT,     // mörkgrått
  KLIPPER,     // rött, också den tända delen: ljudet når full nivå
  INGA_DATA,   // lila: mikrofonen ger inga data
};

struct Bild {
  int16_t niva;       // tända steg på bågen, 0 till STEG
  int16_t topp;       // toppvärdets streck, 0 till STEG. -1: inget
  int16_t medel;      // markören för sekundens medelvärde. -1: ingen
  int16_t referens;   // markören för referensen. -1: ingen
  uint8_t mitt;       // Mitt
  uint8_t ihalig;     // 1: mitten ritas som en ring. Nivån är inte stadig
  uint8_t prickar;    // tända prickar, 0 till 12
  uint8_t spar;       // Spar
};

// Vilket steg på bågen en nivå hamnar på. Utanför skalan ger 0 eller STEG.
int stegForDb(float db);

// Vilket steg en bildpunkt hör till, räknat medurs från klockan 7.
// -1 i öppningen nedtill. Används av ritningen och av proven.
int stegForPunkt(int x, int y);

// Sätter ihop bilden ur nivån och jämförelsen. blink växlar mitten mellan
// svag och stark medan en referens mäts in.
Bild bildAv(const ljudniva::Niva &n, const ljudniva::Jamforelse &j, bool blink);

// Räknar fram tabellerna och tömmer bilden. Anropas en gång före allt annat.
void start();

// Ny bild. De rader som ändras jämfört med förra bilden märks som ändrade.
// Märkningen ligger kvar tills raderna har hämtats med nastaBand.
void visa(const Bild &b);

// Märker hela bilden som ändrad vid nästa visa. Används före första bilden.
void allaRader();

// Antal rader som väntar på att ritas.
int andradeRader();

// Ger nästa sammanhängande bit av ändrade rader, högst maxRader åt gången.
// Svarar false när alla bitar är hämtade.
bool nastaBand(int maxRader, int *y0, int *rader);

// Ritar raderna y0 till y0 + rader - 1 i buf, BREDD bildpunkter per rad,
// RGB565. Varje rad ritas från noll, så buf behöver inte vara tömd.
void ritaRader(int y0, int rader, uint16_t *buf);

// Färgerna, för proven.
constexpr uint16_t rgb(int r, int g, int b) {
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
constexpr uint16_t SVART = 0x0000;
constexpr uint16_t FARG_TAND = rgb(60, 200, 220);
constexpr uint16_t FARG_TAND_KLIPPER = rgb(230, 40, 30);
constexpr uint16_t FARG_SPAR = rgb(36, 36, 36);
constexpr uint16_t FARG_SPAR_KLIPPER = rgb(130, 0, 0);
constexpr uint16_t FARG_SPAR_INGA_DATA = rgb(100, 0, 120);
constexpr uint16_t FARG_TOPP = rgb(255, 255, 255);
constexpr uint16_t FARG_MEDEL = FARG_TAND;
constexpr uint16_t FARG_REFERENS = rgb(255, 80, 200);
constexpr uint16_t FARG_STRECK = rgb(110, 110, 110);
constexpr uint16_t FARG_STRECK_STORT = rgb(210, 210, 210);
constexpr uint16_t FARG_PRICK_SLACKT = rgb(44, 44, 44);
constexpr uint16_t FARG_MITT_INGEN = rgb(52, 52, 52);
constexpr uint16_t FARG_MITT_SVAG = rgb(120, 120, 120);
constexpr uint16_t FARG_MITT_STARK = rgb(255, 255, 255);
constexpr uint16_t FARG_LIKA = rgb(0, 200, 70);
constexpr uint16_t FARG_LAGRE = rgb(255, 210, 0);
constexpr uint16_t FARG_MYCKET_LAGRE = rgb(230, 40, 30);
constexpr uint16_t FARG_HOGRE = rgb(40, 110, 255);

}  // namespace visare
