// Display- och pektest for Waveshare ESP32-S3-Touch-LCD-1.46.
// Skarmen visar forst farger och sedan ett ansikte.
// Tryck pa skarmen sa ritas ett kryss. Koordinaterna skrivs i seriell monitor.
//
// v2 (2026-12-03): allt ritas forst i en hel bild i PSRAM och skickas sedan
// som hela rader. Det ror tva saker som gav streck och skrap i v1:
// - SPD2010 vill ha x-start och bredd i jamna fyrtal (Waveshares LVGL-exempel
//   avrundar likadant). Hela rader, 0 till 411, uppfyller det alltid.
// - Overforingen gar i bakgrunden. Tva bandbuffertar turas om, sa att en
//   buffert aldrig skrivs over medan den skickas. Nasta LCD_addWindow vantar
//   in den forra innan den borjar.

#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"

namespace {

constexpr int16_t BREDD = 412;
constexpr int16_t HOJD = 412;
constexpr int16_t MITT = 206;
constexpr int16_t BAND_HOJD = 20;

constexpr uint16_t SVART = 0x0000;
constexpr uint16_t VIT = 0xFFFF;
constexpr uint16_t ROD = 0xF800;
constexpr uint16_t GRON = 0x07E0;
constexpr uint16_t BLA = 0x001F;
constexpr uint16_t GUL = 0xFFE0;
constexpr uint16_t CYAN = 0x07FF;
constexpr uint16_t ORANGE = 0xFD20;
constexpr uint16_t MORKGRA = 0x2104;

uint16_t *bild = nullptr;        // hela skarmen, i PSRAM
uint16_t *band[2] = {nullptr, nullptr};  // DMA-buffertar som turas om
int nastaBand = 0;

// Skickar raderna y0 till y1 (bada med) till skarmen, i full bredd.
void visaRader(int16_t y0, int16_t y1) {
  if (y0 < 0) y0 = 0;
  if (y1 > HOJD - 1) y1 = HOJD - 1;
  for (int16_t y = y0; y <= y1; y += BAND_HOJD) {
    int16_t rader = min<int16_t>(BAND_HOJD, y1 - y + 1);
    uint16_t *buf = band[nastaBand];
    nastaBand ^= 1;
    memcpy(buf, bild + y * BREDD, rader * BREDD * sizeof(uint16_t));
    LCD_addWindow(0, y, BREDD - 1, y + rader - 1, buf);
  }
}

void visaAllt() { visaRader(0, HOJD - 1); }

void fyllRektangel(int16_t x, int16_t y, int16_t bredd, int16_t hojd, uint16_t farg) {
  int16_t x0 = max<int16_t>(x, 0), y0 = max<int16_t>(y, 0);
  int16_t x1 = min<int16_t>(x + bredd, BREDD), y1 = min<int16_t>(y + hojd, HOJD);
  for (int16_t r = y0; r < y1; ++r)
    for (int16_t c = x0; c < x1; ++c) bild[r * BREDD + c] = farg;
}

void fyllCirkel(int16_t cx, int16_t cy, int16_t radie, uint16_t farg) {
  for (int16_t dy = -radie; dy <= radie; ++dy) {
    int16_t dx = static_cast<int16_t>(sqrtf(radie * radie - dy * dy));
    fyllRektangel(cx - dx, cy + dy, 2 * dx + 1, 1, farg);
  }
}

// Ring mellan inre och yttre radie.
void ritaRing(int16_t cx, int16_t cy, int16_t inre, int16_t yttre, uint16_t farg) {
  for (int16_t y = cy - yttre; y <= cy + yttre; ++y)
    for (int16_t x = cx - yttre; x <= cx + yttre; ++x) {
      int32_t d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
      if (d2 <= yttre * yttre && d2 >= inre * inre && x >= 0 && x < BREDD && y >= 0 && y < HOJD)
        bild[y * BREDD + x] = farg;
    }
}

void ritaKryss(int16_t x, int16_t y, uint16_t farg) {
  fyllRektangel(x - 18, y - 2, 37, 5, farg);
  fyllRektangel(x - 2, y - 18, 5, 37, farg);
  fyllCirkel(x, y, 5, SVART);
  visaRader(y - 18, y + 18);
}

void ritaAnsikte() {
  fyllRektangel(0, 0, BREDD, HOJD, MORKGRA);

  // En ring precis innanfor kanten visar att hela den runda ytan syns.
  ritaRing(MITT, MITT, 199, 205, CYAN);

  // Fyra gula punkter pa 45 grader, 185 bildpunkter fran mitten.
  constexpr int16_t P = 131;
  fyllCirkel(MITT - P, MITT - P, 7, GUL);
  fyllCirkel(MITT + P, MITT - P, 7, GUL);
  fyllCirkel(MITT - P, MITT + P, 7, GUL);
  fyllCirkel(MITT + P, MITT + P, 7, GUL);

  // Ogon.
  fyllCirkel(135, 165, 30, VIT);
  fyllCirkel(277, 165, 30, VIT);
  fyllCirkel(135, 165, 13, SVART);
  fyllCirkel(277, 165, 13, SVART);

  // Leendet: mungiporna hogre upp an mitten (y vaxer nedat).
  for (int16_t x = -55; x <= 55; x += 3) {
    int16_t y = static_cast<int16_t>(265 - (x * x) / 150);
    fyllCirkel(MITT + x, y, 5, ORANGE);
  }

  visaAllt();
}

void fargtest() {
  const struct {
    const char *namn;
    uint16_t farg;
  } farger[] = {
      {"rod", ROD}, {"gron", GRON}, {"bla", BLA}, {"vit", VIT}, {"svart", SVART},
  };

  for (const auto &test : farger) {
    Serial.printf("Farg: %s\n", test.namn);
    fyllRektangel(0, 0, BREDD, HOJD, test.farg);
    visaAllt();
    delay(700);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Displaytest v2 for ESP32-S3-Touch-LCD-1.46");
  Serial.println("Startar skarm, bakgrundsljus och pekyta...");

  I2C_Init();
  TCA9554PWR_Init(0x00);
  Backlight_Init();
  Set_Backlight(70);
  LCD_Init();

  bild = static_cast<uint16_t *>(
      heap_caps_malloc(BREDD * HOJD * sizeof(uint16_t), MALLOC_CAP_SPIRAM));
  for (auto &b : band)
    b = static_cast<uint16_t *>(heap_caps_malloc(
        BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (bild == nullptr || band[0] == nullptr || band[1] == nullptr) {
    Serial.println("FEL: Kunde inte reservera grafikminne.");
    while (true) delay(1000);
  }

  fargtest();
  ritaAnsikte();

  Serial.println("Klart. Ett ansikte ska synas pa skarmen.");
  Serial.println("Tryck pa skarmen. Ett kryss ritas och koordinaterna visas har.");
}

void loop() {
  uint16_t x = 0;
  uint16_t y = 0;
  uint8_t antal = 0;

  bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;

  if (tryck) {
    Serial.printf("Tryck: x=%u, y=%u\n", x, y);
    ritaKryss(x, y, ROD);
    delay(90);
  } else {
    delay(20);
  }
}
