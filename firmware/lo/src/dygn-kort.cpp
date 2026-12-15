// dygn-kort: klockan på kortet. Se dygn-kort.h.
//
// Arduino-ESP32 3.1.1, cores/esp32/esp32-hal-time.c: configTzTime() startar
// SNTP med upp till tre servrar och sätter tidszonen (setenv TZ, tzset).
// Sedan ger time() och localtime_r() lokal tid.

#include "dygn-kort.h"

#include <Arduino.h>
#include <stdio.h>
#include <time.h>

namespace dygnkort {

namespace {

// Före den här tiden (2023-11-14) är klockan inte ställd: kortet börjar på 1970.
constexpr time_t TIDIGAST = 1700000000;

bool startad = false;
time_t forra = 0;          // senaste sekunden som räknades om
struct tm lokal = {};      // lokal tid för den sekunden

bool las() {
  time_t t = time(nullptr);
  if (t < TIDIGAST) return false;
  if (t != forra) {   // räkna om en gång per sekund, inte varje bild
    forra = t;
    localtime_r(&t, &lokal);
  }
  return true;
}

}  // namespace

bool tick(bool uppe) {
  if (startad || !uppe) return false;
  configTzTime(TIDSZON, SERVER_1, SERVER_2);
  startad = true;
  return true;
}

bool nu(float *sekunder, uint32_t *dag) {
  if (!las()) {
    if (sekunder != nullptr) *sekunder = -1.0f;
    if (dag != nullptr) *dag = 0;
    return false;
  }
  if (sekunder != nullptr) *sekunder = static_cast<float>(lokal.tm_hour * 3600 + lokal.tm_min * 60 + lokal.tm_sec);
  if (dag != nullptr) *dag = static_cast<uint32_t>(lokal.tm_year + 1900) * 1000u + static_cast<uint32_t>(lokal.tm_yday + 1);
  return true;
}

void text(char *buf, size_t n) {
  if (buf == nullptr || n == 0) return;
  if (!las()) {
    snprintf(buf, n, "inte ställd");
    return;
  }
  snprintf(buf, n, "%04d-%02d-%02d %02d.%02d.%02d", lokal.tm_year + 1900, lokal.tm_mon + 1, lokal.tm_mday, lokal.tm_hour,
           lokal.tm_min, lokal.tm_sec);
}

}  // namespace dygnkort
