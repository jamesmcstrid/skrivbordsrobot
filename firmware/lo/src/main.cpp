// Lo: robotens firmware för Waveshare ESP32-S3-Touch-LCD-1.46.
//
// Den här versionen visar ansiktet styrt av beteendemodellen (förslag F3),
// i 30 bilder per sekund. Händelserna kommer från sinnen: pekytan och
// rörelsesensorn (QMI8658). Inga servon, inget Wi-Fi, ingen OTA och inget
// skydd än. Alla händelser kan också ges med tangenter i seriell monitor
// (115200), utan att röra kortet.
//
// Tangenter i monitorn:
//   1   klapp           4   lyft, eller ställ ner      f   lämna ifred: tiden går 30 gånger fortare
//   2   petning         5   skakning                   o   börja om
//   3   knuff           6   välter, eller res upp      l   loggen över sensorn av och på
//   u   spara läget nu som upprätt                     h   visa den här texten
//
// Rör vid skärmen: ett kort tryck är en petning, ett drag över skärmen är en
// klapp. Blicken följer fingret. Lyft, skaka, knacka i bordet eller lägg
// kortet på sidan, så kommer lyft, skaka, knuff och vält från sensorn.
//
// En rad per sekund i monitorn: uttrycket och dess styrka, de fem värdena,
// tiden utan händelse och hur många bilder som hanns med.
//
// Sensorn läses cirka 100 gånger per sekund, också mellan banden när bilden
// ritas, så att en kort stöt inte hamnar mellan två läsningar. Händelserna
// når beteendet en gång per bild, före ritningen. Se README.md, Takten.
//
// Så ritas bilden, som i firmware/ansikte-test: bara de rader som ändrats
// ritas och skickas, i band om högst 20 rader. Två buffertar turas om, så att
// en buffert aldrig skrivs över medan den skickas.

#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "ansikte.h"
#include "beteende.h"
#include "koppling.h"
#include "rorelsesensor.h"
#include "uppfattning.h"

