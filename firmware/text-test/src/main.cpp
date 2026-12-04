// Texttest för Waveshare ESP32-S3-Touch-LCD-1.46. Visar text ritad med egen
// kod, rad för rad, utan LVGL (B31). Tre typsnitt att välja mellan och tre
// skärmar: säkert läge, räknarna och en tavla med alla tecken. Seriell monitor 115200.
//
// Tangenter i monitorn:
//   s   nästa skärm
//   k   nästa typsnitt (kandidat)
//   r   räkna upp en räknare, så att bara dess rad ritas om
//   m   mät den här skärmen igen
//   h   visa den här texten
//
// Tryck på skärmen: nästa skärm. Efter den sista kommer nästa typsnitt.
//
// Så ritas bilden: samma sätt som i animeringstestet. Bara ändrade rader ritas
// och skickas, i band om högst 20 rader, och två buffertar turas om. I säkert
// läge slås ansiktets och textens ändrade rader ihop, så att varje rad ritas
// en gång: ansiktet, den gula ringen och sist texten.

#include <Arduino.h>
#include <string.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "ansikte.h"
#include "skarmar.h"
#include "text.h"
#include "typsnitt.h"

namespace {

constexpr int BREDD = text::BREDD;
constexpr int HOJD = text::HOJD;
constexpr int BAND_HOJD = 20;
constexpr uint32_t PERIOD_US = 33333;          // 30 bilder per sekund i säkert läge
constexpr uint32_t PEK_MELLANRUM_US = 30000;
constexpr uint32_t PEK_SLAPP_US = 200000;

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;

text::Skylt skylt;
int skarm = skarmar::SAKERT_LAGE;
int kandidat = 0;
skarmar::Raknare raknare = {2, 0, 1, 37};

uint8_t mask[HOJD];           // rader att rita om i nästa bild
float tid = 0.0f;             // ansiktets klocka i sekunder
uint32_t forraBild = 0, nastaBild = 0, forraPek = 0, senastePek = 0;
bool pekNere = false;

struct Matning {
  uint32_t start, bilder, rita, skicka, arbete, maxArbete, rader, maxRader;
} mat;

void nollaMatning(uint32_t nu) {
  memset(&mat, 0, sizeof(mat));
  mat.start = nu;
}

// Skriver mikrosekunder som millisekunder med en decimal och decimalkomma.
void skrivMs(uint32_t us) {
  uint32_t tiondelar = (us + 50) / 100;
  Serial.printf("%u,%u", (unsigned)(tiondelar / 10), (unsigned)(tiondelar % 10));
}

const typsnitt::Kandidat &valdKandidat() { return typsnitt::KANDIDATER[kandidat]; }

// Samlar ansiktets och textens ändrade rader i mask.
void samlaRader() {
  int y0 = 0, n = 0;
  if (skarmar::medAnsikte(skarm))
    while (ansikte::nastaBand(HOJD, &y0, &n))
      for (int y = y0; y < y0 + n; ++y) mask[y] = 1;
  while (skylt.nastaBand(HOJD, &y0, &n))
    for (int y = y0; y < y0 + n; ++y) mask[y] = 1;
}

// Ritar och skickar raderna i mask, i band om högst BAND_HOJD. Svarar med antalet rader.
int ritaOchSkicka(uint32_t &rita, uint32_t &skicka) {
  int summa = 0, y = 0;
  while (y < HOJD) {
    if (!mask[y]) {
      ++y;
      continue;
    }
    int start = y;
    while (y < HOJD && mask[y] && y - start < BAND_HOJD) mask[y++] = 0;
    int rader = y - start;
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    uint32_t a = micros();
    skarmar::ritaRader(skylt, skarm, start, rader, buf);
    uint32_t b = micros();
    LCD_addWindow(0, start, BREDD - 1, start + rader - 1, buf);
    uint32_t c = micros();
    rita += b - a;
    skicka += c - b;
    summa += rader;
  }
  return summa;
}

// Ritar hela skärmen och skriver tiderna. Mäter också texten för sig.
void visaHela() {
  samlaRader();   // tömmer ansiktets och textens egna listor
  memset(mask, 1, sizeof(mask));
  uint32_t rita = 0, skicka = 0;
  ritaOchSkicka(rita, skicka);

  // Bara texten: rita textens rader ovanpå en buffert, utan att skicka.
  int textRader = 0;
  uint32_t a = micros();
  for (int y = 0; y < HOJD; y += BAND_HOJD) {
    int rader = HOJD - y < BAND_HOJD ? HOJD - y : BAND_HOJD;
    skylt.ritaRader(y, rader, band[nastaBuffert]);
  }
  uint32_t bara = micros() - a;
  for (int i = 0; i < skylt.antalBitar(); ++i) {
    int x0, y0, x1, y1;
    if (skylt.ruta(i, &x0, &y0, &x1, &y1)) textRader += y1 - y0;
  }

  Serial.printf("%s, %s: hel skärm rita ", skarmar::namn(skarm), valdKandidat().namn);
  skrivMs(rita);
  Serial.print(" ms, skicka ");
  skrivMs(skicka);
  Serial.print(" ms. Bara texten ");
  skrivMs(bara);
  Serial.printf(" ms (%d rader med text i %d bitar).\n", textRader, skylt.antalBitar());
}

void bygg() {
  skarmar::bygg(skylt, skarm, valdKandidat(), raknare);
  if (skarmar::medAnsikte(skarm)) {
    ansikte::valj(0, tid);   // Vaken
    ansikte::allaRader();
    ansikte::steg(tid, 0.0f);
  }
  visaHela();
  nollaMatning(micros());
  nastaBild = micros() + PERIOD_US;
  forraBild = micros();
}

void nastaSkarm() {
  skarm = (skarm + 1) % skarmar::ANTAL_SKARMAR;
  bygg();
}

void nastaKandidat() {
  kandidat = (kandidat + 1) % typsnitt::ANTAL_KANDIDATER;
  const typsnitt::Kandidat &k = valdKandidat();
  Serial.printf("Typsnitt: %s, %d och %d bildpunkter per em, %u byte flash.\n", k.namn, k.stor->storlek,
                k.liten->storlek, (unsigned)(k.stor->flash + k.liten->flash));
  bygg();
}

void raknaUpp() {
  if (skarm != skarmar::RAKNARE) {
    skarm = skarmar::RAKNARE;
    bygg();
  }
  switch (random(4)) {
    case 0: raknare.stromfall += 1; break;
    case 1: raknare.vakthund += 1; break;
    case 2: raknare.krasch += 1; break;
    default: raknare.vanlig += 1; break;
  }
  skarmar::visaRaknare(skylt, raknare);
  samlaRader();
  uint32_t rita = 0, skicka = 0;
  int rader = ritaOchSkicka(rita, skicka);
  Serial.printf("Räknare: strömfall %u, vakthund %u, krasch %u, vanlig start %u. %d rader omritade, rita ",
                (unsigned)raknare.stromfall, (unsigned)raknare.vakthund, (unsigned)raknare.krasch,
                (unsigned)raknare.vanlig, rader);
  skrivMs(rita);
  Serial.print(" ms, skicka ");
  skrivMs(skicka);
  Serial.println(" ms.");
}

void hjalp() {
  Serial.println();
  Serial.println("Tangenter: s = nästa skärm, k = nästa typsnitt, r = räkna upp en räknare,");
  Serial.println("           m = mät skärmen igen, h = hjälp.");
  Serial.println("Tryck på skärmen: nästa skärm. Efter den sista kommer nästa typsnitt.");
  Serial.println();
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    switch (c) {
      case 's': nastaSkarm(); break;
      case 'k': nastaKandidat(); break;
      case 'r': raknaUpp(); break;
      case 'm': visaHela(); break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

void lasPek(uint32_t nu) {
  if (nu - forraPek < PEK_MELLANRUM_US) return;
  forraPek = nu;
  uint16_t x = 0, y = 0;
  uint8_t antal = 0;
  bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
  if (tryck) {
    senastePek = nu;
    if (!pekNere) {   // ett nytt tryck
      pekNere = true;
      if (skarm + 1 >= skarmar::ANTAL_SKARMAR) {
        skarm = skarmar::SAKERT_LAGE;   // tillbaka till säkert läge, med nästa typsnitt
        nastaKandidat();
      } else {
        nastaSkarm();
      }
    }
  } else if (pekNere && nu - senastePek > PEK_SLAPP_US) {
    pekNere = false;
  }
}

void skrivMatning(uint32_t nu) {
  uint32_t tidUs = nu - mat.start;
  if (mat.bilder == 0 || tidUs == 0) return;
  uint32_t takt10 = (uint32_t)((uint64_t)mat.bilder * 10000000ull / tidUs);
  Serial.printf("Säkert läge %3u,%u bilder/s | rader %3u (max %3u) | rita ", (unsigned)(takt10 / 10),
                (unsigned)(takt10 % 10), (unsigned)(mat.rader / mat.bilder), (unsigned)mat.maxRader);
  skrivMs(mat.rita / mat.bilder);
  Serial.print(" | skicka ");
  skrivMs(mat.skicka / mat.bilder);
  Serial.print(" | arbete ");
  skrivMs(mat.arbete / mat.bilder);
  Serial.print(" (max ");
  skrivMs(mat.maxArbete);
  Serial.print(") av ");
  skrivMs(PERIOD_US);
  Serial.println(" ms");
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Texttest för ESP32-S3-Touch-LCD-1.46");
  Serial.println("Startar skärm, bakgrundsljus och pekyta...");

  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 (bit 3 och 4) är ingångar, övriga utgångar
  // som i Waveshares exempel. Där sitter rörelsesensorns INT2 och INT1, som
  // sensorn driver själv. Som utgångar skulle expandern driva mot sensorn.
  // Se firmware/sensor-test/README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(70);
  LCD_Init();

  for (auto &b : band)
    b = static_cast<uint16_t *>(heap_caps_malloc(
        BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (band[0] == nullptr || band[1] == nullptr) {
    Serial.println("FEL: Kunde inte reservera grafikminne.");
    while (true) delay(1000);
  }

  ansikte::start(micros() * 2654435761u + 1u);
  randomSeed(micros());

  hjalp();
  for (int i = 0; i < typsnitt::ANTAL_KANDIDATER; ++i) {
    const typsnitt::Kandidat &k = typsnitt::KANDIDATER[i];
    Serial.printf("Typsnitt %d: %s, %u byte flash.\n", i + 1, k.namn, (unsigned)(k.stor->flash + k.liten->flash));
  }
  Serial.println();
  Serial.printf("Typsnitt: %s.\n", valdKandidat().namn);
  forraPek = micros();
  bygg();
}

void loop() {
  lasTangenter();
  uint32_t t0 = micros();
  lasPek(t0);

  if (!skarmar::medAnsikte(skarm)) {   // stillastående skärm: inget att göra förrän något byts
    delay(5);
    return;
  }

  // Säkert läge: ansiktet rör sig i 30 bilder per sekund.
  int32_t kvar = (int32_t)(nastaBild - t0);
  if (kvar > 0) {
    if (kvar > 2000) delay(1);
    return;
  }
  nastaBild += PERIOD_US;
  if ((int32_t)(t0 - nastaBild) > 0) nastaBild = t0 + PERIOD_US;

  float dt = (float)(t0 - forraBild) * 0.000001f;
  forraBild = t0;
  if (dt > 0.2f) dt = 0.2f;
  tid += dt;

  uint32_t a = micros();
  ansikte::steg(tid, dt);
  samlaRader();
  uint32_t rita = micros() - a, skicka = 0;
  int rader = ritaOchSkicka(rita, skicka);
  uint32_t nu = micros();
  uint32_t arbete = nu - t0;

  mat.bilder += 1;
  mat.rita += rita;
  mat.skicka += skicka;
  mat.arbete += arbete;
  if (arbete > mat.maxArbete) mat.maxArbete = arbete;
  mat.rader += (uint32_t)rader;
  if ((uint32_t)rader > mat.maxRader) mat.maxRader = (uint32_t)rader;

  if (nu - mat.start >= 1000000u) {
    skrivMatning(nu);
    nollaMatning(micros());
  }
}
