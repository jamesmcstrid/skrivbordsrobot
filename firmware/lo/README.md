# Lo, robotens firmware

Robotens eget program för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Lo väljer ansiktsuttryck själv: beteendemodellen från [beteendeskissen](../../docs/beteende-skiss.html) (förslag F3) styr ansiktet från [animeringstestet](../ansikte-test/README.md) (B30, B31). Händelserna kommer från modulen `sinnen`: petning och klapp från pekytan, knuff, lyft, skakning och vält från rörelsesensorn (B15, B16, B18).

Inga servon, inget Wi-Fi, ingen OTA och inget skydd än. Alla händelser går också att ge med tangenter i seriell monitor, utan att röra kortet.

`firmware/lo` är sedan 2026-12-05 hemmet för `sinnen`. Kopian i [sensortestet](../sensor-test/README.md) är kvar som den var och används för inspelningen.

## Läget

- **Sinnena inkopplade 2026-12-05. Inte kompilerat med PlatformIO.** Datorn där det skrevs saknar PlatformIO. Delarna utan Arduino-kod (`sinnen`, `sensorlasning`, `uppfattning`, `koppling`, `beteende`, `ansikte`) är byggda och provade på datorn med clang, `-Wall -Wextra`, utan varningar. `main.cpp` och `rorelsesensor.cpp` har aldrig kompilerats i den här formen. De använder bara anrop som finns i repots kompilerade program eller i källan till Arduino-ESP32 3.1.1 (`Wire.requestFrom(uint8_t, size_t)`, standardfrekvensen 100 kHz i `i2cInit`).
- Versionen före sinnena, committad 2026-12-04, var **kompilerad** med PlatformIO, utan varningar i projektets egna filer. Flash 6,5 % (426 596 byte), RAM 9,2 % (30 296 byte).
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- **Provkört på en dator:**
  - Sinnena i firmware/lo: 23 prov av `sinnen` med konstgjorda signaler, alla godkända med 50 olika brus. Se [Prov på datorn](#prov-på-datorn).
  - Takten: knuff, skakning, lyft och vält hittas i 20 av 20 körningar när sensorn läses som `main.cpp` gör, med uppskattade tider för varje del av slingan. Se [Takten](#takten).
  - Kedjan: elva förlopp från konstgjorda sensor- och pekvärden till uttrycket på skärmen, alla godkända med tio olika grunder. Fem minuters stillhet ger inga händelser.
  - Beteendemodellen mot skissens JavaScript: 55 396 steg i nio förlopp. Med double blir talen desamma som skissens (största avvikelse 9e-14 i körningen 2026-12-05, 6e-16 dagen före). Med float, som på kortet, är största avvikelsen 1e-4, och två gånger passeras en tröskel en bild senare. Det väntade ur skissen stämmer: trött efter 84,6 s, sover efter 168 s, den fjärde petningen ger Skeptisk, den fjärde knuffen ger Gråter.
  - Ritningen: 60 000 bilder med slumpade händelser, styrkor och reaktioner. De ändrade raderna gav exakt samma bild som en hel omritning.
  - Klockan: trettio dygn i 30 bilder per sekund. Ansiktet hoppar med blicken och blinkar exakt lika efter trettio dygn som vid start. Se [Klockan](#klockan).
  - Bilder ritade av C++-koden ligger i [test/bilder/](test/bilder/). De är jämförda med skissen i en webbläsare.
- **Inte provat på kortet:** bildtakten, sensorn, sinnena, pekytans petning och klapp, tangenterna och hur ansiktet ser ut på den riktiga skärmen.
- **Alla trösklar i `sinnen` är gissade.** De står i `src/sinnen.h` och är märkta GISSAT. De sätts efter inspelningen med sensortestet.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Ställ kortet upprätt med skärmen mot dig, stadigt mot något tungt, till exempel en bok. Lägg kabeln så att den inte drar i kortet.
2. Koppla skärmkortet till datorn med USB-C.
3. Öppna mappen `firmware/lo` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
4. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`. Första bygget tar några minuter. Blir det fel: kopiera hela felutskriften till chatten.
5. Öppna seriell monitor med **PlatformIO: Serial Monitor**. Rör inte kortet de första två sekunderna.
6. Läs raden om rörelsesensorn. Väntat: `Rörelsesensor QMI8658 på 0x6B, revision ... CTRL2=23 CTRL3=63 CTRL5=11 CTRL7=43. I vila 1,0.. g.` Står det `Ingen rörelsesensor` eller `orimliga värden` fungerar Lo ändå med pekytan. Gå vidare och skriv det i chatten.
7. Låt Lo vara i en minut och se att raderna kommer en gång per sekund, med 30 bilder per sekund.
8. Tryck `l`. Tio rader per sekund börjar med `Sensor`. Står det `redo` sist på raden är sensorn redo. Tryck `l` igen för att stänga av.
9. Peta på skärmen några gånger med en sekund emellan. Lo blir nyfiken, sedan skeptisk. Raderna säger `Peta (sinnen)`.
10. Dra fingret fram och tillbaka över skärmen. Lo kisar nöjt (`Klapp (sinnen)`).
11. Knacka med knogen i bordet cirka 10 cm från kortet, tre gånger med några sekunder emellan. Lo hoppar till (`Knuff (sinnen)`).
12. Lyft kortet lugnt, håll det i luften i tre sekunder och ställ tillbaka det upprätt. Lo hoppar till och blir orolig (`Lyft`, sedan `Ställ ner`).
13. Lyft kortet och skaka det i två sekunder. Ställ tillbaka. Lo svettas (`Lyft`, `Skaka`, `Ställ ner`).
14. Lägg kortet på sidan i tre sekunder och ställ upp det igen. Lo ser förvånad ut och gråter sedan (`Välter`, `Res upp`).
15. Hände något som inte skulle hända, eller inte hände det som skulle: tryck `l`, gör om det och titta på raderna `Stöt` och `Beröring`. De säger varför.
16. Tryck `3`, och `6` två gånger, för att prova tangenterna. Raderna säger `(tangent)`.
17. Kopiera texten ur monitorn och klistra in den i chatten, med det du såg på skärmen.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

Står kortet inte upprätt vid start lär sig sensorn fel läge som upprätt. Ställ det upprätt, vänta en sekund och tryck `u`.

## Skärmen

`sinnen` räknar petning och klapp (B18). Pekytan läses en gång per bild, högst var 30:e millisekund, som förut.

- **Ett kort tryck** är en petning. Den räknas när fingret släpps, och fingret räknas som släppt efter 0,12 sekunder utan tryck. Fingret får inte ha flyttat sig mer än 25 bildpunkter och inte legat kvar mer än 1 sekund.
- **Ett drag** över skärmen är en klapp, första gången efter 90 bildpunkter och sedan var 220:e. Draget räknas först när fingret lämnat en cirkel på 15 bildpunkter runt landningen, och sedan i steg om minst 6.
- Blicken följer fingret så länge det ligger på skärmen.

Skillnader mot hur `main.cpp` och `koppling` räknade före 2026-12-05:

| | Förut | Nu, i `sinnen` |
|---|---|---|
| Fingret släppt | 0,2 s utan tryck | 0,12 s utan tryck |
| Petning | varje tryck utan klapp, hur långt eller länge som helst | bara inom 1 s och 25 bildpunkter |
| Fingret vilar länge | petning när det släpps | ingenting |
| Drag på 25 till 90 bildpunkter | petning | ingenting |
| Drag | varje rörelse räknas, också darr | läget jämnas ut (0,03 s), darr inom 15 bildpunkter räknas inte, steg om minst 6 |
| Första klappen | efter 90 bildpunkter | efter cirka 105: 90 räknade plus darrcirkeln. Varje vändning kostar cirka 30 |
| Stöt i kortet av fingret | märktes inte | ingen knuff inom 0,3 s från en beröring |

Petning och klapp ger samma händelser i beteendet som förut, och Lo tittar inte bort efter dem, eftersom blicken redan följer fingret.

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
| `l` | Loggen över sensorn av och på, se nedan |
| `u` | Spara läget just nu som upprätt. Kortet ska stå upprätt och still |
| `h` | Visa hjälpen |

Tangenterna går direkt till beteendet, förbi `sinnen`. `4` och `6` växlar efter beteendets läge, så efter en tangent kan `sinnen` och beteendet vara oense om Lo är lyft eller ligger. Ett tryck till rättar det.

## Så läser du raderna

Varje händelse skrivs när den kommer, och varifrån:

```
Knuff (sinnen). Lo hoppar till och ser sig om.
Välter (tangent). Lo ligger ner och ser förvånad ut.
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

### Loggen över sensorn

Tangenten `l` slår på den. Tio gånger per sekund:

```
Sensor 84210 ms | a  0,151 -0,937  0,314 g | w    1,2   -0,7    0,0 grader/s | stöt 0,003 g | vrid   0,1 | vinkel   1,2 | stilla   3,4 s | skur - | vändningar 0 | redo
```

| Fält | Betyder |
|---|---|
| a | Acceleration på sensorns tre axlar, i g. I vila är längden 1 |
| w | Vinkelhastighet i grader per sekund, med gyrots nollpunkt kvar |
| stöt | Avvikelse från tyngdkraften. Över 0,025 g börjar en skur av rörelse, och en knuff kräver 0,04 g |
| vrid | Vridning med nollpunkten borttagen, grader per sekund |
| vinkel | Grader från upprätt. Över 60 i en halv sekund är en vält |
| stilla | Så länge Lo stått helt still. En knuff kräver 0,5 s stillhet före |
| skur | Pågående skur: längd, starkaste stöt och vridning. `-` utan skur |
| vändningar | Riktningsbyten den senaste sekunden. Fyra är en skakning |
| sist | `lär in nollpunkt och upprätt`, `redo`, `ingen sensor` eller `sensorn tappad`, och `lyft`, `ligger`, `skakar` och fingrets läge |

När en skur eller beröring är slut kommer en rad om vad den blev:

```
Stöt 86532 ms: 0,04 s, topp 0,061 g, vridning 0,1 grader: knuff
Stöt 90110 ms: 0,02 s, topp 0,031 g, vridning 0,0 grader: ingen knuff, för svag
Beröring 91200 ms: 0,15 s, 3 bildpunkter från landningen, drag 0: petning
```

Och en gång per sekund hur läsningen gick:

```
Sensorn: 99,8 prov/s, längsta glapp 14,2 ms, läsfel 0, omläsningar 0, lagade 0
```

`prov/s` ska vara cirka 100 och `längsta glapp` under 30 ms. `omläsningar` och `lagade` räknar halvlästa värden, se [Halvlästa värden](#halvlästa-värden).

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar kortet, håller takten, läser tangenter, pekyta och sensor, skriver raderna. Flaggan för servona (B15) |
| `src/ansikte.h`, `src/ansikte.cpp` | Ansiktet. En kopia av animeringstestets ritkod med fyra tillägg: styrka, korta reaktioner, blick utifrån och byte utan blinkning |
| `src/beteende.h`, `src/beteende.cpp` | Beteendemodellen, en port av skissens modellblock. Alla tal står i `Konstanter` i `beteende.h` |
| `src/koppling.h`, `src/koppling.cpp` | Kopplar ihop modell och ansikte som skissens `tick`, `byt` och `hand`. Låter blicken följa fingret |
| `src/sinnen.h`, `src/sinnen.cpp` | Pekyta och rörelsesensor blir händelser. Kopierad från `firmware/sensor-test`, se nedan |
| `src/rorelsesensor.h`, `src/rorelsesensor.cpp` | Startar QMI8658C och läser de sex talen. Kopierad från `firmware/sensor-test`, se nedan |
| `src/sensorlasning.h`, `src/sensorlasning.cpp` | När sensorn ska läsas, halvlästa värden och skalan. Ny |
| `src/uppfattning.h`, `src/uppfattning.cpp` | Kopplar sinnen till beteendet: råvärden in, händelser till kopplingen en gång per bild. Loggraderna. Ny |
| `src/waveshare/` | Waveshares drivrutiner. Se [src/waveshare/README.md](src/waveshare/README.md) |
| `test/` | Prov på datorn, se nedan |

Allt utom `main.cpp` och `rorelsesensor.cpp` saknar Arduino-kod och går att provköra på en dator.

### Varifrån sinnen och rorelsesensor kommer

Kopierade från `firmware/sensor-test/src/` 2026-12-04 och 2026-12-05. Ändrat här:

- **`sinnen`:**
  - Skälet till varje skur och beröring sparas för loggen (`Skur`, `Skurdom`, `Beroring`, `Beroringsdom`, `senasteSkur`, `senasteBeroring`), och `Lage` har fått den pågående skuren och antalet vändningar.
  - Tider som slår runt efter 24,9 dygn: gamla märken av finger och servo glöms efter 60 s, och gamla vändningar tas bort. Annars skulle ett gammalt märke se nytt ut igen och spärra knuff.
  - `knuffUppgang` (0,05 s, gissat): stillheten får ha brutits så kort före en skur. Sensorns eget filter gör stötens början mjuk, och ett prov kan hamna mellan gränsen för stilla (0,015 g) och aktiv (0,025 g). Originalet räknade då stöten som "inte stilla före", och ett knack på 0,20 g blev knuff i bara 16 av 20 körningar med filtret i provet av takten. Nu 20 av 20. Felet finns kvar i sensortestets kopia.
  - Vältvinkeln står bara i `Installningar::valtVinkel`, med en kommentar om att den är ett öppet beslut.
- **`rorelsesensor`:**
  - Sensorn söks på 0x6B och 0x6A innan Waveshares `QMI8658_Init` får starta den. Annars skriver drivrutinen en felrad för varje register när sensorn saknas.
  - Läsningen går genom `Wire` direkt och märker fel. Waveshares `I2C_Read` svarar att det gick bra också när sensorn inte lämnar några byte.
  - Fem prov vid start ska ge cirka 1 g. Annars används sensorn inte.
  - Talen lämnas oskalade (`lasRa`), så att halvlästa värden kan lagas. Skalan ligger i `sensorlasning.h`.
  - Raderna i monitorn börjar inte med `#`.

`Gyro_QMI8658.cpp` och `Gyro_QMI8658.h` i `src/waveshare/` är oförändrade kopior ur sensortestet. `I2C_Driver` och expandern används som förut.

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

Kräver `g++` och `node`. Bilderna kräver också Python med Pillow. På en Mac utan `g++`: `make CXX="clang++ -isysroot <sökväg till SDK>"`.

1. Öppna en terminal i `firmware/lo/test`.
2. Kör `make`. Det bygger och kör sex prov:
   - **Modellen mot skissen.** `modell-prov.js` plockar ut blocket mellan `MODELL-START` och `MODELL-SLUT` ur `docs/beteende-skiss.html` och kör samma förlopp genom det och genom C++-modellen, byggd med double och med float. Alla värden, valt uttryck, styrka och text jämförs efter varje steg. Sist kontrolleras det som väntas ur skissen. Ändras skissens modell syns det här.
   - **Ritningen.** `ritning-prov.cpp` kör 2 × 30 000 bilder och jämför de ändrade raderna med en hel omritning efter varje bild. Klockan går ett varv i varje del.
   - **Klockan.** `klocka-prov.cpp` låter klockan gå i trettio dygn och kör sedan ansiktet i 1100 sekunder vid start och efter trettio dygn. Se [Klockan](#klockan).
   - **Sinnen.** `sinnen-prov.cpp`: sensortestets prov av `sinnen` med konstgjorda signaler, och tre nya om tider som slår runt efter 25 dygn. 23 prov.
   - **Takten.** `takt-prov.cpp`: först `sensorlasning` för sig, sedan knuff, skakning, lyft och vält på tre sätt att läsa sensorn. Se [Takten](#takten).
   - **Kedjan.** `kedja-prov.cpp`: konstgjorda förlopp genom `uppfattning`, `sinnen`, `koppling`, `beteende` och `ansikte`, och uttrycket som syns. Se nedan.
3. Kör `make manga` för sinnen med 50 olika brus och kedjan med tio olika grunder.
4. Kör `make bilder` för att rita om bilderna i `test/bilder/`. Behöver `python3` inte ha Pillow: `make bilder PYTHON=<python med Pillow>`.

`make rent` tar bort byggfilerna i `test/build/`.

Takten och kedjan kör i en konstgjord värld, `test/varld.h`: Lo på bordet, i handen eller på sidan, ett finger, en modell av sensorn (940 nya värden per sekund, lågpass 25 Hz, brus ungefär dubbelt databladets, gyrots nollpunkt, sensorns steg och läsning byte för byte, så att halvlästa värden förekommer) och en kopia av slingan i `main.cpp` med uppskattade tider. Den upprätta riktningen ligger med flit så att en axel står exakt på en gräns mellan två höga byte.

Kedjan, 2026-12-05 (tider i sekunder från start, nollpunkt och upprätt läge lärs in de första tre sekunderna):

| Förlopp | Händelser | Ansiktet |
|---|---|---|
| Skakning | lyft, skaka, ställ ner | hoppar till, orolig, svettas |
| Vält och upp | välter, res upp | hoppar till, förvånad, gråter efter upp |
| Lyft, bärs i 4 s, ner | lyft, ställ ner | orolig, svettas, orolig, vaken 7 s efter ner |
| Knack i bordet | knuff | hoppar till, nyfiken |
| Tre petningar med 0,4 s emellan | peta, peta, peta | nyfiken |
| Drag fram och tillbaka, 900 bildpunkter | klapp × 4 | glad |
| Stilla i fem minuter | inga | trött efter 84,6 s, sover efter 168 s. Oro, humör och nyfikenhet står på noll |
| Petning som stöter till kortet | peta, ingen knuff | nyfiken |
| Utan sensor: knack och petning | peta | sensorn läses aldrig |
| Sensorn slutar svara | peta | sagt en gång i loggen |
| micros() slår runt efter 71 minuter | knuff, lyft, ställ ner | som vanligt |

| Bild | Visar |
|---|---|
| `uttryck.png` | Alla elva uttryck i full styrka, 1,1 sekunder efter bytet |
| `styrka.png` | Nyfiken, Glad, Skeptisk, Trött och Gråter i styrka 30, 60 och 100 % |
| `reaktioner.png` | Hoppa till och kisa nöjt, bild för bild |

## Takten

### Vad sinnen behöver

- **Knuff.** Ett knack i bordet är en dämpad svängning på 20 till 40 Hz som är borta efter cirka 50 ms. Sensorns lågpassfilter på 25 Hz (CTRL5, 2,66 % av 940 Hz) jämnar ut den till en puls som håller i 20 till 40 ms. Ett prov var 10:e ms träffar pulsen 2 till 4 gånger. Ett prov var 33:e ms missar den ofta.
- **Skakning.** 4 till 8 riktningsbyten per sekund. `sinnen` räknar riktningsbyten mellan prov, så det behövs minst två prov per halvperiod: över cirka 30 prov per sekund för 8 skakningar per sekund.
- **Lyft och vält** tar 0,4 till 0,5 s och klarar sig med 30 prov per sekund.
- `sinnen` räknar med det verkliga tidssteget i varje prov, så ojämna tidssteg går bra. Över 0,2 s mellan två prov börjar filtren om.

Sensortestet läser 100 gånger per sekund, och trösklarna ska sättas efter den inspelningen. Därför behöver firmware/lo också cirka 100 prov per sekund, inte färre.

### Hur ofta slingan kommer runt

Slingan i `main.cpp` ritar 30 bilder per sekund. Mellan bilderna går ett varv cirka var millisekund (`delay(1)`). Under en bild läses pekytan och de ändrade raderna ritas och skickas i band om 20 rader. Uppskattat ur skärmens klocka (QSPI 40 MHz, `Display_SPD2010.h`) tar ett band knappt 1 ms att skicka, och en hel omritning 412 rader cirka 20 ms. Det händer när Lo byter uttryck stort. Inget av det är mätt på kortet. Raden `arbete max` och loggens `längsta glapp` visar det.

### Valet: läsning när det är dags, också mellan banden

`main.cpp` frågar om det är dags att läsa sensorn varje varv i slingan, efter pekytan och efter varje band. Det är dags var 10:e ms (`sensorlasning::Lasare`). En läsning tar cirka 1,4 ms: tolv byte i 100 kHz. Händelserna når beteendet en gång per bild, före ritningen, så ansiktet ändras aldrig mitt i en bild.

Det som valdes bort:

- **En läsning per bild.** 30 prov per sekund. Provet av takten visar att knack i bordet då missas i 14 av 20 körningar.
- **Sensorns kö (FIFO).** Ger jämna prov utan glapp, men kräver kommandon i CTRL9 med handskakning (Waveshares `QMI8658_CTRL9_Write` väntar utan slut om sensorn inte svarar) och fungerar bara utan syncSmpl. Kan inte provas utan kortet. Värt att pröva om glappen visar sig för långa.
- **Lägre filter i sensorn.** Det lägsta filtret vid 940 Hz är 25 Hz. Lägre takt i sensorn ger lägre filter, men då jämnas knacket ut så mycket att det försvinner under tröskeln, och 30 läsningar per sekund räcker ändå inte för skakning.
- **Snabbare I2C, 400 kHz.** Skulle korta läsningen till cirka 0,4 ms. Pekytan delar bussen och är bara provad i 100 kHz.

Kostnad: cirka 140 ms per sekund går till läsningen, cirka 4 till 5 ms per bild. Med en hel omritning blir en bild cirka 27 ms av 33,3.

### Provet av takten

`test/takt-prov.cpp`, 2026-12-05. Varje förlopp körs 20 gånger (svagt knack 40) med olika brus och olika läge mot bilderna:

| Förlopp | Som `main.cpp` | En gång per bild | Exakt 100 per sekund |
|---|---|---|---|
| Stilla i en minut | 4 av 4 inga | 4 av 4 | 4 av 4 |
| Knack i bordet, 0,20 g | 20 av 20 knuff | 6 av 20 | 20 av 20 |
| Svagt knack, 0,14 g | 40 av 40 | 11 av 40 | 28 av 40 |
| Knack vid tröskeln, 0,10 g (inget krav) | 23 av 40 | 12 av 40 | 29 av 40 |
| Två knack med en sekund emellan | 20 av 20 | 6 av 20 | 20 av 20 |
| Tangentbordet, 0,02 g | 20 av 20 inga | 20 av 20 | 20 av 20 |
| Lyft, bärs, ner | 20 av 20 | 20 av 20 | 20 av 20 |
| Skakning, 5 per sekund | 20 av 20 | 20 av 20 | 20 av 20 |
| Snabb skakning, 8 per sekund | 20 av 20 | 20 av 20 | 20 av 20 |
| Vält åt sidan och upp | 20 av 20 | 20 av 20 | 20 av 20 |
| Vält bakåt och upp | 20 av 20 | 20 av 20 | 20 av 20 |
| Knack medan servot rör sig (B15) | 20 av 20 inga | 20 av 20 | 20 av 20 |

Som `main.cpp`: 99,6 läsningar per sekund, 8,5 till 30 ms mellan läsningarna, medel 10,0. De längsta glappen kommer av att slingan med flit står still 20 ms var femte sekund i provet, som om utskriften väntade. Svaga knack kring tröskeln hittas lika ofta som med exakt 100 läsningar per sekund. Vilket som blir knuff beror där på var proven hamnar mot stöten.

### Halvlästa värden

Sensorn skriver nya värden 940 gånger per sekund och låser inte registren medan de läses (syncSmpl = 0). Databladet (QMI8658A Rev A, avsnitt 6.3) säger att värden då ska läsa medan INT2 är hög, annars kan en uppdatering hamna mitt i läsningen. INT2 sitter på expandern och läses inte. Hamnar uppdateringen mellan en axels låga och höga byte blir värdet fel med nästan exakt 256 steg, 0,0625 g. Det är mer än tröskeln för knuff.

`sensorlasning` känner igen ett sådant värde och läser då sensorn en gång till. Provet av takten, fem minuter stilla med en axel exakt på en gräns: utan lagning 123 knuffar, med lagning inga. 1 131 av 29 920 läsningar lagades. Det är det värsta läget. Står räknaren `lagade` i loggen på noll när Lo står still behövs lagningen inte på kortet.

Låsningen i sensorn (syncSmpl = 1) skulle ta bort felet helt, men kräver enligt databladet för A-versionen ett kommando i CTRL9, och det är inte känt om kortet har C eller A.

## Gissat och okänt

- Alla trösklar i `sinnen`. De sätts efter inspelningen med sensortestet, och görs om när Lo är hopsatt.
- Tiderna i provet av takten: läsningen 1,45 ms, pekytan 1,5 ms, ett band 1 ms. Ur skärmens klocka och I2C-takten, inte mätta.
- Att sensorn ger halvlästa värden som i modellen. Databladet säger bara att det kan hända.
- Att `sinnen` ger samma händelser med det riktiga filtret i sensorn. Modellen i provet är ett filter av första ordningen. Databladet säger inte vilken ordning.
- Upprätt läge lärs in när kortet stått still i en sekund efter start. Står det snett då blir allt fel tills `u` trycks.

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

