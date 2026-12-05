// Rörelsesensorn QMI8658C på skärmkortet.
//
// Startas med Waveshares drivrutin (waveshare/Gyro_QMI8658.cpp, oförändrad).
// Sedan skrivs mätområde, takt och lågpassfilter direkt i registren, efter
// databladet, och mätvärdena läses och skalas här. Skälet står i
// firmware/sensor-test/README.md: Waveshares filer nollställer CTRL5 och
// följer inte med när mätområdet byts.
//
// Filen kommer från firmware/sensor-test. Ändrat här: sensorn söks innan
// Waveshares drivrutin startar den, läsfel märks, värdena kontrolleras vid
// start, och provet läses oskalat (lasRa) så att sensorlasning kan laga
// halvlästa värden. Skalan ligger i sensorlasning.h. Se README.md.

#pragma once

#include <stdint.h>

namespace rorelsesensor {

// Startar sensorn och skriver en rad i seriell monitor om hur det gick.
// Svarar false om sensorn inte svarar med rätt identitet, eller om den ger
// orimliga värden. Då ska den inte läsas.
bool start();

// Läser ett prov som sensorn ger det: ax, ay, az, gx, gy, gz i sensorns steg.
// Svarar false om läsningen misslyckades.
bool lasRa(int16_t ra[6]);

uint8_t adress();

}  // namespace rorelsesensor
