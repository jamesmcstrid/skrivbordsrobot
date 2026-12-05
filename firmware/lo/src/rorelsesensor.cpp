// Rörelsesensorn QMI8658C. Se rorelsesensor.h.
//
// Källor för varje värde:
// - I2C-adress 0x6B: Waveshares Gyro_QMI8658.h (QMI8658_L_SLAVE_ADDRESS) och
//   QMI8658_Init(). Databladet: 0x6B när SA0 är låg, annars 0x6A. Schemat går
//   inte att läsa för SA0, så båda provas och identiteten kontrolleras.
// - Register och bitar: QMI8658C datasheet Rev 0.9 (QST, 2022), avsnitt 5.3
//   till 5.4 och tabellerna 25 och 26, samt registernamnen i Gyro_QMI8658.h.
// - I2C-bussen (GPIO11 SDA, GPIO10 SCL): Waveshares I2C_Driver.h. Bussen går i
//   100 kHz: I2C_Init() anropar Wire.begin(sda, scl) utan frekvens, och då
//   väljer Arduino-ESP32 3.1.1 100 kHz. I2C_MASTER_FREQ_HZ används aldrig.

#include "rorelsesensor.h"

#include <Arduino.h>
#include <math.h>

#include "sensorlasning.h"
#include "waveshare/Gyro_QMI8658.h"
#include "waveshare/I2C_Driver.h"

// Waveshares drivrutin har adressen i en global variabel.
extern uint8_t Device_addr;

