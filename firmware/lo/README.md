# Lo, robotens firmware

Robotens eget program för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). I den här första versionen väljer Lo ansiktsuttryck själv: beteendemodellen från [beteendeskissen](../../docs/beteende-skiss.html) (förslag F3) styr ansiktet från [animeringstestet](../ansikte-test/README.md) (B30, B31).

Inga servon, inget Wi-Fi, ingen OTA och inget skydd än. Händelser som saknar sensor (knuff, lyft, skakning, vält) ges med tangenter i seriell monitor.

## Läget

- **Kompilerat** med PlatformIO 2026-12-04, utan varningar i projektets egna filer. Flash 6,5 % (426 596 byte), RAM 9,2 % (30 296 byte). Buffertarna för banden reserveras när programmet startar och räknas inte in i RAM-siffran.
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- **Provkört på en dator:**
  - Beteendemodellen mot skissens JavaScript: 55 396 steg i nio förlopp. Med double blir talen desamma som skissens (största avvikelse 6e-16). Med float, som på kortet, är största avvikelsen 1e-4, och två gånger passeras en tröskel en bild senare. Det väntade ur skissen stämmer: trött efter 84,6 s, sover efter 168 s, den fjärde petningen ger Skeptisk, den fjärde knuffen ger Gråter.
  - Ritningen: 60 000 bilder med slumpade händelser, styrkor och reaktioner. De ändrade raderna gav exakt samma bild som en hel omritning.
  - Klockan: trettio dygn i 30 bilder per sekund. Ansiktet hoppar med blicken och blinkar exakt lika efter trettio dygn som vid start. Se [Klockan](#klockan).
  - Bilder ritade av C++-koden ligger i [test/bilder/](test/bilder/). De är jämförda med skissen i en webbläsare.
- **Inte provat på kortet:** bildtakten, pekytans petning och klapp, tangenterna och hur ansiktet ser ut på den riktiga skärmen.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/lo` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
3. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`. Första bygget tar några minuter.
4. Öppna seriell monitor med **PlatformIO: Serial Monitor**.
5. Låt Lo vara i en minut och se att raderna kommer en gång per sekund.
6. Peta på skärmen några gånger med en sekund emellan. Lo blir nyfiken, sedan skeptisk.
7. Dra fingret fram och tillbaka över skärmen. Lo kisar nöjt.
8. Tryck `3` fyra gånger med en halv sekund emellan. Lo hoppar till och börjar till slut gråta.
9. Tryck `5`. Lo svettas, gråter sedan och blir lugn efter knappt en minut.
10. Tryck `f`. Tiden går 30 gånger fortare tills Lo sover, efter 6 till 8 sekunder. Peta sedan på skärmen så vaknar Lo.
11. Kopiera texten ur monitorn och klistra in den i chatten, med det du såg på skärmen.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Skärmen

- **Ett kort tryck** är en petning. Den räknas när fingret släpps, och fingret räknas som släppt efter 0,2 sekunder utan tryck.
- **Ett drag** över skärmen är en klapp, första gången efter 90 bildpunkter och sedan var 220:e.
- Blicken följer fingret så länge det ligger på skärmen.

## Tangenter i monitorn

Siffrorna följer knapparnas ordning i skissen.

| Tangent | Gör |
|---|---|
| `1` | Klapp |
| `2` | Petning |
| `3` | Knuff |
| `4` | Lyft. En gång till: ställ ner |
| `5` | Skakning |
| `6` | Välter. En gång till: res upp |
| `f` | Lämna ifred: modellens tid går 30 gånger fortare tills Lo sover. En gång till eller en händelse stänger av |
| `o` | Börja om: värdena nollställs |
| `h` | Visa hjälpen |

## Så läser du raderna

Varje händelse skrivs när den kommer:

```
Knuff. Lo hoppar till och ser sig om.
```

Och en rad per sekund:

```
Skeptisk   62% | pigg  0,91  humör -0,05  oro  0,00  nyfiken  0,12  tålamod  0,25 | ostörd 3 s | 30,0 bilder/s, arbete max 7,4 ms
```

Siffrorna i exemplet är påhittade.

| Fält | Betyder |
|---|---|
| Skeptisk 62% | Uttrycket som visas och hur starkt. Vaken, Sover och Förvånad efter vält har ingen styrka. `Förvånad hopp` betyder att Lo hoppar till just nu |
| pigg | Pigghet, 0 till 1. Under 0,5 blir Lo trött, vid 0,1 somnar Lo |
| humör | -1 till 1. Under -0,25 ledsen, under -0,5 tårar, över 0,2 glad |
| oro | 0 till 1. Över 0,3 orolig, över 0,5 svett |
| nyfiken | 0 till 1. Över 0,15 nyfiken. Kortlivad |
| tålamod | 0 till 1. Under 0,5 skeptisk. Kortlivat |
| ostörd | Tid sedan senaste händelsen |
| bilder/s | Hur många bilder som hanns med den sekunden. Ska vara 30 |
| arbete max | Längsta tiden för en bild den sekunden: pekyta, modell, ritning och sändning. Ska vara under 33,3 ms |

Trösklarna är skissens startvärden. De står i `src/beteende.h`.

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar kortet, håller takten, läser tangenter och pekyta, skriver raderna |
| `src/ansikte.h`, `src/ansikte.cpp` | Ansiktet. En kopia av animeringstestets ritkod med fyra tillägg: styrka, korta reaktioner, blick utifrån och byte utan blinkning |
| `src/beteende.h`, `src/beteende.cpp` | Beteendemodellen, en port av skissens modellblock. Alla tal står i `Konstanter` i `beteende.h` |
| `src/koppling.h`, `src/koppling.cpp` | Kopplar ihop modell och ansikte som skissens `tick`, `byt` och `hand`. Gör tryck och drag till petning och klapp |
| `src/waveshare/` | Waveshares drivrutiner, en oförändrad kopia av mappen i `firmware/display-test` |
| `test/` | Prov på datorn, se nedan |

`ansikte`, `beteende` och `koppling` har ingen Arduino-kod, så de går att provköra på en dator.

## Ansiktet utifrån

Det här kan resten av firmwaren använda, till exempel `rorelse` senare (B10):

- `framat(t, dt)`: klockan, en gång per bild. Se [Klockan](#klockan).
- `valj(uttryck, t, blinka)`: byt uttryck med eller utan blinkning.
- `sattStyrka(s)`: formen blandas mellan Vaken och uttrycket. Rytmen (blick, blinkningar, andning) följer uttrycket från 0,5. Trött nickar till över 0,6.
- `tarar(på)` och `svett(på)`: slås på av modellen, inte av uttrycket.
- `hoppaTill`, `kisaNojt`, `tittaDit`: korta reaktioner ovanpå uttrycket.
- `blickMal(på, x, y)`: blickens mål utifrån. Utan mål hoppar blicken av sig själv. Ett finger går före målet.
- `blickNu` och `blickensMal`: var blicken är och vart den är på väg, i bildpunkter från viloläget (x ±24, y ±15).

## Prov på datorn

Kräver `g++` och `node`. Bilderna kräver också Python med Pillow.

1. Öppna en terminal i `firmware/lo/test`.
2. Kör `make`. Det bygger och kör tre prov:
   - **Modellen mot skissen.** `modell-prov.js` plockar ut blocket mellan `MODELL-START` och `MODELL-SLUT` ur `docs/beteende-skiss.html` och kör samma förlopp genom det och genom C++-modellen, byggd med double och med float. Alla värden, valt uttryck, styrka och text jämförs efter varje steg. Sist kontrolleras det som väntas ur skissen. Ändras skissens modell syns det här.
   - **Ritningen.** `ritning-prov.cpp` kör 2 × 30 000 bilder och jämför de ändrade raderna med en hel omritning efter varje bild. Klockan går ett varv i varje del.
   - **Klockan.** `klocka-prov.cpp` låter klockan gå i trettio dygn och kör sedan ansiktet i 1100 sekunder vid start och efter trettio dygn. Se [Klockan](#klockan).
3. Kör `make bilder` för att rita om bilderna i `test/bilder/`. Behöver `python3` inte ha Pillow: `make bilder PYTHON=<python med Pillow>`.

`make rent` tar bort byggfilerna i `test/build/`.

| Bild | Visar |
|---|---|
| `uttryck.png` | Alla elva uttryck i full styrka, 1,1 sekunder efter bytet |
| `styrka.png` | Nyfiken, Glad, Skeptisk, Trött och Gråter i styrka 30, 60 och 100 % |
| `reaktioner.png` | Hoppa till och kisa nöjt, bild för bild |

## Skillnader mot skissen

- **Talen som står direkt i skissens kod** har fått namn och ligger i samma struct som `K`, till exempel `klappHumor = 0.22` och `oroTauLuft = 1.2`. Värdena är desamma.
- **Tiden utan händelse** räknas alltid i double, så att den håller i dagar. Övriga tal är float på kortet. Det är en double-addition per bild, inget som körs per rad eller bildpunkt.
- **Ansiktets klocka** går ett varv var 1024:e sekund. Skissen har ingen sådan gräns, eftersom JavaScript räknar i double.
- **Ansiktet ler inte längre när fingret släpps,** som i animeringstestet. I skissen kommer leendet bara efter en klapp, och så gör Lo här.
- **Pratar och Lyssnar** finns kvar i ansiktet men väljs inte av modellen.

## Klockan

Ansiktets tid räknas i float, eftersom kortet räknar double i programvara och ritningen använder tiden ofta. Float har 24 bitars noggrannhet. Efter ett dygn är steget mellan två tal cirka 8 ms, och vid 2^20 sekunder, cirka tolv dygn, är det 0,125 s. Då avrundas en bild på 33 ms bort och klockan står still: Lo slutar blinka och blicken fryser.

Därför går klockan ett varv var 1024:e sekund (`ansikte::KLOCKVARV`). `ansikte::framat(t, dt)` lägger till tiden, och när klockan når 1024 dras 1024 av, både från klockan och från alla tider ansiktet har sparat (`ansikte::flyttaTiden`). Ansiktet använder bara skillnader mellan tider, så rörelserna blir desamma. Klockan håller sig mellan 0 och 1024 sekunder, där steget är högst 0,12 ms. En sparad tid längre bak än 100 sekunder betyder bara "länge sedan" och stannar där.

Beteendemodellen räknar med dt och påverkas inte. Tiden utan händelse är double, se ovan.

Provet `klocka-prov.cpp`, 2026-12-04:

| | Hopp med blicken | Bilder på väg per hopp | Blinkningar | Bilder slutna per blinkning | Klockan stilla |
|---|---|---|---|---|---|
| Start, 1100 s | 690 | 1,72 | 529 | 2,12 | 0 bilder |
| Efter 30 dygn, 1100 s | 690 | 1,72 | 529 | 2,12 | 0 bilder |
| Float utan varv, efter 30 dygn | 80 | 198,72 | 10 | 195,00 | 31 456 av 31 560 bilder |

Klockan med varv gick som dt i alla cirka 74 miljoner bilder, med högst 0,06 ms fel. Utan varv stannade klockan efter cirka tolv dygn, vid 1 066 031 sekunder.

