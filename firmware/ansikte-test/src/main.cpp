// Animeringstest för Waveshare ESP32-S3-Touch-LCD-1.46 (beslut B30).
// Visar Los ansikte i rörelse och mäter hur många bilder per sekund kortet
// orkar. Siffrorna skrivs i seriell monitor (115200), en rad per sekund.
//
// Tangenter i monitorn:
//   3   30 bilder per sekund
//   6   60 bilder per sekund
//   f   fri fart, så fort kortet hinner
//   n   nästa uttryck, och stanna där
//   a   byt uttryck automatiskt igen
//   h   visa den här texten
//
// Rör vid skärmen: blicken följer fingret.
//
// Så ritas bilden: bara de rader som ändrats sedan förra bilden ritas om och
// skickas, i band om högst 20 rader. Två buffertar turas om, så att en buffert
// aldrig skrivs över medan den skickas (lärdomen från displaytestet). Medan
// ett band skickas ritas nästa band i den andra bufferten.

#include <Arduino.h>
#include <string.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "ansikte.h"

namespace {

constexpr int BREDD = ansikte::BREDD;
constexpr int HOJD = ansikte::HOJD;
constexpr int BAND_HOJD = 20;
constexpr uint32_t TID_PER_UTTRYCK_MS = 6000;
constexpr uint32_t FRI_FART_VID_START_MS = 5000;
constexpr uint32_t PEK_MELLANRUM_US = 30000;
constexpr uint32_t PEK_SLAPP_US = 200000;

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;

uint32_t period = 0;          // mikrosekunder per bild, 0 = fri fart
bool friStart = true;         // de första sekunderna går i fri fart
bool autoByte = true;
float tid = 0.0f;             // ansiktets klocka i sekunder
uint32_t forraBild = 0, nastaBild = 0, forraPek = 0, senastePek = 0;
uint32_t startMs = 0, forraByteMs = 0;
bool pekNere = false;
int friRaknare = 0;

// Det som mäts under en sekund.
struct Matning {
  uint32_t start;
  uint32_t bilder;
  uint32_t rita, skicka, pek;   // mikrosekunder, summerade
  uint32_t arbete, maxArbete;   // allt arbete för en bild
  uint32_t rader, maxRader;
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

// Skriver namnet och fyller ut till bredd tecken. å, ä och ö är två byte var.
void skrivNamn(const char *namn, int bredd) {
  int tecken = 0;
  for (const char *p = namn; *p != 0; ++p)
    if ((static_cast<uint8_t>(*p) & 0xC0) != 0x80) ++tecken;
  Serial.print(namn);
  for (int i = tecken; i < bredd; ++i) Serial.print(' ');
}

void skrivTakt() {
  if (period == 0) Serial.println("Takt: fri fart, så fort kortet hinner.");
  else Serial.printf("Takt: %u bilder per sekund.\n", (unsigned)(1000000u / period));
}

void sattTakt(uint32_t bilderPerSekund) {
  period = bilderPerSekund == 0 ? 0 : 1000000u / bilderPerSekund;
  friStart = false;
  nastaBild = micros();
  nollaMatning(nastaBild);
  skrivTakt();
}

void hjalp() {
  Serial.println();
  Serial.println("Tangenter: 3 = 30 bilder/s, 6 = 60 bilder/s, f = fri fart,");
  Serial.println("           n = nästa uttryck, a = byt automatiskt, h = hjälp.");
  Serial.println("Rör vid skärmen så följer blicken fingret.");
  Serial.println();
}

void bytUttryck() {
  int i = (ansikte::valt() + 1) % ansikte::antal();
  ansikte::valj(i, tid);
  forraByteMs = millis();
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    switch (c) {
      case '3': sattTakt(30); break;
      case '6': sattTakt(60); break;
      case 'f': sattTakt(0); break;
      case 'n':
        autoByte = false;
        bytUttryck();
        Serial.printf("Uttryck: %s. Det står kvar tills du trycker a.\n", ansikte::namn(ansikte::valt()));
        break;
      case 'a':
        autoByte = true;
        forraByteMs = millis();
        Serial.println("Uttrycken byts automatiskt.");
        break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Ritar och skickar alla ändrade rader. Svarar med antalet rader.
int ritaOchSkicka(uint32_t &rita, uint32_t &skicka) {
  int y0 = 0, rader = 0, summa = 0;
  while (ansikte::nastaBand(BAND_HOJD, &y0, &rader)) {
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    uint32_t a = micros();
    ansikte::ritaRader(y0, rader, buf);
    uint32_t b = micros();
    LCD_addWindow(0, y0, BREDD - 1, y0 + rader - 1, buf);
    uint32_t c = micros();
    rita += b - a;
    skicka += c - b;
    summa += rader;
  }
  return summa;
}

// Mätning 1: hur lång tid tar det att skicka en hel bild, utan att rita något?
void matSandning() {
  constexpr int VARV = 10;
  constexpr uint16_t FARG = 0x1818;   // mörkblå. Samma två byte, så den tål drivrutinens bytevändning
  for (int i = 0; i < BREDD * BAND_HOJD; ++i) {
    band[0][i] = FARG;
    band[1][i] = FARG;
  }
  uint32_t t0 = micros();
  for (int v = 0; v < VARV; ++v) {
    for (int y = 0; y < HOJD; y += BAND_HOJD) {
      int rader = HOJD - y < BAND_HOJD ? HOJD - y : BAND_HOJD;
      uint16_t *buf = band[nastaBuffert];
      nastaBuffert ^= 1;
      LCD_addWindow(0, y, BREDD - 1, y + rader - 1, buf);
    }
  }
  uint32_t us = (micros() - t0) / VARV;
  if (us == 0) us = 1;
  // En hel bild är 412 x 412 x 2 byte. Byte per mikrosekund är samma tal som MB per sekund.
  uint32_t mb10 = static_cast<uint32_t>(BREDD * HOJD * 2) * 10u / us;
  Serial.print("Skicka en hel bild utan att rita: ");
  skrivMs(us);
  Serial.printf(" ms. Som mest %u hela bilder per sekund, %u,%u MB per sekund.\n",
                (unsigned)(1000000u / us), (unsigned)(mb10 / 10u), (unsigned)(mb10 % 10u));
}

// Mätning 2: hur lång tid tar det att rita en hel bild, utan att skicka den?
void matRitning() {
  constexpr int VARV = 10;
  ansikte::allaRader();
  ansikte::steg(0.0f, 0.0f);
  uint32_t t0 = micros();
  for (int v = 0; v < VARV; ++v) {
    for (int y = 0; y < HOJD; y += BAND_HOJD) {
      int rader = HOJD - y < BAND_HOJD ? HOJD - y : BAND_HOJD;
      ansikte::ritaRader(y, rader, band[0]);
    }
  }
  uint32_t us = (micros() - t0) / VARV;
  Serial.print("Rita en hel bild utan att skicka: ");
  skrivMs(us);
  Serial.println(" ms.");
}

void skrivMatning(uint32_t nu) {
  uint32_t tidUs = nu - mat.start;
  if (mat.bilder == 0 || tidUs == 0) return;
  uint32_t takt10 = static_cast<uint32_t>(static_cast<uint64_t>(mat.bilder) * 10000000ull / tidUs);

  skrivNamn(ansikte::namn(ansikte::valt()), 9);
  Serial.printf("%3u,%u bilder/s | rader %3u (max %3u) | rita ", (unsigned)(takt10 / 10), (unsigned)(takt10 % 10),
                (unsigned)(mat.rader / mat.bilder), (unsigned)mat.maxRader);
  skrivMs(mat.rita / mat.bilder);
  Serial.print(" | skicka ");
  skrivMs(mat.skicka / mat.bilder);
  Serial.print(" | pek ");
  skrivMs(mat.pek / mat.bilder);
  Serial.print(" | arbete ");
  skrivMs(mat.arbete / mat.bilder);
  Serial.print(" (max ");
  skrivMs(mat.maxArbete);
  if (period == 0) {
    Serial.println(") ms, fri fart");
  } else {
    Serial.print(") av ");
    skrivMs(period);
    Serial.println(" ms");
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Animeringstest för ESP32-S3-Touch-LCD-1.46");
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

  Serial.println();
  matSandning();
  matRitning();
  hjalp();
  Serial.printf("Först %u sekunder i fri fart, sedan 30 bilder per sekund.\n",
                (unsigned)(FRI_FART_VID_START_MS / 1000));
  Serial.println("Raderna nedan: rita, skicka, pek och arbete är millisekunder per bild.");
  Serial.println();

  ansikte::allaRader();   // första bilden ritar hela skärmen
  uint32_t nu = micros();
  forraBild = nu;
  nastaBild = nu;
  forraPek = nu;
  startMs = millis();
  forraByteMs = startMs;
  nollaMatning(nu);
}

void loop() {
  lasTangenter();

  if (friStart && millis() - startMs >= FRI_FART_VID_START_MS) sattTakt(30);

  uint32_t t0 = micros();
  if (period != 0) {   // vänta in nästa bild
    int32_t kvar = static_cast<int32_t>(nastaBild - t0);
    if (kvar > 0) {
      if (kvar > 2000) delay(1);
      return;
    }
    nastaBild += period;
    if (static_cast<int32_t>(t0 - nastaBild) > 0) nastaBild = t0 + period;   // efter: börja om takten härifrån
  }

  float dt = static_cast<float>(t0 - forraBild) * 0.000001f;
  forraBild = t0;
  if (dt > 0.2f) dt = 0.2f;
  tid += dt;

  // Pekytan läses högst var 30:e millisekund.
  uint32_t pekTid = 0;
  if (t0 - forraPek >= PEK_MELLANRUM_US) {
    forraPek = t0;
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    uint32_t t1 = micros();
    pekTid = t1 - t0;
    if (tryck) {
      senastePek = t1;
      pekNere = true;
      ansikte::pek(true, static_cast<float>(x), static_cast<float>(y), tid);
    } else if (pekNere && t1 - senastePek > PEK_SLAPP_US) {
      pekNere = false;
      ansikte::pek(false, 0.0f, 0.0f, tid);
    }
  }

  if (autoByte && millis() - forraByteMs >= TID_PER_UTTRYCK_MS) bytUttryck();

  uint32_t a = micros();
  ansikte::steg(tid, dt);
  uint32_t rita = micros() - a, skicka = 0;
  int rader = ritaOchSkicka(rita, skicka);
  uint32_t nu = micros();
  uint32_t arbete = nu - t0;

  mat.bilder += 1;
  mat.rita += rita;
  mat.skicka += skicka;
  mat.pek += pekTid;
  mat.arbete += arbete;
  if (arbete > mat.maxArbete) mat.maxArbete = arbete;
  mat.rader += static_cast<uint32_t>(rader);
  if (static_cast<uint32_t>(rader) > mat.maxRader) mat.maxRader = static_cast<uint32_t>(rader);

  if (nu - mat.start >= 1000000u) {
    skrivMatning(nu);
    nollaMatning(micros());
  }

  // I fri fart: släpp fram kortets andra uppgifter då och då.
  if (period == 0 && ++friRaknare >= 64) {
    friRaknare = 0;
    delay(1);
  }
}
