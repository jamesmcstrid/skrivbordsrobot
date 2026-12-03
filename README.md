# Skrivbordsrobot

En liten robot som står på skrivbordet. Den har en rund skärm som ansikte, kan vrida och luta huvudet och har ett 3D-printat skal.

## Mål

1. Ansikte på skärmen som blinkar och tittar runt.
2. Huvudet vrids och lutas med två servon.
3. Reagerar på beröring, rörelse och på sikt ljud.

## Hårdvara

- Waveshare ESP32-S3-Touch-LCD-1.46: rund 1,46" skärm (412x412), pekyta, rörelsesensor, mikrofon och högtalarutgång.
- Två MG90S: vridning (i kroppen, långsidan framåt-bakåt), lutning (i mitten av huvudet, med en hålig tryckt axel ut till gaffeln).
- Drivs med 5 V och minst 2 A från en USB-laddare, genom en fast kabel bak i sockeln. Inget batteri. Kortet uppdateras via Wi-Fi (OTA). Dator och väggadapter kopplas inte in samtidigt.

Inköpslista med status: [docs/bom.md](docs/bom.md). Granskning och byggplan för v1: [docs/granskning-v1.md](docs/granskning-v1.md). Checklista för färdig: [docs/fardig-v1.md](docs/fardig-v1.md).

## Uppbyggnad

| Del | Innehåll |
|---|---|
| Huvud | Cirka Ø 60 mm. Skärmkort i frontringen, lutservo i mitten bakom kortet med långsidan nedåt, en Wago för lutservots signal, öppningar för mikrofon och högtalare |
| Krage och gaffel | Halvring, hålig tryckt axel i vänster podd och M2-tapp i höger, kabelslits bredvid axeln |
| Kropp | Cirka 38 × 38 mm i ett stycke, rumpan står plant på sockeln. Vridservo med långsidan framåt-bakåt som bär huvudets vikt, styrring med spel mot kragen |
| Sockel | 76 × 104 × 16 mm. Viktfack fram med cirka 250 g stål, gummifötter, tre Wago 221-klämmor, Schottky-diod till kortet, kondensator, fast strömkabel bak |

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
- [Sprängskiss över hela bygget](docs/sprangskiss.html)
