// Rörelsesensorn QMI8658C på skärmkortet.
//
// Startas med Waveshares drivrutin (waveshare/Gyro_QMI8658.cpp, oförändrad).
// Sedan skrivs mätområde, takt och lågpassfilter direkt i registren, efter
// databladet, och mätvärdena läses och skalas här. Skälet står i README.md:
// Waveshares filer nollställer CTRL5 och följer inte med när mätområdet byts.

#pragma once

#include <stdint.h>

namespace rorelsesensor {

struct Prov {
  float ax, ay, az;   // g
  float gx, gy, gz;   // grader per sekund
};

// Startar sensorn och skriver vad som hände i seriell monitor. Svarar false
// om sensorn inte svarar med rätt identitet.
bool start();

// Läser ett prov. Svarar false om läsningen misslyckades.
bool las(Prov *p);

uint8_t adress();

}  // namespace rorelsesensor
