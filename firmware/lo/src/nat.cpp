// nat: Wi-Fi, uppdatering via nätet och vägen tillbaka. Se nat.h.

#include "nat.h"

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <string.h>

// Skrivs av verktyg/hemligt.py före varje bygge. Saknas den (bygget körde
// inte skriptet) står Wi-Fi av, precis som utan hemligt.ini.
#if __has_include("hemligt-uppgifter.h")
#include "hemligt-uppgifter.h"
#else
#define HEMLIGT_FINNS 0
#define HEMLIGT_WIFI_NAMN ""
#define HEMLIGT_WIFI_LOSENORD ""
#define HEMLIGT_KORTETS_NAMN ""
#define HEMLIGT_OTA_LOSENORD ""
#endif

#ifndef TRASIG_MED_FLIT
#define TRASIG_MED_FLIT 0
#endif

// Arduino-ESP32 3.1.1 intygar annars varje ny version direkt vid start
// (initArduino() i cores/esp32/esp32-hal-misc.c: om verifyRollbackLater()
// svarar false och versionen väntar på intyg anropas
// esp_ota_mark_app_valid_cancel_rollback()). Funktionen är svag och skriven i
// C, så den här ersätter den. Då väntar versionen tills intyg.h säger till.
extern "C" bool verifyRollbackLater() { return true; }

