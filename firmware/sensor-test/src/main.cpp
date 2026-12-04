// Loggprogram för rörelsesensorn och pekytan på Waveshare ESP32-S3-Touch-LCD-1.46.
//
// Läser rörelsesensorn 100 gånger per sekund och pekytan 50 gånger per sekund,
// kör modulen sinnen och skriver till seriell monitor (115200):
// - en rad per prov i CSV när loggningen är på,
// - en rad som börjar med "# handelse" för varje händelse,
// - en rad som börjar med "# markering" när du trycker m,
// - en statusrad var femte sekund.
// Alla rader som inte är data börjar med #. Se README.md för hur de läses.
//
// Tangenter i monitorn:
//   l   starta eller stoppa loggningen
//   m   skriv en numrerad markering i loggen
//   u   spara läget just nu som upprätt (Lo ska stå upprätt och still)
//   s   skriv en statusrad nu
//   h   visa hjälpen
//
// Skärmen: en färg i en sekund för varje händelse. Mellan händelserna grå
// innan sensorn är redo, mörkblå när loggningen är på och annars svart.

#include <Arduino.h>
#include <esp_heap_caps.h>

#include "rorelsesensor.h"
#include "sinnen.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Touch_SPD2010.h"

namespace {

constexpr uint32_t PERIOD_US = 10000;        // 100 prov per sekund
constexpr int PEK_VARANNAN = 2;              // pekytan läses vartannat varv, 50 gånger per sekund
constexpr uint32_t STATUS_MS = 5000;
constexpr uint32_t VISA_HANDELSE_MS = 1000;
constexpr int BREDD = 412;
constexpr int HOJD = 412;
constexpr int BAND_HOJD = 20;
constexpr int BAND_ANTAL = (HOJD + BAND_HOJD - 1) / BAND_HOJD;

// Färger i RGB565. Drivrutinen vänder byteordningen själv.
constexpr uint16_t SVART = 0x0000;
constexpr uint16_t MORKGRA = 0x2104;
constexpr uint16_t MORKBLA = 0x000C;

uint16_t fargFor(sinnen::Handelse h) {
  switch (h) {
    case sinnen::Handelse::peta: return 0xFFE0;    // gul
    case sinnen::Handelse::klapp: return 0x07E0;   // grön
    case sinnen::Handelse::knuff: return 0xFD20;   // orange
    case sinnen::Handelse::lyft: return 0x001F;    // blå
    case sinnen::Handelse::ner: return 0x07FF;     // turkos
    case sinnen::Handelse::skaka: return 0xF81F;   // lila
    case sinnen::Handelse::valt: return 0xF800;    // röd
    case sinnen::Handelse::upp: return 0xFFFF;     // vit
    default: return SVART;
  }
}

sinnen::Sinnen sinne;
bool sensorOk = false;
bool loggar = false;
int markering = 0;
uint32_t nastaVarv = 0;
uint32_t varv = 0;

// Senaste läsningen av pekytan.
bool pekNere = false;
uint16_t pekX = 0, pekY = 0;

// Skärmen
uint16_t *band[2] = {nullptr, nullptr};
int nastaBuffert = 0;
uint16_t malat[BAND_ANTAL];
int nastaBand = 0;
uint16_t handelseFarg = SVART;
uint32_t handelseMs = 0;
bool visarHandelse = false;

// Räknare för statusraden
struct Status {
  uint32_t start;
  uint32_t prov, sena, lasfel;
  uint32_t maxArbete, maxPek;   // mikrosekunder
  float maxStot, maxVrid;
} st;

void nollaStatus(uint32_t nuMs) {
  st = Status();
  st.start = nuMs;
}

// Skriver mikrosekunder som millisekunder med en decimal och decimalkomma.
void skrivMs(uint32_t us) {
  uint32_t tiondelar = (us + 50) / 100;
  Serial.printf("%u,%u", (unsigned)(tiondelar / 10), (unsigned)(tiondelar % 10));
}

// Skriver ett flyttal med decimalkomma, som i de andra testprogrammen.
void skrivTal(float v, int decimaler) {
  char buf[24];
  snprintf(buf, sizeof(buf), "%.*f", decimaler, v);
  for (char *p = buf; *p; ++p)
    if (*p == '.') *p = ',';
  Serial.print(buf);
}

void hjalp() {
  Serial.println("#");
  Serial.println("# Tangenter: l = starta eller stoppa loggningen, m = markering,");
  Serial.println("#            u = spara upprätt läge nu, s = status nu, h = hjälp.");
  Serial.println("# Datarader: tid_ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pek,px,py,servo");
  Serial.println("# Händelser: # handelse <namn> <tid_ms>. Markeringar: # markering <nummer> <tid_ms>.");
  Serial.println("#");
}

void skrivStatus(uint32_t nuMs) {
  sinnen::Lage l = sinne.lage();
  float sek = (nuMs - st.start) * 0.001f;
  Serial.print("# status ");
  Serial.print(nuMs);
  Serial.printf(" | %s", !sensorOk ? "ingen sensor" : l.redo ? "redo" : "lär in nollpunkt och upprätt");
  Serial.print(" | prov/s ");
  skrivTal(sek > 0 ? st.prov / sek : 0.0f, 1);
  Serial.printf(" | sena %u | läsfel %u | arbete max ", (unsigned)st.sena, (unsigned)st.lasfel);
  skrivMs(st.maxArbete);
  Serial.print(" ms | pek max ");
  skrivMs(st.maxPek);
  Serial.print(" ms | stöt max ");
  skrivTal(st.maxStot, 3);
  Serial.print(" g | vrid max ");
  skrivTal(st.maxVrid, 1);
  Serial.print(" grader/s | vinkel ");
  skrivTal(l.vinkel, 1);
  Serial.print(" | nollpunkt ");
  skrivTal(l.biasX, 2);
  Serial.print(" ");
  skrivTal(l.biasY, 2);
  Serial.print(" ");
  skrivTal(l.biasZ, 2);
  Serial.printf(" | %s%s%s\n", l.lyft ? "lyft " : "", l.valt ? "ligger " : "", loggar ? "loggar" : "");
  nollaStatus(nuMs);
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    uint32_t nu = millis();
    switch (c) {
      case 'l':
        loggar = !loggar;
        Serial.printf("# loggning %s %lu\n", loggar ? "på" : "av", (unsigned long)nu);
        if (loggar) Serial.println("tid_ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pek,px,py,servo");
        break;
      case 'm':
        ++markering;
        Serial.printf("# markering %d %lu\n", markering, (unsigned long)nu);
        break;
      case 'u':
        sinne.sattUpprattNu();
        Serial.printf("# upprätt läge sparat %lu\n", (unsigned long)nu);
        break;
      case 's': skrivStatus(nu); break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Målar ett band om det inte redan har rätt färg. Ett band per varv, så att
// skärmen aldrig stjäl mer än någon millisekund från mätningen.
void malaSkarm(uint32_t nuMs) {
  if (visarHandelse && nuMs - handelseMs >= VISA_HANDELSE_MS) visarHandelse = false;
  uint16_t mal;
  if (visarHandelse) mal = handelseFarg;
  else if (!sensorOk || !sinne.lage().redo) mal = MORKGRA;
  else mal = loggar ? MORKBLA : SVART;

  for (int i = 0; i < BAND_ANTAL; ++i) {
    int b = (nastaBand + i) % BAND_ANTAL;
    if (malat[b] == mal) continue;
    int y = b * BAND_HOJD;
    int rader = HOJD - y < BAND_HOJD ? HOJD - y : BAND_HOJD;
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    for (int k = 0; k < BREDD * rader; ++k) buf[k] = mal;
    LCD_addWindow(0, y, BREDD - 1, y + rader - 1, buf);
    malat[b] = mal;
    nastaBand = (b + 1) % BAND_ANTAL;
    return;
  }
}

}  // namespace

void setup() {
  Serial.setTxBufferSize(4096);
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("# Sensortest för ESP32-S3-Touch-LCD-1.46: rörelsesensor, pekyta och sinnen");
  Serial.println("# Startar skärm, bakgrundsljus, pekyta och rörelsesensor...");

  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 är ingångar (bit 3 och 4 = 1), övriga
  // utgångar som i Waveshares exempel. EXIO4 sitter på rörelsesensorns INT2
  // och EXIO5 på dess INT1 (schemat: Extend_IO4 = IMU_INT2, Extend_IO5 =
  // IMU_INT1). Sensorn driver INT-stiften själv: enligt databladet för
  // QMI8658C (Rev 0.9) går INT1 hög i cirka 4 ms efter start, och INT2 pulsar
  // i sensorns takt när CTRL7 bit 7 (syncSmpl) är 0, som här. CTRL1 har inga
  // bitar som stänger av stiften. Som utgång skulle expandern driva mot sensorn.
  // Se README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(50);
  LCD_Init();

  for (auto &b : band)
    b = static_cast<uint16_t *>(
        heap_caps_malloc(BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (band[0] == nullptr || band[1] == nullptr) {
    Serial.println("# FEL: Kunde inte reservera grafikminne.");
    while (true) delay(1000);
  }
  for (auto &m : malat) m = 0x0001;   // ingen färg än: allt målas första gången

  sensorOk = rorelsesensor::start();
  hjalp();
  Serial.println("# Låt kortet stå still i två sekunder. Skärmen går från grå till svart när sensorn är redo.");

  nastaVarv = micros();
  nollaStatus(millis());
}

void loop() {
  lasTangenter();

  uint32_t t0 = micros();
  int32_t kvar = static_cast<int32_t>(nastaVarv - t0);
  if (kvar > 0) {
    if (kvar > 2000) delay(1);
    return;
  }
  nastaVarv += PERIOD_US;
  if (static_cast<int32_t>(t0 - nastaVarv) > 0) {   // mer än ett varv efter: börja om takten
    ++st.sena;
    nastaVarv = t0 + PERIOD_US;
  }

  uint32_t nuMs = millis();
  ++varv;

  rorelsesensor::Prov p{};
  bool fick = sensorOk && rorelsesensor::las(&p);
  if (sensorOk && !fick) ++st.lasfel;

  if (varv % PEK_VARANNAN == 0) {
    uint32_t a = micros();
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    pekNere = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    if (pekNere) {
      pekX = x;
      pekY = y;
    }
    uint32_t pekTid = micros() - a;
    if (pekTid > st.maxPek) st.maxPek = pekTid;
  }

  sinnen::Pekprov pp{pekNere, static_cast<float>(pekX), static_cast<float>(pekY), nuMs};
  sinne.pek(pp);
  if (fick) {
    sinnen::Sensorprov sp{p.ax, p.ay, p.az, p.gx, p.gy, p.gz, nuMs};
    sinne.sensor(sp, false);   // inga servon i det här testet
    ++st.prov;
    sinnen::Lage l = sinne.lage();
    if (l.stot > st.maxStot) st.maxStot = l.stot;
    if (l.vrid > st.maxVrid) st.maxVrid = l.vrid;
  }

  if (loggar && fick) {
    // Sista kolumnen är servoflaggan. Alltid 0 här: testet har inga servon.
    Serial.printf("%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%d,%u,%u,0\n", (unsigned long)nuMs, p.ax, p.ay, p.az, p.gx, p.gy,
                  p.gz, pekNere ? 1 : 0, (unsigned)(pekNere ? pekX : 0), (unsigned)(pekNere ? pekY : 0));
  }

  sinnen::Handelse h;
  uint32_t ht;
  while (sinne.nasta(&h, &ht)) {
    Serial.printf("# handelse %s %lu\n", sinnen::namn(h), (unsigned long)ht);
    handelseFarg = fargFor(h);
    handelseMs = nuMs;
    visarHandelse = true;
  }

  malaSkarm(nuMs);

  uint32_t arbete = micros() - t0;
  if (arbete > st.maxArbete) st.maxArbete = arbete;
  if (nuMs - st.start >= STATUS_MS) skrivStatus(nuMs);
}
