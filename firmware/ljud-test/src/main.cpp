// Ljudtest för Waveshare ESP32-S3-Touch-LCD-1.46: Los läten ur högtalaren.
// Förslag, inte beslutat. Lätena är samma som i docs/laten-skiss.html.
//
// Tangenter i seriell monitor (115200):
//   1-7  spela ett läte
//   k    nästa klangfärg (Ren, Trä, Nynna)
//   +    starkare, 5 procentenheter
//   -    svagare, 5 procentenheter
//   a    spela alla i tur och ordning, med en sekund emellan
//   r    spela samma läte igen
//   h    visa den här texten
//
// Rör vid skärmen: nästa läte spelas, i tur och ordning.
//
// Ljudvägen, läst ur Waveshares schema och exempel (se README.md):
// ESP32-S3 -> I2S -> PCM5101A (DAC) -> NS8002 (förstärkare) -> högtalaren.
// BCK GPIO48, LRCK GPIO38, DATA GPIO47, ingen MCLK. 44100 Hz, 16 bitar, stereo
// i Philips-format, som Waveshares Audio_Init. Bara vänster kanal går till
// förstärkaren, så samma prov skickas i båda kanalerna.
// Förstärkarens avstängning (SD) sitter mot jord på kortet. Den är alltid på
// och har ingen på-signal, varken via GPIO eller I/O-expandern.

#include <Arduino.h>
#include <string.h>
#include <esp_heap_caps.h>
#include <driver/i2s_std.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "laten.h"

namespace {

constexpr gpio_num_t PIN_BCK = GPIO_NUM_48;
constexpr gpio_num_t PIN_LRCK = GPIO_NUM_38;
constexpr gpio_num_t PIN_DATA = GPIO_NUM_47;
constexpr int BLOCK = 256;                   // prov per block, cirka 6 ms
constexpr int START_STYRKA = 15;             // procent. Låg från start
constexpr uint32_t PAUS_ALLA_MS = 1000;
constexpr uint32_t PEK_MELLANRUM_MS = 30;
constexpr uint32_t PEK_SLAPP_MS = 200;

struct Begaran {
  uint8_t late, klang, styrka;
};

i2s_chan_handle_t kanal = nullptr;
QueueHandle_t ko = nullptr;
volatile bool spelarNu = false;

int klang = 0;
int styrka = START_STYRKA;
int senaste = 0;          // senast spelade läte
int nastaPek = 0;         // nästa läte vid tryck på skärmen
bool allaPaGang = false;
int allaNasta = 0;
uint32_t allaVanta = 0;
uint32_t forraPek = 0, senastePek = 0;
bool pekNere = false;

bool startaI2s() {
  i2s_chan_config_t kanalCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  kanalCfg.auto_clear = true;   // tyst när inget skrivs, som i Waveshares exempel
  if (i2s_new_channel(&kanalCfg, &kanal, nullptr) != ESP_OK) return false;

  i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(laten::SAMPLINGSTAKT),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = PIN_BCK,
          .ws = PIN_LRCK,
          .dout = PIN_DATA,
          .din = I2S_GPIO_UNUSED,
          .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
      },
  };
  if (i2s_channel_init_std_mode(kanal, &cfg) != ESP_OK) return false;
  return i2s_channel_enable(kanal) == ESP_OK;
}

// Ljudet räknas och skickas i en egen uppgift, block för block, så att
// resten av programmet går under tiden.
void ljudUppgift(void *) {
  static int16_t mono[BLOCK];
  static int16_t stereo[BLOCK * 2];
  laten::Spelare s;
  Begaran b;
  for (;;) {
    xQueueReceive(ko, &b, portMAX_DELAY);
    laten::starta(s, b.late, b.klang, b.styrka);
    spelarNu = true;
    uint32_t maxUs = 0;
    while (laten::spelar(s)) {
      uint32_t t0 = micros();
      laten::fyll(s, mono, BLOCK);   // sista blocket fylls ut med nollor
      uint32_t us = micros() - t0;
      if (us > maxUs) maxUs = us;
      for (int i = 0; i < BLOCK; ++i) {
        stereo[2 * i] = mono[i];
        stereo[2 * i + 1] = mono[i];
      }
      size_t skrivet = 0;
      i2s_channel_write(kanal, stereo, sizeof(stereo), &skrivet, portMAX_DELAY);
    }
    // Ett block räcker i BLOCK / 44100 sekunder, cirka 5,8 ms.
    Serial.printf("  Räknetid per block: högst %u us av %u us.\n", (unsigned)maxUs,
                  (unsigned)(BLOCK * 1000000u / laten::SAMPLINGSTAKT));
    if (s.klippta > 0) Serial.printf("Varning: %u prov klipptes.\n", (unsigned)s.klippta);
    spelarNu = false;
  }
}