namespace {

constexpr int BREDD = ansikte::BREDD;
constexpr int HOJD = ansikte::HOJD;
constexpr int BAND_HOJD = 20;
constexpr uint32_t PERIOD_US = 1000000u / 30u;   // 30 bilder per sekund
constexpr uint32_t PEK_MELLANRUM_US = 30000;   // pekytan läses en gång per bild
constexpr uint32_t LOGG_US = 100000;           // loggen över sensorn: tio rader per sekund

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;

float tid = 0.0f;             // ansiktets klocka i sekunder, 0 till 1024 (ansikte::framat)
uint32_t forraBild = 0, nastaBild = 0, forraPek = 0, sekundStart = 0, forraLogg = 0;
uint32_t bilder = 0, maxArbete = 0;   // under den pågående sekunden
bool loggPa = false;                  // tangenten l

// B15: knuff och lyft läses bara när servona står still. Det finns inga
// servon i programmet än, så svaret är alltid nej. När servomodulen kommer
// svarar den här, till exempel return servo::ror(). Flaggan används bara här.
bool servonRor() { return false; }

// Läser rörelsesensorn om det är dags. Anropas ofta: varje varv i loop(),
// efter pekytan och mellan banden. En läsning tar drygt en millisekund.
void lasSensorOmDags() {
  uint32_t nu = micros();
  if (!uppfattning::dags(nu)) return;
  int16_t ra[6];
  if (rorelsesensor::lasRa(ra)) {
    // Ser ett värde halvläst ut läses sensorn en gång till (sensorlasning.h).
    int16_t igen[6];
    bool omlast = uppfattning::behoverOmlasning(ra) && rorelsesensor::lasRa(igen);
    uppfattning::sensor(ra, omlast ? igen : nullptr, nu, servonRor());
  } else if (uppfattning::sensorFel()) {
    Serial.println("Rörelsesensorn svarar inte längre och läses inte mer. Lo känner bara pekytan.");
  }
}

void hjalp() {
  Serial.println();
  Serial.println("Tangenter: 1 = klapp, 2 = petning, 3 = knuff, 4 = lyft eller ställ ner,");
  Serial.println("           5 = skakning, 6 = välter eller res upp,");
  Serial.println("           f = lämna ifred (tiden går 30 gånger fortare tills Lo sover),");
  Serial.println("           o = börja om, l = loggen över sensorn av och på,");
  Serial.println("           u = spara läget nu som upprätt, h = hjälp.");
  Serial.println("Skärmen: ett kort tryck är en petning, ett drag är en klapp.");
  Serial.println(uppfattning::sensorFinns() ? "Sensorn: lyft, skaka, knacka i bordet eller lägg kortet på sidan."
                                            : "Ingen rörelsesensor: knuff, lyft, skakning och vält bara med tangenter.");
  Serial.println();
}

// Ett tal med två decimaler och decimalkomma, alltid 5 tecken: " 0,42" eller "-0,05".
void skrivTal(float v) {
  char text[16];
  snprintf(text, sizeof(text), "%5.2f", (double)v);
  for (char *p = text; *p != 0; ++p)
    if (*p == '.') *p = ',';
  Serial.print(text);
}

// Skriver namnet och fyller ut till bredd tecken. å, ä och ö är två byte var.
void skrivNamn(const char *namn, int bredd) {
  int tecken = 0;
  for (const char *p = namn; *p != 0; ++p)
    if ((static_cast<uint8_t>(*p) & 0xC0) != 0x80) ++tecken;
  Serial.print(namn);
  for (int i = tecken; i < bredd; ++i) Serial.print(' ');
}

void skrivRad(uint32_t nu) {
  const beteende::Tillstand &s = beteende::tillstand();
  beteende::Uttryck u = koppling::uttryck();
  char text[24];
  if (ansikte::hoppar(tid)) {
    skrivNamn("Förvånad", 9);
    Serial.print(" hopp");
  } else {
    skrivNamn(beteende::visatNamn(u), 9);
    if (u == beteende::VAKEN || u == beteende::SOVER || s.valt) {
      Serial.print("     ");
    } else {
      snprintf(text, sizeof(text), " %3d%%", (int)(koppling::styrka() * 100.0f + 0.5f));
      Serial.print(text);
    }
  }
  Serial.print(" | pigg ");
  skrivTal((float)s.pigg);
  Serial.print("  humör ");
  skrivTal((float)s.humor);
  Serial.print("  oro ");
  skrivTal((float)s.oro);
  Serial.print("  nyfiken ");
  skrivTal((float)s.nyfiken);
  Serial.print("  tålamod ");
  skrivTal((float)s.talamod);
  uint32_t sek = (uint32_t)s.tid;
  if (sek < 60) snprintf(text, sizeof(text), "%u s", (unsigned)sek);
  else snprintf(text, sizeof(text), "%u min %u s", (unsigned)(sek / 60), (unsigned)(sek % 60));
  Serial.printf(" | ostörd %s", text);
  uint32_t tidUs = nu - sekundStart;
  uint32_t takt10 = tidUs > 0 ? (uint32_t)((uint64_t)bilder * 10000000ull / tidUs) : 0;
  uint32_t arbete10 = (maxArbete + 50) / 100;
  Serial.printf(" | %u,%u bilder/s, arbete max %u,%u ms", (unsigned)(takt10 / 10), (unsigned)(takt10 % 10),
                (unsigned)(arbete10 / 10), (unsigned)(arbete10 % 10));
  Serial.println(koppling::fort() ? " | lämnas ifred" : "");
}

// Skriver varje händelse och varifrån den kom.
void vidHandelse(beteende::Handelse h, const beteende::Svar &svar) {
  Serial.printf("%s (%s). %s\n", beteende::namn(h), uppfattning::franSinnen() ? "sinnen" : "tangent", svar.text);
}

// Med loggen på: sensorns värden tio gånger per sekund, och varför en stöt
// eller beröring blev en händelse eller inte.
void skrivLogg(uint32_t nu) {
  char rad[320];   // en loggrad är cirka 210 tecken
  sinnen::Skur skur;
  if (uppfattning::senasteSkur(&skur) && loggPa) {
    uppfattning::skurrad(rad, sizeof(rad), skur);
    Serial.println(rad);
  }
  sinnen::Beroring beroring;
  if (uppfattning::senasteBeroring(&beroring) && loggPa) {
    uppfattning::beroringsrad(rad, sizeof(rad), beroring);
    Serial.println(rad);
  }
  if (loggPa && nu - forraLogg >= LOGG_US) {
    forraLogg = nu;
    uppfattning::loggrad(rad, sizeof(rad));
    Serial.println(rad);
  }
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    const beteende::Tillstand &s = beteende::tillstand();
    switch (c) {
      case '1': koppling::handelse(beteende::KLAPP, tid); break;
      case '2': koppling::handelse(beteende::PETA, tid); break;
      case '3': koppling::handelse(beteende::KNUFF, tid); break;
      case '4': koppling::handelse(s.lyft ? beteende::NER : beteende::LYFT, tid); break;
      case '5': koppling::handelse(beteende::SKAKA, tid); break;
      case '6': koppling::handelse(s.valt ? beteende::UPP : beteende::VALT, tid); break;
      case 'f':
        koppling::sattFort(!koppling::fort());
        Serial.println(koppling::fort() ? "Lämnas ifred: tiden går 30 gånger fortare tills Lo sover."
                                        : "Tiden går som vanligt igen.");
        break;
      case 'o':
        koppling::borjaOm();
        Serial.println("Börjar om.");
        break;
      case 'l':
        loggPa = !loggPa;
        Serial.println(loggPa ? "Loggen över sensorn är på." : "Loggen över sensorn är av.");
        break;
      case 'u':
        uppfattning::sattUpprattNu();
        Serial.println("Läget just nu är sparat som upprätt.");
        break;
      case 'h': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Ritar och skickar alla ändrade rader.
void ritaOchSkicka() {
  int y0 = 0, rader = 0;
  while (ansikte::nastaBand(BAND_HOJD, &y0, &rader)) {
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    ansikte::ritaRader(y0, rader, buf);
    LCD_addWindow(0, y0, BREDD - 1, y0 + rader - 1, buf);
    lasSensorOmDags();   // mellan banden, så att en hel omritning inte tappar en stöt
  }
}

}  // namespace

void setup() {
  Serial.setTxBufferSize(4096);   // som sensortestet: loggen ska inte få slingan att vänta på datorn
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Lo startar: skärm, bakgrundsljus, pekyta och rörelsesensor...");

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

  // Hittas inte sensorn säger rorelsesensor::start det en gång, och Lo
  // fungerar som förut med bara pekytan.
  bool sensorOk = rorelsesensor::start();

  uint32_t fro = micros() * 2654435761u + 1u;
  ansikte::start(fro);
  koppling::start(fro ^ 0x5A5A5A5Au);
  koppling::vidHandelse(vidHandelse);
  uppfattning::start(micros(), sensorOk);

  hjalp();
  if (sensorOk) Serial.println("Låt kortet stå upprätt och still i två sekunder, så lär sig sensorn nollpunkt och upprätt läge.");
  Serial.println("En rad per sekund: uttryck och styrka | de fem värdena | tid utan händelse | bildtakt.");
  Serial.println();

  ansikte::allaRader();   // första bilden ritar hela skärmen
  uint32_t nu = micros();
  forraBild = nu;
  nastaBild = nu;
  forraPek = nu;
  sekundStart = nu;
  forraLogg = nu;
}

void loop() {
  lasTangenter();
  lasSensorOmDags();

  uint32_t t0 = micros();
  int32_t kvar = static_cast<int32_t>(nastaBild - t0);
  if (kvar > 0) {   // vänta in nästa bild
    if (kvar > 2000) delay(1);
    return;
  }
  nastaBild += PERIOD_US;
  if (static_cast<int32_t>(t0 - nastaBild) > 0) nastaBild = t0 + PERIOD_US;   // efter: börja om takten härifrån

  float dt = static_cast<float>(t0 - forraBild) * 0.000001f;
  forraBild = t0;
  if (dt > 0.2f) dt = 0.2f;
  tid = ansikte::framat(tid, dt);   // går ett varv var 1024:e sekund, se ansikte.h

  // Pekytan läses högst var 30:e millisekund. sinnen räknar petning och klapp
  // och när fingret är släppt (B18).
  if (t0 - forraPek >= PEK_MELLANRUM_US) {
    forraPek = t0;
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    uppfattning::pek(tryck, static_cast<float>(x), static_cast<float>(y), micros());
    lasSensorOmDags();
  }

  uppfattning::bild(tid);   // händelserna till beteendet och fingret till blicken, före ritningen
  koppling::bild(tid, dt);
  ritaOchSkicka();
  skrivLogg(micros());

  uint32_t nu = micros();
  uint32_t arbete = nu - t0;
  bilder += 1;
  if (arbete > maxArbete) maxArbete = arbete;
  if (nu - sekundStart >= 1000000u) {
    skrivRad(nu);
    if (loggPa && uppfattning::sensorFinns()) {
      char rad[120];
      uppfattning::matningsrad(rad, sizeof(rad), nu - sekundStart);
      Serial.println(rad);
    }
    uppfattning::nollaMatning();
    sekundStart = nu;
    bilder = 0;
    maxArbete = 0;
  }
}
