# Skrivbordsrobot

En liten robot som står på skrivbordet. Den har en rund skärm som ansikte, kan vrida och luta huvudet och har ett 3D-printat skal.

## Mål

1. Ansikte på skärmen som blinkar och tittar runt.
2. Huvudet vrids och lutas med två servon.
3. Reagerar på beröring, rörelse och på sikt ljud.

## Hårdvara

- Waveshare ESP32-S3-Touch-LCD-1.46: rund 1,46" skärm (412x412), pekyta, rörelsesensor, mikrofon och högtalarutgång.
- Två MG90S: vridning (i kroppen, vridet 90 grader), lutning (i huvudet).
- Drivs med USB-C, 5 V 2–3 A från väggen. Inget batteri.

Inköpslista med status: [docs/bom.md](docs/bom.md).

## Uppbyggnad

| Del | Innehåll |
|---|---|
| Huvud | Skärmkort (framsidan är skärmen), lutservo i bakhuvudet, servicelucka för USB-C, öppningar för mikrofon och högtalare |
| Krage och gaffel | Halvring med avtagbara poddlock, kopplar huvudet till vridservot, kabelslits bredvid axeln |
| Kropp | Vridservo (vridet 90 grader), lagerring med styrkant mot kragen |
| Sockel | Vikt, Wago 221-klämmor, elektrolytkondensator, USB-C-intag bak |

## Mjukvara

PlatformIO med Arduino-ramverket och LVGL för ansiktet. Servona styrs direkt från ESP32 med PWM (LEDC).

## Mappar

| Sökväg | Innehåll |
|---|---|
| `docs/` | Inköpslista, beslut, bygglogg |
| `hardware/skal/` | build123d-skript och STL för skalet |
| `firmware/` | PlatformIO-projektet |