namespace rorelsesensor {

namespace {

constexpr uint8_t WHO_AM_I_VARDE = 0x05;   // databladet, tabell 25

// CTRL2 (0x03): bit 6:4 aFS, bit 3:0 aODR.
// aFS = 010: ±8 g, 4096 LSB per g. aODR = 0011: 940 Hz när gyrot också är på.
// Skalan står i sensorlasning.h (ACC_PER_LSB) och ska följa med om aFS ändras.
constexpr uint8_t CTRL2_VARDE = (0b010 << 4) | 0b0011;

// CTRL3 (0x04): bit 6:4 gFS, bit 3:0 gODR.
// gFS = 110: ±1024 grader/s, 32 LSB per grad/s. gODR = 0011: 940 Hz.
// Skalan står i sensorlasning.h (GYRO_PER_LSB).
constexpr uint8_t CTRL3_VARDE = (0b110 << 4) | 0b0011;

// CTRL5 (0x06): bit 6:5 gLPF_MODE, bit 4 gLPF_EN, bit 2:1 aLPF_MODE, bit 0 aLPF_EN.
// Läge 00 = 2,66 % av ODR, cirka 25 Hz vid 940 Hz. Båda filtren på.
// Det tar bort det som är snabbare än vad 100 läsningar per sekund hinner se.
constexpr uint8_t CTRL5_VARDE = (0b00 << 5) | (1 << 4) | (0b00 << 1) | 1;

// CTRL7 (0x08): bit 6 sys_hs, bit 1 gEN, bit 0 aEN. Samma värde som Waveshare
// skriver i setState(sensor_running). Bit 7 (syncSmpl) är 0: sensorn låser
// inte registren medan de läses. Se sensorlasning.h, Halvlästa värden.
constexpr uint8_t CTRL7_PA = 0x43;

constexpr uint8_t REG_CTRL1 = QMI8658_CTRL1;   // 0x02
constexpr uint8_t REG_CTRL2 = QMI8658_CTRL2;   // 0x03
constexpr uint8_t REG_CTRL3 = QMI8658_CTRL3;   // 0x04
constexpr uint8_t REG_CTRL5 = QMI8658_CTRL5;   // 0x06
constexpr uint8_t REG_CTRL7 = QMI8658_CTRL7;   // 0x08
constexpr uint8_t REG_AX_L = QMI8658_AX_L;     // 0x35, sedan AY, AZ, GX, GY, GZ till 0x40

// I vila ska accelerationen vara cirka 1 g. Utanför de här gränserna är något
// annat än väntat: ±4 g skulle ge 2,0 och ±16 g skulle ge 0,5.
constexpr float VILA_MINST = 0.6f;
constexpr float VILA_MEST = 1.4f;

// Läser antal register i följd från reg på adressen adr. Samma anrop som i
// Waveshares I2C_Read, men felen märks och ingenting skrivs ut. I2C_Read
// svarar att det gick bra också när sensorn inte lämnar några byte, och
// fyller då på med 0xFF.
bool lasFran(uint8_t adr, uint8_t reg, uint8_t *ut, size_t antal) {
  Wire.beginTransmission(adr);
  Wire.write(reg);
  if (Wire.endTransmission(true) != 0) return false;
  if (Wire.requestFrom(adr, antal) != antal) return false;
  for (size_t i = 0; i < antal; ++i) ut[i] = static_cast<uint8_t>(Wire.read());
  return true;
}

// Ett register. Svarar 0xFF om läsningen misslyckas.
uint8_t las8(uint8_t reg) {
  uint8_t v = 0xFF;
  if (!lasFran(Device_addr, reg, &v, 1)) return 0xFF;
  return v;
}

// Svarar en QMI8658 på adressen?
bool finnsPa(uint8_t adr) {
  uint8_t id = 0;
  return lasFran(adr, QMI8658_WHO_AM_I, &id, 1) && id == WHO_AM_I_VARDE;
}

// Låg byte först: AX_L ligger på den lägre adressen, och så läser också
// Waveshares exempel. Stämmer inte det märks det i kontrollen vid start.
int16_t tal16(const uint8_t *b) {
  return static_cast<int16_t>(static_cast<uint16_t>(b[0]) | (static_cast<uint16_t>(b[1]) << 8));
}

}  // namespace

uint8_t adress() { return Device_addr; }

bool start() {
  // Sensorn söks på båda adresserna innan Waveshares drivrutin får starta den.
  // Annars skriver drivrutinen en felrad för varje register när sensorn saknas.
  uint8_t adr = QMI8658_L_SLAVE_ADDRESS;
  if (!finnsPa(adr)) {
    adr = QMI8658_H_SLAVE_ADDRESS;
    if (!finnsPa(adr)) {
      Serial.println("Ingen rörelsesensor: QMI8658 svarar inte på 0x6B eller 0x6A. Lo känner bara pekytan.");
      return false;
    }
  }

  // Waveshares start: adress 0x6B, CTRL1 med automatisk adressökning, CTRL7 på.
  QMI8658_Init();
  if (adr != QMI8658_L_SLAVE_ADDRESS) {
    // Waveshares start gick till fel adress. Gör om den på rätt.
    Device_addr = adr;
    setState(sensor_running);
  }

  // Sensorerna av medan inställningarna skrivs (databladet, avsnitt om WoM och ODR).
  QMI8658_transmit(REG_CTRL7, 0x00);
  delay(2);
  QMI8658_transmit(REG_CTRL2, CTRL2_VARDE);
  QMI8658_transmit(REG_CTRL3, CTRL3_VARDE);
  QMI8658_transmit(REG_CTRL5, CTRL5_VARDE);
  QMI8658_transmit(REG_CTRL7, CTRL7_PA);
  delay(100);   // gyrot behöver 60 ms + 3/ODR för att starta (databladet, tabell 8)

  // Kontroll: i vila ska accelerationen vara cirka 1 g. Fem prov, så att ett
  // enstaka läsfel eller en stöt inte fäller sensorn.
  int rimliga = 0;
  float senaste = 0.0f;
  for (int i = 0; i < 5; ++i) {
    int16_t ra[6];
    if (lasRa(ra)) {
      sensorlasning::Prov p = sensorlasning::skala(ra);
      senaste = sqrtf(p.ax * p.ax + p.ay * p.ay + p.az * p.az);
      if (senaste > VILA_MINST && senaste < VILA_MEST) ++rimliga;
    }
    delay(10);
  }
  int tusendelar = static_cast<int>(senaste * 1000.0f + 0.5f);

  uint8_t c1 = las8(REG_CTRL1), c2 = las8(REG_CTRL2), c3 = las8(REG_CTRL3), c5 = las8(REG_CTRL5),
          c7 = las8(REG_CTRL7);
  if (rimliga == 0) {
    Serial.printf("Rörelsesensorn ger orimliga värden (%d,%03d g i vila, väntat cirka 1) och används inte. "
                  "CTRL1=%02X CTRL2=%02X CTRL3=%02X CTRL5=%02X CTRL7=%02X. Lo känner bara pekytan.\n",
                  tusendelar / 1000, tusendelar % 1000, c1, c2, c3, c5, c7);
    return false;
  }
  Serial.printf("Rörelsesensor QMI8658 på 0x%02X, revision 0x%02X. CTRL1=%02X CTRL2=%02X CTRL3=%02X CTRL5=%02X CTRL7=%02X. "
                "I vila %d,%03d g.\n",
                Device_addr, las8(QMI8658_REVISION_ID), c1, c2, c3, c5, c7, tusendelar / 1000, tusendelar % 1000);
  bool ok = c2 == CTRL2_VARDE && c3 == CTRL3_VARDE && c5 == CTRL5_VARDE && c7 == CTRL7_PA && (c1 & 0x40) != 0;
  if (!ok) Serial.println("VARNING: rörelsesensorns register blev inte som de skrevs. Se README.md.");
  return true;
}

bool lasRa(int16_t ra[6]) {
  uint8_t b[12];
  if (!lasFran(Device_addr, REG_AX_L, b, sizeof(b))) return false;
  for (int i = 0; i < 6; ++i) ra[i] = tal16(b + 2 * i);
  return true;
}

}  // namespace rorelsesensor
