// skydd-kort: lagring, vakthund och orsak till start på kortet. Se skydd-kort.h.

#include "skydd-kort.h"

#include <Arduino.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

// Talen i skydd::orsakUrKod() ska stämma med ESP-IDF. Byts ESP-IDF och
// ordningen ändras stannar bygget här.
static_assert(ESP_RST_UNKNOWN == 0 && ESP_RST_POWERON == 1 && ESP_RST_EXT == 2 && ESP_RST_SW == 3 &&
                  ESP_RST_PANIC == 4 && ESP_RST_INT_WDT == 5 && ESP_RST_TASK_WDT == 6 && ESP_RST_WDT == 7 &&
                  ESP_RST_DEEPSLEEP == 8 && ESP_RST_BROWNOUT == 9 && ESP_RST_SDIO == 10 && ESP_RST_USB == 11 &&
                  ESP_RST_JTAG == 12 && ESP_RST_EFUSE == 13 && ESP_RST_PWR_GLITCH == 14 && ESP_RST_CPU_LOCKUP == 15,
              "esp_reset_reason_t har ändrats: se skydd::orsakUrKod()");

namespace {
const char *const NYCKEL[skydd::PLATSER] = {"post0", "post1"};
}

bool LagringNvs::borja() {
  oppen_ = prefs_.begin("skydd", false);
  return oppen_;
}

int LagringNvs::las(int plats, uint8_t *data, int storlek) {
  if (!oppen_ || plats < 0 || plats >= skydd::PLATSER || storlek <= 0) return 0;
  if (!prefs_.isKey(NYCKEL[plats])) return 0;   // tom plats, första starten
  size_t langd = prefs_.getBytesLength(NYCKEL[plats]);
  if (langd == 0 || langd > static_cast<size_t>(storlek)) return 0;
  return static_cast<int>(prefs_.getBytes(NYCKEL[plats], data, static_cast<size_t>(storlek)));
}

// NVS skriver själv en post i taget med kontrollsumma: försvinner strömmen
// mitt i finns det gamla värdet kvar. De två platserna i skydd är ett skydd
// till, och gör att samma modul fungerar med annan lagring.
bool LagringNvs::skriv(int plats, const uint8_t *data, int langd) {
  if (!oppen_ || plats < 0 || plats >= skydd::PLATSER || langd <= 0) return false;
  return prefs_.putBytes(NYCKEL[plats], data, static_cast<size_t>(langd)) == static_cast<size_t>(langd);
}

// Arduino-ESP32 3.1.1 startar vakthunden själv med 5 sekunder, omstart vid
// larm och bevakning av kärna 0:s vilouppgift (sdkconfig för esp32s3:
// CONFIG_ESP_TASK_WDT_INIT, _PANIC, _TIMEOUT_S 5, _CHECK_IDLE_TASK_CPU0).
// Här ställs samma sak in uttryckligen, och huvudslingans uppgift läggs till.
bool VakthundTwdt::starta(uint32_t tidMs) {
  esp_task_wdt_config_t konfig = {};
  konfig.timeout_ms = tidMs;
  konfig.idle_core_mask = 1u << 0;   // som Arduino: kärna 0:s vilouppgift
  konfig.trigger_panic = true;       // larm ger omstart, med orsaken TASK_WDT
  esp_err_t e = esp_task_wdt_reconfigure(&konfig);
  if (e == ESP_ERR_INVALID_STATE) e = esp_task_wdt_init(&konfig);   // inte startad av ramverket
  if (e != ESP_OK) return false;
  e = esp_task_wdt_add(nullptr);   // den uppgift som anropar: huvudslingan
  if (e != ESP_OK && e != ESP_ERR_INVALID_ARG) return false;   // INVALID_ARG: redan tillagd
  startad_ = true;
  return true;
}

void VakthundTwdt::mata() {
  if (startad_) esp_task_wdt_reset();
}

int orsakKodNu() { return static_cast<int>(esp_reset_reason()); }

skydd::Orsak orsakNu() { return skydd::orsakUrKod(orsakKodNu()); }
