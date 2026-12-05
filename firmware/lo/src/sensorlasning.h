// sensorlasning: hur rörelsesensorn läses i Los slinga.
//
// Los slinga ritar en bild i taget, och ett varv tar olika lång tid. Sensorn
// ska ändå läsas cirka 100 gånger per sekund, som i sensortestet, så att en
// kort stöt inte hamnar mellan två läsningar. Den här modulen säger när det
// är dags, räknar hur läsningen går, lagar halvlästa värden och räknar om
// sensorns tal till g och grader per sekund.
//
// Ingen Arduino-kod, så modulen går att provköra på en dator. main.cpp frågar
// (genom uppfattning) ofta: varje varv i loop(), efter pekytan och mellan
// banden när bilden ritas. Valet av takt står i README.md, Takten.
#pragma once

#include <stdint.h>

namespace sensorlasning {

constexpr uint32_t PERIOD_US = 10000;    // 100 prov per sekund, samma takt som sensortestet
constexpr int TAPPAD_EFTER = 50;         // så många läsfel i rad (en halv sekund), så räknas sensorn som borta
constexpr uint32_t GAMMALT_US = 50000;   // är förra provet äldre än så lagas ingenting

// Skalan följer mätområdena som rorelsesensor.cpp skriver i CTRL2 och CTRL3:
// ±8 g ger 4096 steg per g och ±1024 grader/s ger 32 steg per grad/s
// (databladet för QMI8658C, tabellerna för CTRL2 och CTRL3).
constexpr float ACC_PER_LSB = 1.0f / 4096.0f;
constexpr float GYRO_PER_LSB = 1.0f / 32.0f;

struct Prov {
  float ax, ay, az;   // g
  float gx, gy, gz;   // grader per sekund
};

// Räknar om sensorns sex tal (ax, ay, az, gx, gy, gz) till g och grader per sekund.
Prov skala(const int16_t ra[6]);

// Halvlästa värden.
//
// Sensorn skriver nya värden i sina register cirka 940 gånger per sekund.
// Med syncSmpl = 0, som här, låser den inte registren medan de läses.
// Databladet (QMI8658A Rev A, avsnitt 6.3, DRDY) säger att det då är värdens
// sak att läsa medan INT2 är hög, "otherwise, there is the possibility that
// the updating of the new data happens during the host reading process and
// causes data mismatch". INT2 sitter på expandern och läses inte här. I2C går
// i 100 kHz, och tolv byte tar drygt en millisekund, så en uppdatering hamnar
// någonstans i nästan varje läsning. Hamnar den mellan en axels låga och höga
// byte kommer den låga byten ur det gamla provet och den höga ur det nya.
//
// Det märks bara när värdet just har gått över en gräns mellan två höga
// byte. Då blir felet nästan exakt 256 steg: 0,0625 g eller 8 grader per
// sekund. Det är mer än tröskeln för en knuff, så Lo skulle kunna hoppa till
// av sig själv när en axel ligger nära en sådan gräns.
//
// Ett misstänkt värde känns igen på två saker. Det ligger cirka 256 steg
// över förra provet och har en låg byte strax under gränsen, eller cirka 256
// steg under och har en låg byte strax över.
//
// Är något värde misstänkt läses sensorn en gång till direkt (misstankt()
// och lyckad() med igen). En ny läsning blir halvläst bara om en uppdatering
// åter hamnar mitt i samma axel, så den är nästan alltid rätt:
// - Ser axeln normal ut i den nya läsningen tas den nya läsningens värde.
// - Är den misstänkt också där har axeln troligen verkligen hoppat, men det
//   kan vara två halvlästa i rad. Då flyttas värdet 256 steg tillbaka, utom
//   om samma axel flyttades i förra provet. Så blir högst ett prov fel om en
//   axel verkligen hoppar cirka 256 steg och stannar där.
// Utan ny läsning (den misslyckades) gäller samma regel som i andra fallet.
//
// Provet takt-prov.cpp visar varför: med bara regeln i andra fallet gav fem
// minuters stillhet med en axel på en gräns tio knuffar, eftersom
// halvlästa värden ibland kommer två prov i rad.
//
// Det är inte provat på kortet att sensorn beter sig så. Räknaren lagade
// visar det: står den på noll när Lo står still behövs lagningen inte.
constexpr int HALV_STEG = 256;           // ett steg i den höga byten
constexpr int HALV_FRAN = 208;           // hoppet från förra läsningen ska vara mellan HALV_FRAN ...
constexpr int HALV_TILL = 304;           // ... och HALV_TILL, alltså 256 ± 48
constexpr int HALV_NARA = 16;            // så nära gränsen ska den låga byten ligga

// Hur läsningen har gått sedan förra nollningen. För loggen.
struct Matning {
  uint32_t prov = 0;         // lyckade läsningar
  uint32_t lasfel = 0;       // misslyckade läsningar
  uint32_t glappMaxUs = 0;   // längsta tiden mellan två läsningar
  uint32_t lagade = 0;       // halvlästa värden som lagats
  uint32_t omlasningar = 0;  // gånger sensorn lästes en gång till
};

class Lasare {
 public:
  // Börjar om. Första läsningen är dags direkt.
  void start(uint32_t nuUs);

  // Är det dags att läsa sensorn? Svarar true högst en gång per PERIOD_US.
  // Kommer frågan för sent tas tiden igen till nästa gång, så länge den är
  // mindre än en period efter. Annars börjar takten om härifrån.
  bool dags(uint32_t nuUs);

  // Läsningen misslyckades. Svarar true första gången sensorn räknas som tappad.
  bool misslyckad();

  // Ser något av de sex talen halvläst ut? Då bör sensorn läsas en gång till.
  bool misstankt(const int16_t ra[6]) const;

  // Läsningen lyckades. ra är de sex talen som sensorn gav dem (ax, ay, az,
  // gx, gy, gz), lästa med låg byte först. igen är en ny läsning direkt
  // efter, eller nullptr. Halvlästa värden lagas på plats i ra. Svarar hur
  // många av de sex som lagades.
  int lyckad(int16_t ra[6], const int16_t *igen, uint32_t nuUs);

  // För många läsfel i rad: sensorn svarar inte längre.
  bool tappad() const { return felIRad_ >= TAPPAD_EFTER; }

  const Matning &matning() const { return m_; }
  void nollaMatning() { m_ = Matning(); }

 private:
  uint32_t nasta_ = 0;        // när nästa läsning är dags
  uint32_t forraDags_ = 0;    // när förra läsningen började
  bool harDags_ = false;
  int felIRad_ = 0;
  int misstankt(int i, int16_t v) const;   // +1 eller -1 om v ser halvläst ut, annars 0

  int16_t forra_[6] = {0, 0, 0, 0, 0, 0};   // förra provet, lagat
  bool lagadeForra_[6] = {false, false, false, false, false, false};   // flyttades 256 steg i förra provet
  uint32_t forraUs_ = 0;
  bool harForra_ = false;
  Matning m_;
};

}  // namespace sensorlasning
