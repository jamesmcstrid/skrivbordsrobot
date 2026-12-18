# Skrivbordsrobot

En liten robot som står på skrivbordet. Den har en rund skärm som ansikte, kan vrida och luta huvudet och har ett 3D-printat skal.

## Mål

1. Ansikte på skärmen som blinkar och tittar runt.
2. Huvudet vrids och lutas med två servon.
3. Reagerar på beröring, rörelse och på sikt ljud.

## Hårdvara

- Waveshare ESP32-S3-Touch-LCD-1.46: rund 1,46" skärm (412x412), pekyta, rörelsesensor, mikrofon och högtalarutgång.
- Två MG90S: vridning (i kroppen, långsidan framåt-bakåt), lutning (i mitten av huvudet, med en hålig tryckt axel ut till gaffeln).
- Drivs med 5 V och minst 2 A från en USB-laddare, genom en fast kabel i plattans sida. Inget batteri. Kortet uppdateras via Wi-Fi (OTA). Dator och väggadapter kopplas inte in samtidigt.

Inköpslista med status: [docs/bom.md](docs/bom.md). Granskning och byggplan för v1: [docs/granskning-v1.md](docs/granskning-v1.md). Checklista för färdig: [docs/fardig-v1.md](docs/fardig-v1.md). Form och färg: [docs/formgivning.md](docs/formgivning.md).

## Uppbyggnad

| Del | Innehåll |
|---|---|
| Huvud | Ljust klot, Ø 62 mm. Skärmkortet skruvas bakifrån, frontringen är en täckring. Lutservo i mitten bakom kortet med långsidan nedåt, nackgaller för högtalaren, mikrofonhål på undersidan |
| Krage och bygel | Bruna. Halvring med runda poddar som egna delar, hålig tryckt axel i vänster podd och M2-tapp i höger, kabelslits bredvid axeln |
| Kropp | 38 × 43,5 × 28 mm i ett stycke, rak mage och rund rygg, står plant på plattan. Vridservo med långsidan framåt-bakåt som bär huvudets vikt, styrring med spel mot kragen. Lödda skarvar, Schottky-diod till kortet och kondensator bredvid servot |
| Platta | 76 × 120 × 9 mm. Tre bitar plattjärn, cirka 290 g, gummifötter, fast strömkabel in på Los högra sida |

## Mjukvara

PlatformIO med Arduino-ramverket. Ansiktet ritas med egen kod, rad för rad, utan LVGL (B31). Servona styrs direkt från ESP32 med PWM (LEDC).

## Mappar

| Sökväg | Innehåll |
|---|---|
| `docs/` | Inköpslista, beslut, bygglogg och testguider |
| `hardware/skal/` | build123d-skript och STL för skalet |
| `firmware/servo-test/` | Testprogram för servona |
| `firmware/display-test/` | Testprogram för skärm och pekyta |
| `firmware/ansikte-test/` | Testprogram för ansiktet i rörelse, mäter bilder per sekund |
| `firmware/lo/` | Robotens firmware: ansiktet och huvudets två servon styrda av beteendemodellen, med händelser från pekytan och rörelsesensorn, säkert läge, statusring, uppdatering via Wi-Fi och släckt läge med tre tryck på skärmen. Tar emot korta bud över Wi-Fi (någon väntar på dig, klart, gick bra, gick fel), har dygnsrytm och minns hur den har blivit behandlad |
| `firmware/sensor-test/` | Loggprogram för rörelsesensor och pekyta, och modulen `sinnen` |
| `firmware/text-test/` | Testprogram för text på skärmen, tre typsnitt att välja mellan |
| `firmware/ljud-test/` | Testprogram som spelar lätena |
| `firmware/rorelse-test/` | Rörelsetest på servobänken: kopior av modulerna `servo` och `rorelse` från `firmware/lo` |
| `firmware/skydd-test/` | Testprogram för skydd och nät: omstarter, säkert läge, uppdatering via Wi-Fi |
| `firmware/mikrofon-test/` | Testprogram som visar mikrofonens ljudnivå, för att prova mikrofonhålet |

## Testguider

- [Testbänk för servon](docs/testbank.html)
- [Kopplingsschema för bordet, etapp 3](docs/kopplingsschema.html)
- [Testbänk för displayen](docs/display-test.html)
- [Animeringstest för ansiktet](firmware/ansikte-test/README.md)
- [Sprängskiss över hela bygget](docs/sprangskiss.html). Visar formen efter B23 till B29
- [Formskisser](docs/formskisser.html)
- [Ansiktet i rörelse, skiss](docs/ansikte-skiss.html)
- [Beteendet och huvudets rörelse, skiss](docs/beteende-skiss.html)
- [Lo, robotens firmware](firmware/lo/README.md)
- [Sensortest för rörelse och beröring](firmware/sensor-test/README.md)
- [Texttest med tre typsnitt](firmware/text-test/README.md)
- [Ljudtest för lätena](firmware/ljud-test/README.md)
- [Lätena, skiss](docs/laten-skiss.html)
- [Lo på telefonens rygg, skiss](docs/ryggskarm-skiss.html). Förslag F5
- [Rörelsetest på servobänken](firmware/rorelse-test/README.md)
- [Skyddstest: säkert läge och uppdatering via nätet](firmware/skydd-test/README.md)
- [Mikrofontest för mikrofonhålet](firmware/mikrofon-test/README.md)
- [Testbit v3, provanvisning](hardware/skal/README.md)

## Licens

[Apache 2.0](LICENSE). Du får använda, ändra och dela allt, också i sådant som säljs, om licensen och [NOTICE](NOTICE) följer med.

Några filer kommer från andra och har egna villkor: Waveshares drivrutiner och modell av skärmkortet, och typsnitten (SIL OFL 1.1). Vilka filer det gäller står i [NOTICE](NOTICE).
