// Display- och pektest for Waveshare ESP32-S3-Touch-LCD-1.46.
// Skarmen visar forst farger och sedan ett ansikte.
// Tryck pa skarmen sa ritas ett kryss. Koordinaterna skrivs i seriell monitor.

#include <Arduino.h>
#include <math.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"

namespace {

constexpr int16_t BREDD = 412;
constexpr int16_t HOJD = 412;
constexpr int16_t BAND_HOJD = 20;

constexpr uint16_t SVART = 0x0000;
constexpr uint16_t VIT = 0xFFFF;
constexpr uint16_t ROD = 0xF800;
constexpr uint16_t GRON = 0x07E0;
constexpr uint16_t BLA = 0x001F;
constexpr uint16_t GUL = 0xFFE0;
constexpr uint16_t CYAN = 0x07FF;
constexpr uint16_t ORANGE = 0xFD20;

uint16_t *band = nullptr;

void fyllRektangel(int16_t x, int16_t y, int16_t bredd, int16_t hojd, uint16_t farg) {
  if (x < 0) {
    bredd += x;
    x = 0;
  }
  if (y < 0) {
    hojd += y;
    y = 0;
  }
  if (x + bredd > BREDD) bredd = BREDD - x;
  if (y + hojd > HOJD) hojd = HOJD - y;
  if (bredd <= 0 || hojd <= 0) return;

  for (int16_t rad = 0; rad < hojd; rad += BAND_HOJD) {
    int16_t rader = (BAND_HOJD < hojd - rad) ? BAND_HOJD : (hojd - rad);
    uint32_t antal = static_cast<uint32_t>(bredd) * rader;
    for (uint32_t i = 0; i < antal; ++i) band[i] = farg;
    LCD_addWindow(x, y + rad, x + bredd - 1, y + rad + rader - 1, band);
  }
}

void fyllSkarm(uint16_t farg) {
  fyllRektangel(0, 0, BREDD, HOJD, farg);
}

void fyllCirkel(int16_t cx, int16_t cy, int16_t radie, uint16_t farg) {
  for (int16_t dy = -radie; dy <= radie; ++dy) {
    int16_t dx = static_cast<int16_t>(sqrt(radie * radie - dy * dy));
    fyllRektangel(cx - dx, cy + dy, 2 * dx + 1, 1, farg);
  }
}

void ritaKryss(int16_t x, int16_t y, uint16_t farg) {
  fyllRektangel(x - 18, y - 2, 37, 5, farg);
  fyllRektangel(x - 2, y - 18, 5, 37, farg);
  fyllCirkel(x, y, 5, SVART);
}

void ritaAnsikte() {
  fyllSkarm(0x1082);  // mycket mork gra

  // En tunn ram visar att hela den runda panelen ar aktiv.
  fyllRektangel(0, 0, BREDD, 4, CYAN);
  fyllRektangel(0, HOJD - 4, BREDD, 4, CYAN);
  fyllRektangel(0, 0, 4, HOJD, CYAN);
  fyllRektangel(BREDD - 4, 0, 4, HOJD, CYAN);

  // Oga och mun.
  fyllCirkel(135, 165, 30, VIT);
  fyllCirkel(277, 165, 30, VIT);
  fyllCirkel(135, 165, 13, SVART);
  fyllCirkel(277, 165, 13, SVART);

  // Leendet ritas som en rad sma cirklar.
  for (int16_t x = -55; x <= 55; x += 5) {
    int16_t y = static_cast<int16_t>(245 + (x * x) / 150);
    fyllCirkel(206 + x, y, 5, ORANGE);
  }

  // Fyra marken i hornen hjalper till att se hela ytan.
  fyllCirkel(35, 35, 6, GUL);
  fyllCirkel(377, 35, 6, GUL);
  fyllCirkel(35, 377, 6, GUL);
  fyllCirkel(377, 377, 6, GUL);
}

void fargtest() {
  const struct {
    const char *namn;
    uint16_t farg;
  } farger[] = {
      {"rod", ROD},
      {"gron", GRON},
      {"bla", BLA},
      {"vit", VIT},
      {"svart", SVART},
  };

  for (const auto &test : farger) {
    Serial.printf("Farg: %s\n", test.namn);
    fyllSkarm(test.farg);
    delay(700);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Displaytest for ESP32-S3-Touch-LCD-1.46");
  Serial.println("Startar skarm, bakgrundsljus och pekyta...");

  I2C_Init();
  TCA9554PWR_Init(0x00);
  Backlight_Init();
  Set_Backlight(70);
  LCD_Init();

  band = static_cast<uint16_t *>(
      heap_caps_malloc(BREDD * BAND_HOJD * sizeof(uint16_t),
                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (band == nullptr) {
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

  bool tryck =
      Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;

  if (tryck) {
    Serial.printf("Tryck: x=%u, y=%u\n", x, y);
    ritaKryss(x, y, ROD);
    delay(90);
  } else {
    delay(20);
  }
}