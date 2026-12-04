// Rörelsesensorn QMI8658C. Se rorelsesensor.h.
//
// Källor för varje värde:
// - I2C-adress 0x6B: Waveshares Gyro_QMI8658.h (QMI8658_L_SLAVE_ADDRESS) och
//   QMI8658_Init(). Databladet: 0x6B när SA0 är låg, annars 0x6A. Schemat går
//   inte att läsa för SA0, så båda provas och identiteten kontrolleras.
// - Register och bitar: QMI8658C datasheet Rev 0.9 (QST, 2022), avsnitt 5.3
//   till 5.4 och tabellerna 25 och 26, samt registernamnen i Gyro_QMI8658.h.
// - I2C-bussen (GPIO11 SDA, GPIO10 SCL): Waveshares I2C_Driver.h.

#include "rorelsesensor.h"

#include <Arduino.h>

#include "waveshare/Gyro_QMI8658.h"
#include "waveshare/I2C_Driver.h"

// Waveshares drivrutin har adressen i en global variabel.
extern uint8_t Device_addr;

namespace rorelsesensor {

namespace {

constexpr uint8_t WHO_AM_I_VARDE = 0x05;   // databladet, tabell 25

// CTRL2 (0x03): bit 6:4 aFS, bit 3:0 aODR.
// aFS = 010: ±8 g, 4096 LSB per g. aODR = 0011: 940 Hz när gyrot också är på.
constexpr uint8_t CTRL2_VARDE = (0b010 << 4) | 0b0011;
constexpr float ACC_PER_LSB = 1.0f / 4096.0f;

// CTRL3 (0x04): bit 6:4 gFS, bit 3:0 gODR.
// gFS = 110: ±1024 grader/s, 32 LSB per grad/s. gODR = 0011: 940 Hz.
constexpr uint8_t CTRL3_VARDE = (0b110 << 4) | 0b0011;
constexpr float GYRO_PER_LSB = 1.0f / 32.0f;

// CTRL5 (0x06): bit 6:5 gLPF_MODE, bit 4 gLPF_EN, bit 2:1 aLPF_MODE, bit 0 aLPF_EN.
// Läge 00 = 2,66 % av ODR, cirka 25 Hz vid 940 Hz. Båda filtren på.
// Det tar bort det som är snabbare än vad 100 läsningar per sekund hinner se.
constexpr uint8_t CTRL5_VARDE = (0b00 << 5) | (1 << 4) | (0b00 << 1) | 1;

// CTRL7 (0x08): bit 6 sys_hs, bit 1 gEN, bit 0 aEN. Samma värde som Waveshare
// skriver i setState(sensor_running).
constexpr uint8_t CTRL7_PA = 0x43;

constexpr uint8_t REG_CTRL1 = QMI8658_CTRL1;   // 0x02
constexpr uint8_t REG_CTRL2 = QMI8658_CTRL2;   // 0x03
constexpr uint8_t REG_CTRL3 = QMI8658_CTRL3;   // 0x04
constexpr uint8_t REG_CTRL5 = QMI8658_CTRL5;   // 0x06
constexpr uint8_t REG_CTRL7 = QMI8658_CTRL7;   // 0x08
constexpr uint8_t REG_AX_L = QMI8658_AX_L;     // 0x35, sedan AY, AZ, GX, GY, GZ till 0x40

uint8_t las8(uint8_t reg) { return QMI8658_receive(reg); }

int16_t tal16(const uint8_t *b) {   // låg byte först (CTRL1 bit 5 BE = 0)
  return static_cast<int16_t>(static_cast<uint16_t>(b[0]) | (static_cast<uint16_t>(b[1]) << 8));
}

}  // namespace

uint8_t adress() { return Device_addr; }

bool start() {
  // Waveshares start: adress 0x6B, CTRL1 med automatisk adressökning, CTRL7 på.
  QMI8658_Init();

  uint8_t id = las8(QMI8658_WHO_AM_I);
  if (id != WHO_AM_I_VARDE) {
    Serial.printf("# Rörelsesensorn svarar 0x%02X på 0x%02X. Provar 0x%02X.\n", id, Device_addr,
                  QMI8658_H_SLAVE_ADDRESS);
    Device_addr = QMI8658_H_SLAVE_ADDRESS;
    id = las8(QMI8658_WHO_AM_I);
    if (id != WHO_AM_I_VARDE) {
      Serial.printf("# FEL: ingen QMI8658 på 0x6B eller 0x6A (WHO_AM_I 0x%02X, väntat 0x05).\n", id);
      return false;
    }
    // Waveshares start gick till fel adress. Gör om den på rätt.
    QMI8658_Init();
  }

  // Sensorerna av medan inställningarna skrivs (databladet, avsnitt om WoM och ODR).
  QMI8658_transmit(REG_CTRL7, 0x00);
  delay(2);
  QMI8658_transmit(REG_CTRL2, CTRL2_VARDE);
  QMI8658_transmit(REG_CTRL3, CTRL3_VARDE);
  QMI8658_transmit(REG_CTRL5, CTRL5_VARDE);
  QMI8658_transmit(REG_CTRL7, CTRL7_PA);
  delay(100);   // gyrot behöver 60 ms + 3/ODR för att starta (databladet, tabell 8)

  uint8_t c1 = las8(REG_CTRL1), c2 = las8(REG_CTRL2), c3 = las8(REG_CTRL3), c5 = las8(REG_CTRL5),
          c7 = las8(REG_CTRL7);
  Serial.printf("# Rörelsesensor QMI8658 på 0x%02X, revision 0x%02X. CTRL1=%02X CTRL2=%02X CTRL3=%02X CTRL5=%02X CTRL7=%02X\n",
                Device_addr, las8(QMI8658_REVISION_ID), c1, c2, c3, c5, c7);
  bool ok = c2 == CTRL2_VARDE && c3 == CTRL3_VARDE && c5 == CTRL5_VARDE && (c1 & 0x40) != 0;
  if (!ok) Serial.println("# VARNING: registren blev inte som de skrevs. Se README.md.");
  Serial.println("# Mätområde ±8 g och ±1024 grader/s, 940 Hz i sensorn, lågpass cirka 25 Hz.");
  return true;
}

bool las(Prov *p) {
  uint8_t b[12];
  // Waveshares I2C_Read svarar 0 när det gick bra och -1 (alltså true) vid fel.
  if (I2C_Read(Device_addr, REG_AX_L, b, sizeof(b))) return false;
  p->ax = tal16(b + 0) * ACC_PER_LSB;
  p->ay = tal16(b + 2) * ACC_PER_LSB;
  p->az = tal16(b + 4) * ACC_PER_LSB;
  p->gx = tal16(b + 6) * GYRO_PER_LSB;
  p->gy = tal16(b + 8) * GYRO_PER_LSB;
  p->gz = tal16(b + 10) * GYRO_PER_LSB;
  return true;
}

}  // namespace rorelsesensor
