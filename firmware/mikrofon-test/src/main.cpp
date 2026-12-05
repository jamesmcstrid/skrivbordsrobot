// Mikrofontest för Waveshare ESP32-S3-Touch-LCD-1.46: ljudnivån på skärmen
// och i seriell monitor, och en jämförelse mot en sparad referens. Gjort för
// att prova mikrofonhålet i skalet (B29). Inget ljud sparas eller skickas
// någonstans. Bara nivåer räknas, och det enda som sparas är referensen.
//
// Skärmen, utan text (mer i README.md):
//   Bågen längs kanten är nivån, från -90 dB vid klockan 7 till 0 dB vid
//   klockan 5. Mitten visar skillnaden mot referensen som färg, och prickarna
//   runt mitten visar den i hela dB.
//
// Rör vid skärmen: nivån mäts in som referens. Mitten blinkar vitt under
// tiden, cirka sex sekunder. Referensen sparas i kortets minne och finns kvar
// efter omstart.
//
// Tangenter i seriell monitor (115200):
//   r   mät in en ny referens, som ett tryck på skärmen
//   a   avbryt en mätning som pågår. Den gamla referensen gäller igen
//   n   ta bort referensen
//   h   visa den här texten
//
// Mikrofonen, läst ur Waveshares schema och exempel och ur databladet (se
// README.md): I2S, 24 bitar i ord på 32, 64 klockpulser per ram (databladet
// kräver det). SCK GPIO15, WS GPIO2, SD GPIO39. L/R är draget till 3,3 V på
// kortet, alltså höger kanal. Waveshares exempel läser 16 bitar i 16 000 Hz,
// vilket ger 32 pulser per ram och en klocka på 512 kHz, utanför databladets
// vanliga läge. Här läses 48 000 prov per sekund: SCK 3,072 MHz, samma som
// databladets mätvillkor. I2S läses i stereo och kanalen med data väljs, så
// att testet fungerar också om kanalen skulle vara en annan.

#include <Arduino.h>
#include <Preferences.h>
#include <stdio.h>
#include <esp_heap_caps.h>
#include <driver/i2s_std.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "ljudniva.h"
#include "visare.h"

namespace {

// Mikrofonens stift. Källorna står i README.md.
constexpr gpio_num_t MIK_SCK = GPIO_NUM_15;   // klockan, 64 pulser per ram
constexpr gpio_num_t MIK_WS = GPIO_NUM_2;     // ordval: vänster eller höger kanal
constexpr gpio_num_t MIK_SD = GPIO_NUM_39;    // data från mikrofonen
constexpr int TAKT = 48000;                  // prov per sekund. SCK blir 64 * 48 000 = 3,072 MHz
constexpr int RAMAR = 480;                   // ramar per läsning, 10 ms. DMA-bufferten rymmer 6 * 240 ramar
constexpr int HOPPA_RAMAR = TAKT / 2;        // den första halva sekunden kastas medan mikrofonen vaknar
constexpr int BAND_HOJD = 20;
constexpr uint32_t BILD_MS = 40;             // 25 bilder per sekund
constexpr uint32_t RAD_MS = 250;             // fyra rader per sekund i monitorn
constexpr uint32_t PEK_MELLANRUM_MS = 30;
constexpr uint32_t PEK_SLAPP_MS = 200;
constexpr uint32_t BLINK_MS = 400;
constexpr uint32_t PAMINN_MS = 10000;
constexpr char MINNE_NAMN[] = "mikrofon";
constexpr char MINNE_NYCKEL[] = "referens";  // referensen i hundradels dB

// Det som ljuduppgiften lämnar till loop.
struct Lage {
  ljudniva::Niva niva;
  int kanal;
  bool kanalAvgjord;
  bool kanalHarData;
  uint32_t lasfel;
};

i2s_chan_handle_t mikrofon = nullptr;
QueueHandle_t ko = nullptr;

ljudniva::Jamforelse jamforelse;
Preferences minne;
bool minneOk = false;

Lage lage = {};
bool harLage = false;
uint32_t settSekunder = 0;
bool kanalRapporterad = false;
int rapporteradKanal = ljudniva::KANAL_HOGER;

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;

uint32_t forraBild = 0, forraRad = 0, forraPek = 0, senastePek = 0, matStart = 0, forraPaminnelse = 0;
bool pekNere = false;

// Mikrofonen är slav på I2S. Kortet ger klockorna och läser data.
bool startaI2s() {
  i2s_chan_config_t kanalCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
  if (i2s_new_channel(&kanalCfg, nullptr, &mikrofon) != ESP_OK) return false;

  i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(TAKT),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
          .mclk = I2S_GPIO_UNUSED,
          .bclk = MIK_SCK,
          .ws = MIK_WS,
          .dout = I2S_GPIO_UNUSED,
          .din = MIK_SD,
          .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
      },
  };
  if (i2s_channel_init_std_mode(mikrofon, &cfg) != ESP_OK) return false;
  return i2s_channel_enable(mikrofon) == ESP_OK;
}

