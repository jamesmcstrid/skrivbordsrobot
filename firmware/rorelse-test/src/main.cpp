// Rörelsetest för testbänken: ESP32 WROOM-32, ett servo i taget på GPIO18,
// ström från USB (docs/testbank.html). Samma kort, pinne och bibliotek som
// firmware/servo-test.
//
// Modulerna servo och rorelse räknar, bank tolkar kommandona och skriver
// loggen. Den här filen läser seriell monitor, håller takten 50 gånger per
// sekund och skickar pulsen med lim-esp32servo. Kommandona står i README.md
// och skrivs ut vid start (skriv h).

#include <Arduino.h>

#include "bank.h"
#include "lim-esp32servo.h"

const int PIN_SERVO = 18;            // samma som servotestet. Undvik GPIO 0, 2, 5, 12, 15 (start)
const unsigned long PERIOD_MS = 20;  // 50 gånger per sekund, en gång per puls

char rad[48];
int langd = 0;
unsigned long nasta = 0;

void skriv(const char *text) { Serial.println(text); }

void setup() {
  Serial.begin(115200);
  delay(300);
  lim::start(PIN_SERVO);
  bank::start(skriv);
  nasta = millis();
}

void loop() {
  // Läs tecken tills Enter (både \r och \n fungerar), som i servotestet.
  while (Serial.available()) {
    char t = (char)Serial.read();
    if (t == '\n' || t == '\r') {
      rad[langd] = 0;
      if (langd > 0) bank::rad(rad);
      langd = 0;
    } else if (langd < (int)sizeof(rad) - 1) {
      rad[langd++] = t;
    }
  }

  // Ett steg var 20:e millisekund. Kommer slingan efter tas stegen igen, högst fem i rad.
  int n = 0;
  while ((long)(millis() - nasta) >= 0 && n < 5) {
    nasta += PERIOD_MS;
    bank::steg(PERIOD_MS / 1000.0f);
    lim::puls(bank::puls());
    ++n;
  }
  if (n == 5) nasta = millis() + PERIOD_MS;
}
