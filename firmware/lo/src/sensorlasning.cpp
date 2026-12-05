// sensorlasning: hur rörelsesensorn läses i Los slinga. Se sensorlasning.h.

#include "sensorlasning.h"

namespace sensorlasning {

Prov skala(const int16_t ra[6]) {
  Prov p;
  p.ax = ra[0] * ACC_PER_LSB;
  p.ay = ra[1] * ACC_PER_LSB;
  p.az = ra[2] * ACC_PER_LSB;
  p.gx = ra[3] * GYRO_PER_LSB;
  p.gy = ra[4] * GYRO_PER_LSB;
  p.gz = ra[5] * GYRO_PER_LSB;
  return p;
}

void Lasare::start(uint32_t nuUs) {
  nasta_ = nuUs;
  forraDags_ = nuUs;
  harDags_ = false;
  felIRad_ = 0;
  harForra_ = false;
  forraUs_ = nuUs;
  m_ = Matning();
}

bool Lasare::dags(uint32_t nuUs) {
  if (static_cast<int32_t>(nuUs - nasta_) < 0) return false;
  nasta_ += PERIOD_US;
  if (static_cast<int32_t>(nuUs - nasta_) > 0) nasta_ = nuUs + PERIOD_US;   // mer än en period efter: börja om härifrån
  if (harDags_) {
    uint32_t glapp = nuUs - forraDags_;
    if (glapp > m_.glappMaxUs) m_.glappMaxUs = glapp;
  }
  forraDags_ = nuUs;
  harDags_ = true;
  return true;
}

bool Lasare::misslyckad() {
  ++m_.lasfel;
  harForra_ = false;   // nästa prov har inget färskt att jämföras med
  if (felIRad_ >= TAPPAD_EFTER) return false;
  ++felIRad_;
  return felIRad_ == TAPPAD_EFTER;
}

int Lasare::misstankt(int i, int16_t v) const {
  const int32_t hopp = static_cast<int32_t>(v) - forra_[i];
  const int lag = static_cast<int>(static_cast<uint16_t>(v) & 0xFFu);   // den låga byten
  if (hopp > HALV_FRAN && hopp < HALV_TILL && lag >= 256 - HALV_NARA) return 1;
  if (hopp < -HALV_FRAN && hopp > -HALV_TILL && lag < HALV_NARA) return -1;
  return 0;
}

bool Lasare::misstankt(const int16_t ra[6]) const {
  if (!harForra_) return false;
  for (int i = 0; i < 6; ++i)
    if (misstankt(i, ra[i]) != 0) return true;
  return false;
}

int Lasare::lyckad(int16_t ra[6], const int16_t *igen, uint32_t nuUs) {
  ++m_.prov;
  if (igen != nullptr) ++m_.omlasningar;
  felIRad_ = 0;
  int lagade = 0;
  const bool jamfor = harForra_ && nuUs - forraUs_ <= GAMMALT_US;
  for (int i = 0; i < 6; ++i) {
    bool lagad = false, flyttad = false;
    const int m = jamfor ? misstankt(i, ra[i]) : 0;
    if (m != 0) {
      if (igen != nullptr && misstankt(i, igen[i]) == 0) {
        ra[i] = igen[i];   // den nya läsningen ser normal ut
        lagad = true;
      } else if (!lagadeForra_[i]) {
        const int32_t lagat = static_cast<int32_t>(ra[i]) - m * HALV_STEG;
        if (lagat >= -32768 && lagat <= 32767) {
          ra[i] = static_cast<int16_t>(lagat);
          lagad = flyttad = true;
        }
      }
    }
    if (lagad) ++lagade;
    forra_[i] = ra[i];
    lagadeForra_[i] = flyttad;   // bara flyttade värden spärrar nästa prov, se sensorlasning.h
  }
  forraUs_ = nuUs;
  harForra_ = true;
  m_.lagade += static_cast<uint32_t>(lagade);
  return lagade;
}

}  // namespace sensorlasning
