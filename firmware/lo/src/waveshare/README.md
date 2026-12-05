# Waveshares drivrutiner

Filerna i den här mappen är hämtade från Waveshares officiella Arduino-exempel för ESP32-S3-Touch-LCD-1.46:

https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46/tree/main/examples/arduino/examples/LVGL_Arduino

Ingen fil är ändrad.

- Skärm, pekyta, I/O-expander och I2C (`Display_SPD2010`, `esp_lcd_spd2010`, `Touch_SPD2010`, `TCA9554PWR`, `I2C_Driver`): hämtade 2026-12-03, samma filer som i `firmware/display-test/src/waveshare/`. De används för att följa tillverkarens egen start av SPD2010, bakgrundsbelysningen, I/O-expandern och pekytan.
- Rörelsesensorn (`Gyro_QMI8658.cpp`, `Gyro_QMI8658.h`): kopierade 2026-12-05 från `firmware/sensor-test/src/waveshare/`, byte för byte. Där står källan: huvudgrenen vid commit `119d787`, hämtad 2026-12-04. De behöver inget externt bibliotek, bara `I2C_Driver`.

## Fel som kringgås utanför mappen

Beskrivna i `firmware/sensor-test/src/waveshare/README.md`. Kort:

- `setAccLPF` och `setGyroLPF` nollar hela CTRL5 (`&= !MASK` i stället för `&= ~MASK`). `setAccScale` och `setGyroScale` byter mätområde men inte skalan som används vid läsning. Därför skriver `../rorelsesensor.cpp` registren själv efter databladet, och skalan står i `../sensorlasning.h`.
- `I2C_Read` är deklarerad som `bool` men svarar `0` när det gick bra och `-1` (alltså `true`) vid fel, och märker inte när sensorn lämnar för få byte. `../rorelsesensor.cpp` läser därför sensorn med `Wire` direkt.
- `QMI8658_Init` skriver en felrad för varje register när sensorn saknas. `../rorelsesensor.cpp` letar därför efter sensorn innan den anropas.
- `QMI8658_CTRL9_Write` väntar utan slut på svar. Den används inte.