// Ljudet läses och räknas om till nivåer i en egen uppgift, så att skärmen
// och monitorn inte stör mätningen. Proven lämnar aldrig den här funktionen.
void ljudUppgift(void *) {
  static int32_t ord[RAMAR * 2];   // vänster, höger, vänster, höger
  static int32_t prov[RAMAR];
  static ljudniva::Matare matare;
  static ljudniva::Kanalval kanalval;
  ljudniva::start(matare, TAKT);
  ljudniva::start(kanalval);
  Lage ut = {};
  ut.niva = ljudniva::niva(matare);
  ut.kanal = kanalval.kanal;
  int hoppa = HOPPA_RAMAR;

  for (;;) {
    size_t last = 0;
    bool ok = i2s_channel_read(mikrofon, ord, sizeof(ord), &last, 1000) == ESP_OK;
    int ramar = static_cast<int>(last / (2 * sizeof(int32_t)));
    if (!ok || ramar == 0) {
      ++ut.lasfel;
      xQueueOverwrite(ko, &ut);
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    if (hoppa > 0) {
      hoppa -= ramar;
      continue;
    }
    // Byts kanalen börjar mätningen om från noll.
    if (ljudniva::kanalKoll(kanalval, ord, ramar, TAKT)) ljudniva::start(matare, TAKT);
    for (int i = 0; i < ramar; ++i) prov[i] = ljudniva::provUrOrd(ord[2 * i + kanalval.kanal]);
    if (ljudniva::mata(matare, prov, ramar)) {
      ut.niva = ljudniva::niva(matare);
      ut.kanal = kanalval.kanal;
      ut.kanalAvgjord = kanalval.avgjord;
      ut.kanalHarData = kanalval.harData;
      xQueueOverwrite(ko, &ut);
    }
  }
}

// Skriver ett tal med decimalkomma, som i de andra testprogrammen.
void skrivTal(float v, int decimaler) {
  char buf[24];
  snprintf(buf, sizeof(buf), "%.*f", decimaler, v);
  for (char *p = buf; *p; ++p)
    if (*p == '.') *p = ',';
  Serial.print(buf);
}

void hjalp() {
  Serial.println();
  Serial.println("Skärmen: bågen är ljudnivån, från -90 dB vid klockan 7 till 0 dB vid klockan 5.");
  Serial.println("Rör vid skärmen för att mäta in nivån som referens. Mitten blinkar vitt under tiden.");
  Serial.println("Sedan visar mitten skillnaden: grön under 3 dB, gul 3 till 6 dB lägre,");
  Serial.println("röd minst 6 dB lägre, blå minst 3 dB högre. En prick per dB runt mitten.");
  Serial.println("Tangenter: r = mät in ny referens, a = avbryt mätningen, n = ta bort referensen, h = hjälp.");
  Serial.println("Raderna: nivå (25 ms) | utjämnad | toppvärde | medel över 1 s | skillnad mot referensen.");
  Serial.println("Alla tal är dB under full nivå. dB SPL är ungefärligt, ur databladets känslighet.");
  if (jamforelse.harReferens) {
    Serial.print("Referens: ");
    skrivTal(jamforelse.referens, 1);
    Serial.println(" dB.");
  } else {
    Serial.println("Ingen referens är sparad.");
  }
  Serial.println();
}

void borjaReferens(const char *varfor, uint32_t nu) {
  ljudniva::borjaMata(jamforelse);
  matStart = nu;
  forraPaminnelse = nu;
  Serial.printf("%s: mäter in en ny referens. Ta bort handen och låt ljudet gå i cirka sex sekunder.\n", varfor);
}

void sparaReferens() {
  // Nivån är alltid negativ, så avrundningen går nedåt.
  int32_t hundradelar = static_cast<int32_t>(jamforelse.referens * 100.0f - 0.5f);
  bool sparad = minneOk && minne.putInt(MINNE_NYCKEL, hundradelar) > 0;
  Serial.print("Referens klar: ");
  skrivTal(jamforelse.referens, 1);
  Serial.printf(" dB, medel över %d sekunder. ", ljudniva::JAMFOR_SEKUNDER);
  Serial.println(sparad ? "Sparad i kortets minne, finns kvar efter omstart."
                        : "VARNING: kunde inte sparas i kortets minne. Den försvinner vid omstart.");
}

void taBortReferens() {
  ljudniva::taBortReferens(jamforelse);
  if (minneOk && minne.isKey(MINNE_NYCKEL)) minne.remove(MINNE_NYCKEL);
  Serial.println("Referensen är borttagen.");
}

void avbrytReferens() {
  if (!jamforelse.mater) {
    Serial.println("Ingen mätning pågår.");
    return;
  }
  ljudniva::avbrytMatning(jamforelse);
  Serial.println(jamforelse.harReferens ? "Mätningen avbröts. Den gamla referensen gäller igen."
                                        : "Mätningen avbröts. Det finns ingen referens.");
}

void lasTangenter(uint32_t nu) {
  while (Serial.available() > 0) {
    int c = Serial.read();
    switch (c) {
      case 'r': borjaReferens("Tangent r", nu); break;
      case 'a': avbrytReferens(); break;
      case 'n': taBortReferens(); break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Tar hand om det senaste läget från ljuduppgiften: kanalen och nya sekunder.
void nyttLage(uint32_t nu) {
  if (lage.kanalAvgjord && (!kanalRapporterad || lage.kanal != rapporteradKanal)) {
    kanalRapporterad = true;
    rapporteradKanal = lage.kanal;
    if (!lage.kanalHarData) {
      Serial.println("FEL: mikrofonen ger inga data, varken i höger eller vänster kanal.");
    } else if (lage.kanal == ljudniva::KANAL_HOGER) {
      Serial.println("Mikrofonen sänder i höger kanal, som schemat säger.");
    } else {
      Serial.println("VARNING: mikrofonen sänder i vänster kanal. Schemat säger höger.");
      Serial.println("Testet använder vänster kanal. Skriv det i chatten.");
    }
  }

  // Börjar mätaren om (kanalbyte) går räknaren tillbaka. Då finns ingen ny sekund.
  if (lage.niva.sekunder < settSekunder) settSekunder = lage.niva.sekunder;
  if (lage.niva.sekunder == settSekunder) return;
  settSekunder = lage.niva.sekunder;
  if (ljudniva::nySekund(jamforelse, lage.niva.sekund)) sparaReferens();

  if (jamforelse.mater && nu - matStart > PAMINN_MS + 5000 && nu - forraPaminnelse > PAMINN_MS) {
    forraPaminnelse = nu;
    Serial.println("Referensen är inte klar: tre sekunder i följd måste vara lika inom 1 dB.");
    Serial.println("Ljudet är inte jämnt, eller så kommer inga data. Tryck a för att avbryta.");
  }
}

// En rad i monitorn: nivåerna just nu och skillnaden mot referensen.
void skrivRad() {
  const ljudniva::Niva &n = lage.niva;
  Serial.print("nivå ");
  skrivTal(n.nu, 1);
  Serial.print(" dB | jämn ");
  skrivTal(n.jamn, 1);
  Serial.print(" | topp ");
  skrivTal(n.topp, 1);
  if (n.sekunder > 0) {
    Serial.print(" | medel 1 s ");
    skrivTal(n.sekund, 1);
    Serial.print(" (cirka ");
    skrivTal(n.sekund + ljudniva::DB_SPL_VID_FULL_NIVA, 0);
    Serial.print(" dB SPL)");
  }

  float d = 0.0f, m = 0.0f, spridning = 0.0f;
  if (jamforelse.mater) {
    Serial.print(" | mäter referens");
  } else if (ljudniva::skillnad(jamforelse, &d) && ljudniva::medel(jamforelse, &m, &spridning)) {
    Serial.print(" | skillnad ");
    skrivTal(d, 1);
    Serial.printf(" dB (medel %d s ", ljudniva::JAMFOR_SEKUNDER);
    skrivTal(m, 1);
    Serial.print(", spridning ");
    skrivTal(spridning, 1);
    Serial.print(spridning > ljudniva::STADIG_DB ? ", OSTADIGT)" : ")");
  } else if (jamforelse.harReferens) {
    Serial.print(" | referens ");
    skrivTal(jamforelse.referens, 1);
    Serial.print(", väntar på tre sekunder");
  } else {
    Serial.print(" | ingen referens");
  }

  if (n.sekunder > 0 && n.ingaData) Serial.print(" | INGA DATA från mikrofonen");
  else if (n.klippta > 0) Serial.printf(" | KLIPPER, %u prov", (unsigned)n.klippta);
  if (lage.lasfel > 0) Serial.printf(" | läsfel %u", (unsigned)lage.lasfel);
  Serial.println();
}

// Ritar och skickar alla ändrade rader, i hela rader och band om högst 20.
void ritaOchSkicka() {
  int y0 = 0, rader = 0;
  while (visare::nastaBand(BAND_HOJD, &y0, &rader)) {
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    visare::ritaRader(y0, rader, buf);
    LCD_addWindow(0, y0, visare::BREDD - 1, y0 + rader - 1, buf);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Mikrofontest för ESP32-S3-Touch-LCD-1.46: ljudnivå och jämförelse mot referens");
  Serial.println("Startar skärm, pekyta och mikrofon...");

  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 (bit 3 och 4) är ingångar, övriga utgångar
  // som i Waveshares exempel. Där sitter rörelsesensorns INT2 och INT1, som
  // sensorn driver själv. Som utgångar skulle expandern driva mot sensorn.
  // Se firmware/sensor-test/README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(60);
  LCD_Init();

  for (auto &b : band)
    b = static_cast<uint16_t *>(heap_caps_malloc(
        visare::BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (band[0] == nullptr || band[1] == nullptr) {
    Serial.println("FEL: Kunde inte reservera grafikminne.");
    while (true) delay(1000);
  }

  visare::start();
  ljudniva::start(jamforelse);

  // Referensen ur kortets minne, om det finns någon.
  minneOk = minne.begin(MINNE_NAMN, false);
  if (!minneOk) {
    Serial.println("VARNING: kortets minne gick inte att öppna. Referensen sparas inte.");
  } else if (minne.isKey(MINNE_NYCKEL)) {
    float sparad = static_cast<float>(minne.getInt(MINNE_NYCKEL, 0)) * 0.01f;
    if (sparad < 0.0f && sparad > ljudniva::GOLV_DB) ljudniva::sattReferens(jamforelse, sparad);
  }

  if (!startaI2s()) {
    Serial.println("FEL: Kunde inte starta I2S för mikrofonen.");
    while (true) delay(1000);
  }
  ko = xQueueCreate(1, sizeof(Lage));
  if (ko == nullptr || xTaskCreatePinnedToCore(ljudUppgift, "ljud", 4096, nullptr, 5, nullptr, 0) != pdPASS) {
    Serial.println("FEL: Kunde inte starta ljuduppgiften.");
    while (true) delay(1000);
  }

  hjalp();
  visare::allaRader();   // första bilden ritar hela skärmen
}

void loop() {
  uint32_t nu = millis();
  lasTangenter(nu);

  Lage ny;
  if (xQueueReceive(ko, &ny, 0) == pdTRUE) {
    lage = ny;
    harLage = true;
    nyttLage(nu);
  }

  // Pekytan läses högst var 30:e millisekund. Ett nytt tryck börjar mäta in
  // en referens. Så länge fingret är kvar skjuts mätningen upp.
  if (nu - forraPek >= PEK_MELLANRUM_MS) {
    forraPek = nu;
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    if (tryck) {
      if (!pekNere) borjaReferens("Tryck på skärmen", nu);
      pekNere = true;
      senastePek = nu;
    } else if (pekNere && nu - senastePek > PEK_SLAPP_MS) {
      pekNere = false;
    }
    if (pekNere) ljudniva::fingerNere(jamforelse);
  }

  if (nu - forraBild >= BILD_MS) {
    forraBild = nu;
    bool blink = (nu / BLINK_MS) % 2 == 0;
    visare::visa(visare::bildAv(lage.niva, jamforelse, blink));
    ritaOchSkicka();
  }

  if (harLage && nu - forraRad >= RAD_MS) {
    forraRad = nu;
    skrivRad();
  }
  delay(2);
}
