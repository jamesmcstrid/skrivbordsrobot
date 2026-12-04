# Waveshares drivrutiner

Filerna i den här mappen är oförändrade kopior ur Waveshares officiella Arduino-exempel för ESP32-S3-Touch-LCD-1.46:

https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46/tree/main/examples/arduino/examples/LVGL_Arduino

Hämtade 2026-12-04, från huvudgrenen vid commit `119d787` (senaste ändring av `Gyro_QMI8658.cpp`: commit `b60cadc`, 2026-11-27).

- `Gyro_QMI8658.cpp` och `Gyro_QMI8658.h`: drivrutinen för rörelsesensorn QMI8658C. Ny i repot. Den behöver inget externt bibliotek, bara `I2C_Driver`.
- Övriga filer: skärm, pekyta, I/O-expander och I2C. Byte för byte samma som i `firmware/ansikte-test/src/waveshare/` och `firmware/display-test/src/waveshare/`.

## Två fel i Gyro_QMI8658.cpp

Filerna är inte ändrade. Felen kringgås i `../rorelsesensor.cpp`, som skriver registren själv efter databladet.

- `setAccLPF` och `setGyroLPF` skriver `ctrl5 &= !MASK` i stället för `ctrl5 &= ~MASK`. `!` ger 0, så hela CTRL5 nollas. Den andra funktionen stänger därför av den förstas filter.
- `setAccScale` och `setGyroScale` byter mätområde i sensorn men inte skalan som `getAccelerometer` och `getGyroscope` räknar med. Skalan sätts bara i `QMI8658_Init`. Byts mätområdet efteråt blir värdena fel.

Dessutom: `I2C_Read` i `I2C_Driver.cpp` är deklarerad som `bool` men svarar `0` när det gick bra och `-1` (alltså `true`) vid fel.