namespace nat {

namespace {

const char *const WIFI_NAMN = HEMLIGT_WIFI_NAMN;
const char *const WIFI_LOSENORD = HEMLIGT_WIFI_LOSENORD;
const char *const KORTETS_NAMN = HEMLIGT_KORTETS_NAMN;
const char *const OTA_LOSENORD = HEMLIGT_OTA_LOSENORD;

intyg::Intyg intyget;
Framsteg framsteg = nullptr;
Anmal anmal = nullptr;
Angra angra = nullptr;
bool wifiPa = false;         // uppgifterna finns och Wi-Fi är startat
bool otaStartad = false;
bool tarEmot = false;
bool varUppe = false;
bool backad = false;
uint32_t forraLogg = 0;

bool tom(const char *s) { return s == nullptr || s[0] == 0; }

const char *etikett(const esp_partition_t *p) { return p != nullptr ? p->label : "?"; }

const char *otaNamn(esp_ota_img_states_t s) {
  switch (s) {
    case ESP_OTA_IMG_NEW: return "ny";
    case ESP_OTA_IMG_PENDING_VERIFY: return "väntar på intyg";
    case ESP_OTA_IMG_VALID: return "intygad";
    case ESP_OTA_IMG_INVALID: return "underkänd";
    case ESP_OTA_IMG_ABORTED: return "avbruten";
    case ESP_OTA_IMG_UNDEFINED: return "inget läge (flashad via USB)";
  }
  return "okänt";
}

const char *wlNamn(wl_status_t s) {
  switch (s) {
    case WL_IDLE_STATUS: return "väntar";
    case WL_NO_SSID_AVAIL: return "hittar inte nätet";
    case WL_SCAN_COMPLETED: return "sökning klar";
    case WL_CONNECTED: return "ansluten";
    case WL_CONNECT_FAILED: return "anslutningen misslyckades (fel lösenord?)";
    case WL_CONNECTION_LOST: return "anslutningen tappades";
    case WL_DISCONNECTED: return "inte ansluten";
    case WL_STOPPED: return "stoppad";
    case WL_NO_SHIELD: return "ingen Wi-Fi";
  }
  return "okänt";
}

void startaOta() {
  if (tom(OTA_LOSENORD)) {
    Serial.println("Uppdatering via nätet står av: ota_losenord är tomt i hemligt.ini.");
    otaStartad = true;   // försök inte igen. uppdateringLyssnar() är false
    return;
  }
  if (!tom(KORTETS_NAMN)) ArduinoOTA.setHostname(KORTETS_NAMN);
  ArduinoOTA.setPassword(OTA_LOSENORD);
  // ArduinoOTA.cpp i 3.1.1, _runUpdate(): när Update.end() lyckas anropas
  // onEnd, sedan delay(100) och ESP.restart(). onEnd körs alltså färdigt före
  // omstarten, och anmälan sparas där. Preferences::putBytes() gör
  // nvs_commit() innan den svarar.
  ArduinoOTA.setRebootOnSuccess(true);
  ArduinoOTA.setTimeout(1000);           // högst cirka 4 s utan framsteg, under vakthundens 5 s
  ArduinoOTA.onStart([]() {
    tarEmot = true;
    Serial.println("Uppdatering via nätet börjar.");
    if (framsteg != nullptr) framsteg(0, 0);
  });
  ArduinoOTA.onProgress([](unsigned int klart, unsigned int totalt) {
    if (framsteg != nullptr) framsteg(klart, totalt);
  });
  ArduinoOTA.onEnd([]() {
    bool ok = anmal != nullptr && anmal();
    Serial.printf("Uppdateringen är mottagen. Startar om med den nya versionen%s.\n",
                  ok ? "" : " (FEL: omstarten kunde inte anmälas och räknas som onormal)");
    Serial.flush();
  });
  ArduinoOTA.onError([](ota_error_t fel) {
    tarEmot = false;
    Serial.printf("Uppdateringen misslyckades (fel %d). Den här versionen fortsätter.\n", static_cast<int>(fel));
  });
  ArduinoOTA.begin();
  otaStartad = true;
  Serial.printf("Uppdatering via nätet lyssnar: %s.local eller %s, port 3232.\n", ArduinoOTA.getHostname().c_str(),
                WiFi.localIP().toString().c_str());
}

}  // namespace

const char *namn(Wifi w) {
  switch (w) {
    case Wifi::av: return "av";
    case Wifi::ansluter: return "ansluter";
    case Wifi::uppe: return "uppe";
  }
  return "okänt";
}

void start(uint32_t nuMs, Framsteg vidFramsteg, Anmal vidAnmal, Angra vidAngra) {
  framsteg = vidFramsteg;
  anmal = vidAnmal;
  angra = vidAngra;

  // Startprogrammets läge för den här versionen.
  const esp_partition_t *kor = esp_ota_get_running_partition();
  esp_ota_img_states_t lage = ESP_OTA_IMG_UNDEFINED;
  bool ny = kor != nullptr && esp_ota_get_state_partition(kor, &lage) == ESP_OK && lage == ESP_OTA_IMG_PENDING_VERIFY;
  intyget.start(ny, nuMs);
  backad = esp_ota_get_last_invalid_partition() != nullptr;
  Serial.printf("Versionen kör från %s. %s.\n", etikett(kor),
                ny ? "Ny via nätet: väntar på intyg (Wi-Fi uppe och en minut utan omstart)"
                   : "Behöver inget intyg");
  if (backad)
    Serial.printf("Platsen %s har en version som startprogrammet backade från.\n",
                  etikett(esp_ota_get_last_invalid_partition()));

#if TRASIG_MED_FLIT == 2
  Serial.println("TRASIG MED FLIT (2): Wi-Fi startas aldrig. Versionen ska backa efter tre minuter.");
  return;
#endif

  if (!HEMLIGT_FINNS || tom(WIFI_NAMN)) {
    Serial.println(HEMLIGT_FINNS ? "Wi-Fi står av: wifi_namn är tomt i hemligt.ini."
                                 : "Wi-Fi står av: programmet byggdes utan hemligt.ini.");
    return;
  }
  WiFi.persistent(false);   // spara inte uppgifterna i kortets Wi-Fi-minne
  if (!tom(KORTETS_NAMN)) WiFi.setHostname(KORTETS_NAMN);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAMN, tom(WIFI_LOSENORD) ? nullptr : WIFI_LOSENORD);
  wifiPa = true;
  Serial.println("Wi-Fi ansluter...");
}

