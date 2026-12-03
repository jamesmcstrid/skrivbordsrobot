# Skrivbordsrobot

En liten robot som står på skrivbordet. Den har en rund skärm som ansikte, kan vrida och luta huvudet och har ett 3D-printat skal.

## Mål

1. Ansikte på skärmen som blinkar och tittar runt.
2. Huvudet vrids och lutas med två servon.
3. Reagerar på beröring, rörelse och på sikt ljud.

## Hårdvara

- Waveshare ESP32-S3-Touch-LCD-1.46: rund 1,46" skärm (412x412), pekyta, rörelsesensor, mikrofon och högtalarutgång.
- Två MG90S: vridning (i kroppen, långsidan framåt-bakåt), lutning (i mitten av huvudet, med en tryckt axel ut till gaffeln).
- Drivs med USB-C, 5 V 3 A från väggen, via sockeln. Inget batteri. Kortet uppdateras via Wi-Fi (OTA).

Inköpslista med status: [docs/bom.md](docs/bom.md).

## Uppbyggnad

| Del | Innehåll |
|---|---|
| Huvud | Cirka Ø 60 mm. Skärmkort i frontringen, lutservo i mitten bakom kortet, Wago och kondensator, öppningar för mikrofon och högtalare |
| Krage och gaffel | Halvring med avtagbara poddlock, tryckt axel i vänster podd och M3-skruv i höger, kabelslits bredvid axeln |
| Kropp | Cirka 38 × 38 mm i ett stycke, rumpan står plant på sockeln. Vridservo med långsidan framåt-bakåt, lagerring med styrkant mot kragen |
| Sockel | Cirka 250 g stål, gummifötter, Wago 221-klämmor, kondensator, Schottky-diod till kortet, USB-C-uttag med skruvplint bak |

## Mjukvara

PlatformIO med Arduino-ramverket och LVGL för ansiktet. Servona styrs direkt från ESP32 med PWM (LEDC).

## Mappar

| Sökväg | Innehåll |
|---|---|
| `docs/` | Inköpslista, beslut, bygglogg och testguider |
| `hardware/skal/` | build123d-skript och STL för skalet |
| `firmware/servo-test/` | Testprogram för servona |
| `firmware/display-test/` | Testprogram för skärm och pekyta |

## Testguider

- [Testbänk för servon](docs/testbank.html)
- [Testbänk för displayen](docs/display-test.html)
