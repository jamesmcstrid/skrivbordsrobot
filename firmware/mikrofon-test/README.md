# Mikrofontest för mikrofonhålet

Testprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det visar mikrofonens ljudnivå på skärmen och i seriell monitor. Ett tryck på skärmen sparar nivån som referens, och sedan visas skillnaden mot referensen. Så går det att mäta med kortet löst, sätta det i skalet och se hur mycket mikrofonhålet dämpar (B29).

Mikrofonen används inte i v1 (B17). Hålet är ändå lättast att flytta före sista utskriften, och det är det här testet ska avgöra.

Inget ljud sparas eller skickas någonstans. Programmet räknar bara nivåer. Det enda som sparas är referensen, ett tal i kortets minne.

## Läget

- **Kompilerat med PlatformIO 2026-12-05:** flash 6,7 % (437 652 byte), RAM 9,7 % (31 912 byte). Programmet skrevs på en dator utan PlatformIO, mot mönstren i `firmware/ljud-test` (I2S) och `firmware/lo` (skärm och pekyta). Kompilatorn hittade inga fel och inga varningar i projektets egna filer, inte heller med `-Wall -Wextra`, och inget behövde ändras. Inte provat på kortet.
- Nivån (`src/ljudniva.cpp`) och skärmbilden (`src/visare.cpp`) har ingen Arduino-kod och är provkörda på en dator: 601 och 55 kontroller utan fel (63 med `make bilder`) (se Proven nedan).
- Expandern startas med `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter på EXIO4 och EXIO5. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften).

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/mikrofon-test` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
3. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`.
4. Öppna seriell monitor med **PlatformIO: Serial Monitor**.
5. Efter ungefär en sekund ska monitorn skriva `Mikrofonen sänder i höger kanal, som schemat säger.` Står det något annat: kopiera texten till chatten.
6. Prata, knäpp med fingrarna och var tyst. Bågen längs kanten ska följa ljudet, och raderna i monitorn ska ändras.
7. Gör mätningen av hålet nedan.
8. Kopiera texten ur monitorn och klistra in den i chatten, tillsammans med tabellen under Resultat.

Kompileringen misslyckas: klistra in felet i chatten. Programmet är kompilerat på en annan dator 2026-12-05, så felet ligger troligen i installationen.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Skärmen

![Skärmbilderna](test/bilder/oversikt.png)

Övre raden: ingen referens, en referens mäts in (mitten blinkar vitt), lika som referensen (grön), 4 dB lägre (gul, fyra prickar). Nedre raden: 9 dB lägre (röd), 5 dB högre och ostadigt (blå ring), ljudet klipper (röd båge), inga data från mikrofonen (lila båge).

| Del | Visar |
|---|---|
| Bågen | Ljudnivån, utjämnad: snabbt upp, långsamt ner. Från -90 dB vid klockan 7 över -45 dB vid klockan 12 till 0 dB vid klockan 5 |
| Vitt streck på bågen | Toppvärdet. Står kvar 1,5 sekunder och sjunker sedan |
| Strecken innanför bågen | Var tionde dB. De ljusa är -90, -60, -30 och 0 dB |
| Turkos markör | Medelvärdet över den senaste hela sekunden |
| Rosa markör | Referensen |
| Mitten | Skillnaden mot referensen: grön under 3 dB, gul 3 till 6 dB lägre, röd minst 6 dB lägre, blå minst 3 dB högre. Mörkgrå utan referens |
| Prickarna runt mitten | Skillnaden i hela dB, en prick per dB, som en urtavla. Högst tolv |
| Ring i stället för skiva | De tre senaste sekunderna skiljer mer än 1 dB. Ljudet är inte jämnt, så skillnaden går inte att lita på |
| Röd båge | Ljudet når full nivå. Sänk ljudkällan |
| Lila båge | Mikrofonen ger inga data: alla prov under en sekund är lika |

## Monitorn

Fyra rader per sekund, till exempel:

```
nivå -48,2 dB | jämn -48,0 | topp -45,1 | medel 1 s -48,3 (cirka 72 dB SPL) | skillnad -4,4 dB (medel 3 s -52,7, spridning 0,3)
```

| Fält | Betyder |
|---|---|
| nivå | Effektivvärdet de senaste 25 ms |
| jämn | Utjämnad nivå, samma som bågen |
| topp | Toppvärdet, samma som det vita strecket |
| medel 1 s | Medelvärdet över den senaste hela sekunden. dB SPL är ungefärligt, räknat ur databladets känslighet, och inte vägt |
| skillnad | Medelvärdet över de tre senaste sekunderna minus referensen. Spridningen är skillnaden mellan den starkaste och den svagaste av de tre sekunderna. `OSTADIGT` när den är över 1 dB |

Alla tal är dB under full nivå (dBFS): 0 dB är en sinus som når full nivå.

| Tangent | Gör |
|---|---|
| `r` | Mät in en ny referens, som ett tryck på skärmen |
| `a` | Avbryt en mätning som pågår. Den gamla referensen gäller igen |
| `n` | Ta bort referensen |
| `h` | Visa hjälpen |

Så mäts en referens in: efter trycket hoppas två hela sekunder över, eftersom trycket på skärmen hörs i mikrofonen. Sedan väntar programmet på tre sekunder i följd som skiljer högst 1 dB. Medelvärdet av dem blir referensen. Det tar ungefär sex sekunder. Är ljudet inte jämnt blir referensen aldrig klar, och monitorn säger det var tionde sekund. Referensen sparas i kortets minne och finns kvar när kortet startas om.

## Mäta mikrofonhålet

### En jämn ljudkälla

Brus är bättre än en ton. En ton ger stående vågor i skalet och i rummet, så nivån ändras mycket om något flyttas en centimeter. Brus innehåller alla frekvenser och ger ett stadigt medelvärde.

- Spela **rosa brus** ur en telefon. Sök efter "pink noise" i en app för brus, på YouTube eller i en musiktjänst. Vitt brus går också, men det är mest diskant.
- Lägg telefonen på ett bestämt ställe, cirka **30 cm** från kortet, med högtalaren mot den sida där mikrofonen sitter (Los högra sida, kortets baksida). Märk ut telefonens och kortets lägen med maskeringstejp.
- Sätt telefonens volym så att medelvärdet hamnar mellan cirka -55 och -35 dB. Det ska vara minst 20 dB över nivån i ett tyst rum, och bågen får aldrig bli röd. Ändra inte volymen under mätningen. Stäng av skärmlås och aviseringar.
- Tyst rum: ingen fläkt, ingen som pratar. Rör inte bordet under en mätning.

### Gången

1. Starta bruset. Lägg kortet löst på sin plats, med baksidan åt samma håll som den får i skalet.
2. Tryck på skärmen och ta bort handen. Vänta tills mitten slutar blinka och blir grön, cirka sex sekunder. Monitorn skriver `Referens klar: ... dB`.
3. Prova hur väl mätningen går att upprepa: lyft kortet, lägg tillbaka det på samma ställe och vänta tre sekunder. Skillnaden ska vara under cirka 1 dB. Gör det två gånger och skriv upp den största skillnaden.
4. Stäng av bruset. Sätt kortet i skalet. Dra ur USB-kabeln om det behövs: referensen finns kvar efter omstart.
5. Ställ Lo på samma ställe, med mikrofonhålet åt samma håll som kortets mikrofon låg i steg 1. Starta bruset igen, samma volym.
6. Vänta minst tre sekunder. Läs skillnaden i monitorn och färgen i mitten. Skriv upp skillnaden.
7. Vrid Lo ett kvarts varv åt vardera hållet och läs skillnaden igen. Det visar om hålets riktning spelar roll.
8. Valfritt: håll för hålet med ett finger och läs skillnaden. Sjunker den inte mycket, kommer ljudet in någon annan väg än genom hålet.

Steg 3 visar hur mycket mätningen själv varierar. En skillnad i steg 6 som är mindre än den betyder ingenting.

### Hur stor skillnad som är värd att bry sig om

| Skillnad | Färg | Betyder |
|---|---|---|
| Under 3 dB | Grön | Hålet dämpar inte märkbart. Behåll det |
| 3 till 6 dB lägre | Gul | Hålet dämpar, ungefär som att stå dubbelt så långt bort. Duger i v1, där mikrofonen inte används. Inför rösten (F1): prova att flytta hålet fram mot skarven eller göra det större |
| Minst 6 dB lägre | Röd | Hälften av ljudtrycket eller mindre når fram. Flytta hålet eller gör det större före sista utskriften |
| Minst 3 dB högre | Blå | Skalet förstärker, oftast i en smal resonans. Inte farligt för nivån, men det kan färga ljudet. Notera det |

6 dB är samma sak som att halva ljudtrycket kommer fram. Gränserna 3 och 6 dB står i `src/ljudniva.h` (`GRANS_LIKA_DB`, `GRANS_MYCKET_DB`).

Testet mäter nivån över alla frekvenser tillsammans. Ett litet hål kan dämpa diskanten mer än basen, och det är diskanten som gör tal tydligt. Det syns inte här. Behövs det senare, får ett test med talinspelning visa det.

## Resultat

Fylls i efter körningen.

| Fråga | Svar |
|---|---|
| Kanal enligt monitorn | |
| Nivå i tyst rum, medel 1 s (dB) | |
| Referens med bruset, kortet löst (dB) | |
| Största skillnad när kortet lades tillbaka (dB) | |
| Skillnad i skalet (dB) | |
| Skillnad vriden ett kvarts varv, vänster och höger (dB) | |
| Skillnad med fingret över hålet (dB) | |
| Klickar eller avbrott i nivån (läsfel i monitorn) | |

## Mikrofonen och stiften

| Vad | Värde | Källa |
|---|---|---|
| Krets | MSM261S4030H0R från MEMSensing. Inte belagt i schemat, se nedan | Filnamnet `MIC_MSM` i Waveshares exempel. Stiften på U6 i schemat stämmer med databladets stiftlista |
| Gränssnitt | I2S, kortet är master och mikrofonen slav | Databladet, "I²S data interface" |
| SCK (bitklocka) | GPIO15, via R25 | Schemat (nätet `MIC_SCK` på IO15, R25 till U6 stift 6), `MIC_MSM.h` (`I2S_PIN_BCK 15`), Waveshares wiki |
| WS (ordklocka) | GPIO2, via R24 | Schemat (`MIC_WS` på IO2, R24 till U6 stift 3), `MIC_MSM.h` (`I2S_PIN_WS 2`), Waveshares wiki |
| SD (data) | GPIO39, via R23. R22 drar ledningen mot jord | Schemat (`MIC_SD` på IO39, R23 till U6 stift 7, R22 till GND), `MIC_MSM.h` (`I2S_PIN_DIN 39`), Waveshares wiki |
| L/R (kanal) | Draget till 3,3 V via R27: höger kanal | Schemat (R27 mellan 3V3 och U6 stift 5). Databladet: hög L/R ger höger kanal |
| CHIPEN (på) | Draget till 3,3 V via R26: alltid på. Ingen styrsignal | Schemat (R26 mellan 3V3 och U6 stift 4) |
| Format | 24 bitar i ett ord på 32, MSB först, en klockpuls fördröjt (Philips). 64 klockpulser per stereoram | Databladet |
| Klocka | 1,0 till 4,0 MHz i vanligt läge, 150 till 800 kHz i lågeffektläge. Mätvillkor 3,072 MHz och 48 kHz | Databladet |
| Känslighet | -26 dBFS vid 94 dB SPL, 1 kHz (-27 till -25) | Databladet |
| Signal-brusförhållande | 61 dB(A). Bruset ligger alltså runt 33 dB SPL, cirka -87 dBFS | Databladet, egen räkning |
| Högsta ljudtryck | 120 dB SPL vid 10 % distorsion | Databladet |
| Ljudport | På kapselns ovansida, Ø 0,65 mm. Kretsen sitter på kortets baksida (B29), så porten pekar bakåt in i skalet | Databladet. Läget på kortet ur B29, inte mätt |

Källor, lästa 2026-12-05:

- Schemat: `hardware/schematic/ESP32-S3-Touch-LCD-1.46-Schematic.pdf` i https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46. Läst som utdragen text: nätnamnen och vilka stift som hör ihop. Komponentnamnen är ritade som figurer och gick inte att läsa.
- Waveshares exempel: `examples/arduino/examples/LVGL_Arduino/MIC_MSM.h` och `MIC_MSM.cpp` i samma repo, commit `b60cadc`.
- Waveshares wiki: https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.46, tabellen över interna kopplingar (MIC_WS GPIO2, MIC_SCK GPIO15, MIC_SD GPIO39). Den namnger inte mikrofonen.
- Databladet: MEMSensing MSM261S4030H0R, "Data Sheet V1.0 / Apr. 2017", DS-050, https://files.waveshare.com/upload/0/01/MSM261S4030H0R.pdf.

Inte belagt:

- **Kretsens namn.** Varken schemat (som text) eller wikin säger MSM261S4030H0R. Slutsatsen bygger på filnamnet `MIC_MSM`, att Waveshare har just det databladet, och att U6 har samma stiftlista: 1 GND, 2 ej ansluten, 3 WS, 4 CHIPEN, 5 L/R, 6 SCK, 7 SD, 8 VDD. Läs märkningen på kapseln med lupp om det behövs.
- **Mikrofonens läge på kortet** är läst ur foto, inte mätt (B29).
- **Vänster eller höger i praktiken.** Programmet läser båda kanalerna och väljer den som har data, och monitorn säger vilken.

### Avvikelse från Waveshares exempel

Waveshares exempel läser mikrofonen med 16 bitar per kanal i 16 000 Hz. Det ger 32 klockpulser per ram och en bitklocka på 512 kHz. Databladet säger att mikrofonen alltid ska ha 64 pulser per ram, och 512 kHz ligger i lågeffektlägets område, där databladet inte anger känsligheten. Det här programmet läser 32 bitar per kanal i 48 000 Hz: 64 pulser per ram och 3,072 MHz, samma som databladets mätvillkor. 16 000 Hz med 32 bitar hade gett 1,024 MHz, precis över gränsen 1,0 MHz.

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar skärm, pekyta, I2S och kortets minne. Mikrofonen läses och räknas i en egen uppgift, 480 ramar (10 ms) åt gången. Loop läser pekyta och tangenter, ritar och skriver i monitorn |
| `src/ljudniva.h`, `src/ljudniva.cpp` | Nivån ur ljudproven, valet av kanal och jämförelsen mot referensen. Ingen Arduino-kod och inget dynamiskt minne |
| `src/visare.h`, `src/visare.cpp` | Skärmbilden: vilka rader som ändrats, och ritningen rad för rad i RGB565. Ingen Arduino-kod och inget dynamiskt minne |
| `src/waveshare/` | Waveshares drivrutiner för skärm, pekyta och I/O-expander. Samma filer som i `firmware/ljud-test/src/waveshare/` |
| `test/Makefile` | Bygger och kör proven |
| `test/niva-prov.cpp` | Prov för nivån, kanalvalet och jämförelsen |
| `test/bild-prov.cpp` | Prov för skärmbilden. Skriver bilderna med `make bilder` |
| `test/ppm-till-png.py` | Gör om bilderna till PNG och sätter ihop översikten. Bara Pythons standardbibliotek |
| `test/bilder/oversikt.png` | Översikten ovan |

## Så räknas nivån

- Ett ord från I2S har provet i de 24 översta bitarna. De åtta lägsta skiftas bort.
- Likspänning tas bort med ett filter som släpper igenom allt över cirka 20 Hz.
- Effektivvärdet räknas i fönster om 25 ms, i dB under full nivå. Tystnad ger golvet -120 dB.
- Utjämningen räknas i effekt med tidskonstanten 20 ms uppåt och 0,5 s nedåt, cirka 8,7 dB per sekund.
- Toppvärdet hålls i 1,5 sekunder och sjunker sedan 20 dB per sekund, men aldrig under den utjämnade nivån.
- Medelvärdet över en sekund är medelvärdet av 40 fönster, räknat i effekt. Det är det talet som jämförs.
- Referensen och skillnaden är medelvärden över tre hela sekunder, också i effekt.
- Prov som når full nivå räknas som klippta. Är alla prov under en sekund lika, ger mikrofonen inga data.

## Proven på datorn

Kräver `g++` eller `clang++` med C++17. I mappen `test`:

```
make
```

På Dennis Mac: `make CXX="clang++ -isysroot /Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk"`. Utan `-isysroot` misslyckas länkningen. `make bilder` skriver skärmbilderna (kräver också `python3`). `make rent` tar bort byggmappen `test/bygg/`, som inte checkas in.

Proven byggs med kontroller för minnesfel och odefinierat beteende. Körda 2026-12-05, 48 000 prov per sekund som på kortet:

- **Sinus med känd amplitud:** 35 kombinationer av amplitud (0 till -100 dB) och frekvens (250 till 7 000 Hz), vid 16 000 och 48 000 Hz. Största fel i sekundmedlet 0,03 dB, i ett fönster 0,04 dB. Vid 50 Hz visar mätaren 0,64 dB för lite och vid 100 Hz 0,17 dB, exakt vad filtret mot likspänning ska ge.
- **Tystnad:** alla nivåer -120 dB, och sekunden märks som utan data.
- **Likspänning:** en sinus på -26 dB med likspänning 30 % av full nivå ger samma nivå som utan, inom 0,001 dB. Ett hopp i likspänningen syns i sin sekund och är borta två sekunder senare.
- **Ett enstaka klick** (ett prov med full nivå): fönstret visar -27,8 dB och sekunden -43,8 dB, som räknat. Toppvärdet står kvar efter 1 s och har fallit efter 3 s. Inga tal blir oändliga eller ogiltiga.
- **Full nivå:** sinus -0,002 dB, fyrkantvåg +3,01 dB. Värden utanför 24 bitar ger samma resultat som full nivå.
- **Block av olika storlek** (1 till 50 000 prov) ger exakt samma nivåer.
- **Samma brus två gånger,** tre sekunder som referens mot tre sekunder, största skillnad av 40 försök. Vitt brus: 0,02 dB med samma ljudfil, 0,05 dB med en ny bit brus. Rosa brus: 0,08 och 0,22 dB. Medelvärdet över en sekund har standardavvikelsen 0,03 dB för vitt och 0,13 dB för rosa brus. Det verkliga rummet, telefonen och kortets läge ger mer än så, därför steg 3 i mätningen.
- **Jämförelsen:** väntan efter tryck, ostadigt ljud, tystnad, avbruten mätning och referens ur minnet.
- **Skärmbilden:** stegen längs bågen stämmer med `atan2` (124 av 65 936 bildpunkter hamnar i steget bredvid, alla inom 0,001 grader från en stegkant). 4 000 bilder i följd, ritade bara där något ändrats, blir lika med en bild ritad från början. I snitt 65 rader per bild.