void tick(uint32_t nuMs) {
  if (wifiPa) {
    bool uppe = WiFi.status() == WL_CONNECTED;
    if (uppe && !varUppe) {
      Serial.printf("Wi-Fi uppe. Adress %s, signal %d dBm.\n", WiFi.localIP().toString().c_str(),
                    static_cast<int>(WiFi.RSSI()));
      if (!otaStartad) startaOta();
    } else if (!uppe && varUppe) {
      Serial.println("Wi-Fi tappades. Ansluter igen...");
    } else if (!uppe && nuMs - forraLogg >= 10000) {
      Serial.printf("Wi-Fi: %s.\n", wlNamn(WiFi.status()));
      forraLogg = nuMs;
    }
    varUppe = uppe;
    if (otaStartad && !tom(OTA_LOSENORD)) ArduinoOTA.handle();   // kan ta emot en hel uppdatering
  }

  switch (intyget.tick(nuMs, uppdateringLyssnar())) {
    case intyg::Beslut::intyga: {
      esp_err_t e = esp_ota_mark_app_valid_cancel_rollback();
      Serial.printf("Versionen är intygad efter %u s med Wi-Fi uppe%s.\n",
                    static_cast<unsigned>(intyget.gatt(nuMs) / 1000), e == ESP_OK ? "" : " (FEL: startprogrammet svarade inte)");
      break;
    }
    case intyg::Beslut::backa: {
      Serial.println("Versionen fick aldrig upp Wi-Fi och uppdatering på tre minuter. Backar till den förra.");
      Serial.flush();
      if (anmal != nullptr) anmal();
      esp_err_t e = esp_ota_mark_app_invalid_rollback_and_reboot();   // startar om om det går
      if (angra != nullptr) angra();   // omstarten blev inte av: anmälan får inte ursäkta en senare
      Serial.printf("FEL: kunde inte backa (fel %d). Den här versionen fortsätter.\n", static_cast<int>(e));
      break;
    }
    case intyg::Beslut::inget: break;
  }
}

Wifi wifi() {
  if (!wifiPa) return Wifi::av;
  return varUppe ? Wifi::uppe : Wifi::ansluter;
}

bool uppdateringLyssnar() { return wifiPa && varUppe && otaStartad && !tom(OTA_LOSENORD); }
bool uppdaterar() { return tarEmot; }
intyg::Lage intygLage() { return intyget.lage(); }
uint32_t intygGatt(uint32_t nuMs) { return intyget.gatt(nuMs); }
bool forraBackades() { return backad; }

void skrivLage(uint32_t nuMs) {
  Serial.printf("hemligt.ini: %s. wifi_namn %s, wifi_losenord %s, kortets_namn %s, ota_losenord %s.\n",
                HEMLIGT_FINNS ? "med i bygget" : "saknades vid bygget", tom(WIFI_NAMN) ? "tomt" : "ifyllt",
                tom(WIFI_LOSENORD) ? "tomt" : "ifyllt", tom(KORTETS_NAMN) ? "tomt" : "ifyllt",
                tom(OTA_LOSENORD) ? "tomt" : "ifyllt");
  Serial.printf("Wi-Fi: %s", namn(wifi()));
  if (wifiPa) {
    Serial.printf(" (%s), nätet %s", wlNamn(WiFi.status()), WIFI_NAMN);
    if (varUppe)
      Serial.printf(", adress %s, signal %d dBm", WiFi.localIP().toString().c_str(), static_cast<int>(WiFi.RSSI()));
  }
  Serial.println(".");
  Serial.printf("Uppdatering via nätet: %s", uppdateringLyssnar() ? "lyssnar" : "lyssnar inte");
  if (uppdateringLyssnar()) Serial.printf(" på %s.local", ArduinoOTA.getHostname().c_str());
  Serial.println(".");

  const esp_partition_t *kor = esp_ota_get_running_partition();
  const esp_partition_t *nasta = esp_ota_get_next_update_partition(nullptr);
  esp_ota_img_states_t lage = ESP_OTA_IMG_UNDEFINED;
  bool harLage = kor != nullptr && esp_ota_get_state_partition(kor, &lage) == ESP_OK;
  Serial.printf("Versionen: kör från %s (startprogrammet: %s), nästa uppdatering går till %s.\n", etikett(kor),
                harLage ? otaNamn(lage) : otaNamn(ESP_OTA_IMG_UNDEFINED), etikett(nasta));
  Serial.printf("Intyget: %s efter %u s. Backning möjlig: %s.%s\n", intyg::namn(intyget.lage()),
                static_cast<unsigned>(intyget.gatt(nuMs) / 1000), esp_ota_check_rollback_is_possible() ? "ja" : "nej",
                backad ? " Startprogrammet har backat en version." : "");
}

}  // namespace nat