// Ett nytt läte väntar tills det förra är slut. Kommer flera, spelas det senaste.
void spela(int late) {
  if (late < 0 || late >= laten::antalLaten()) return;
  senaste = late;
  Begaran b = {static_cast<uint8_t>(late), static_cast<uint8_t>(klang), static_cast<uint8_t>(styrka)};
  xQueueOverwrite(ko, &b);
  Serial.printf("Spelar %d %s, %s, %d %%, %d ms.\n", late + 1, laten::latetsNamn(late), laten::klangensNamn(klang),
                styrka, laten::langd(late) * 1000 / laten::SAMPLINGSTAKT);
}

void hjalp() {
  Serial.println();
  Serial.println("Läten:");
  for (int i = 0; i < laten::antalLaten(); ++i) Serial.printf("  %d  %s\n", i + 1, laten::latetsNamn(i));
  Serial.println("Tangenter: 1-7 spela, k = nästa klangfärg, + och - = styrka,");
  Serial.println("           a = spela alla, r = samma igen, h = hjälp.");
  Serial.println("Rör vid skärmen så spelas nästa läte i tur och ordning.");
  Serial.printf("Klangfärg: %s. Styrka: %d %%.\n", laten::klangensNamn(klang), styrka);
  Serial.println();
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c >= '1' && c < '1' + laten::antalLaten()) {
      allaPaGang = false;
      spela(c - '1');
      continue;
    }
    switch (c) {
      case 'k':
        klang = (klang + 1) % laten::antalKlanger();
        Serial.printf("Klangfärg: %s.\n", laten::klangensNamn(klang));
        break;
      case '+':
        styrka = styrka + 5 > 100 ? 100 : styrka + 5;
        Serial.printf("Styrka: %d %%.%s\n", styrka, styrka > 50 ? " Akta högtalaren." : "");
        break;
      case '-':
        styrka = styrka - 5 < 0 ? 0 : styrka - 5;
        Serial.printf("Styrka: %d %%.\n", styrka);
        break;
      case 'a':
        allaPaGang = true;
        allaNasta = 0;
        allaVanta = millis();
        Serial.println("Spelar alla.");
        break;
      case 'r': spela(senaste); break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Skärmen visar bara en jämn mörk färg, så att det syns att kortet är igång.
void fyllSkarmen() {
  constexpr int RADER = 20;
  constexpr uint16_t FARG = 0x1818;   // mörkblå. Samma två byte, så den tål drivrutinens bytevändning
  uint16_t *buf = static_cast<uint16_t *>(
      heap_caps_malloc(EXAMPLE_LCD_WIDTH * RADER * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (buf == nullptr) return;
  for (int i = 0; i < EXAMPLE_LCD_WIDTH * RADER; ++i) buf[i] = FARG;
  for (int y = 0; y < EXAMPLE_LCD_HEIGHT; y += RADER) {
    int r = EXAMPLE_LCD_HEIGHT - y < RADER ? EXAMPLE_LCD_HEIGHT - y : RADER;
    LCD_addWindow(0, y, EXAMPLE_LCD_WIDTH - 1, y + r - 1, buf);
  }
  delay(50);   // låt sista sändningen bli klar innan bufferten lämnas tillbaka
  heap_caps_free(buf);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Ljudtest för ESP32-S3-Touch-LCD-1.46: Los läten");
  Serial.println("Startar skärm, pekyta och ljud...");

  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 (bit 3 och 4) är ingångar, övriga utgångar
  // som i Waveshares exempel. Där sitter rörelsesensorns INT2 och INT1, som
  // sensorn driver själv. Som utgångar skulle expandern driva mot sensorn.
  // Se firmware/sensor-test/README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(30);
  LCD_Init();
  fyllSkarmen();

  if (!startaI2s()) {
    Serial.println("FEL: Kunde inte starta I2S.");
    while (true) delay(1000);
  }
  ko = xQueueCreate(1, sizeof(Begaran));
  if (ko == nullptr || xTaskCreatePinnedToCore(ljudUppgift, "ljud", 4096, nullptr, 5, nullptr, 0) != pdPASS) {
    Serial.println("FEL: Kunde inte starta ljuduppgiften.");
    while (true) delay(1000);
  }
  hjalp();
}

void loop() {
  lasTangenter();
  uint32_t nu = millis();

  if (allaPaGang && !spelarNu && uxQueueMessagesWaiting(ko) == 0 && static_cast<int32_t>(nu - allaVanta) >= 0) {
    if (allaNasta >= laten::antalLaten()) {
      allaPaGang = false;
      Serial.println("Alla är spelade.");
    } else {
      int l = allaNasta++;
      spela(l);
      allaVanta = nu + laten::langd(l) * 1000 / laten::SAMPLINGSTAKT + PAUS_ALLA_MS;
    }
  }

  // Pekytan läses högst var 30:e millisekund. Ett nytt tryck spelar nästa läte.
  if (nu - forraPek >= PEK_MELLANRUM_MS) {
    forraPek = nu;
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    if (tryck) {
      if (!pekNere) {
        allaPaGang = false;
        spela(nastaPek);
        nastaPek = (nastaPek + 1) % laten::antalLaten();
      }
      pekNere = true;
      senastePek = nu;
    } else if (pekNere && nu - senastePek > PEK_SLAPP_MS) {
      pekNere = false;
    }
  }
  delay(2);
}
