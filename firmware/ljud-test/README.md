# Ljudtest för lätena

Testprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det spelar Los läten ur högtalaren: korta, mjuka ljud när Lo hoppar till, kisar nöjt, blir nyfiken, blir skeptisk, blir ledsen, somnar och vaknar. Samma läten går att höra i [skissen](../../docs/laten-skiss.html).

Det här är ett förslag. Inget är beslutat: varken att Lo ska ha läten, vilka, eller hur de låter. v1 har ingen röst (B17), och rösten via en server är förslaget F1. Lätena är ett mellansteg som görs direkt på kortet, utan server och utan inspelade ljud.

Testet svarar på tre frågor:

- Låter lätena som Lo, eller som en leksak?
- Klarar den lilla högtalaren dem, och vid vilken styrka?
- Vilken av de tre klangfärgerna passar Lo?

## Läget

- Inte provat på kortet. Ingen har lyssnat på lätena än, varken på kortet eller i en dator.
- Kompilerat med PlatformIO 2026-12-04, utan varningar i projektets egna filer. Kompilerat igen 2026-12-05 utan ändringar: flash 6,4 % (421 364 byte), RAM 7,3 % (24 072 byte).
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- Ljudkoden (`src/laten.cpp`) är provkörd på en dator: 567 kontroller utan fel, och sidan ger exakt samma prov som C++-koden (1 079 568 prov jämförda, största skillnad 0).
- Sidan är öppnad i en webbläsare utan skärm: inga fel, och alla knappar går att klicka.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon. Högtalaren ska sitta i sitt uttag på kortet.

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/ljud-test` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
3. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`.
4. Öppna seriell monitor med **PlatformIO: Serial Monitor**.
5. Skärmen blir mörkblå. Tryck `a` i monitorn. Alla sju läten spelas, med en sekund emellan.
6. Tryck `k` för nästa klangfärg och sedan `a` igen. Gör det för alla tre klangfärger.
7. Prova styrkan med `+` och `-`. Gå försiktigt över 50 %.
8. Rör vid skärmen några gånger. Varje tryck spelar nästa läte.
9. Kopiera texten ur monitorn och klistra in den i chatten, tillsammans med vad du hörde (se nedan).

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Tangenter i monitorn

| Tangent | Gör |
|---|---|
| `1` till `7` | Spela ett läte: 1 Hoppar till, 2 Kisar nöjt, 3 Blir nyfiken, 4 Blir skeptisk, 5 Blir ledsen, 6 Somnar, 7 Vaknar |
| `k` | Nästa klangfärg: Ren, Trä, Nynna |
| `+` | Starkare, 5 procentenheter |
| `-` | Svagare, 5 procentenheter |
| `a` | Spela alla i tur och ordning, med en sekund emellan |
| `r` | Spela samma läte igen |
| `h` | Visa hjälpen |

Styrkan börjar på 15 %. Ett läte som kommer medan ett annat spelas väntar tills det förra är slut.

Efter varje läte skrivs räknetiden per block, till exempel `Räknetid per block: högst 900 us av 5804 us`. Siffran är påhittad. Den visar hur mycket av tiden kortet behöver för att räkna fram ljudet.

## Lyssna efter

- **Leksak eller Lo?** Låter det som en leksak, en mikrovågsugn eller ett spel? Vilket läte är värst?
- **Styrka:** är 15 % lagom vid skrivbordet? Var blir det för starkt?
- **Skorrar** högtalaren i någon ton eller vid någon styrka? Det hörs som ett surr eller sprak ovanpå tonen.
- **Tonområdet:** försvinner de låga tonerna (Somnar, Blir ledsen, slutet av Blir skeptisk)?
- **Klangfärg:** Ren, Trä eller Nynna? Eller ingen?
- **Knäppar** det när ett läte börjar eller slutar?
- **Sus i vila:** hörs ett svagt brus från högtalaren när inget spelas? Förstärkaren är alltid på (se nedan).
- **Vilka läten** ska vara kvar? Färre är bättre.

## Resultat

Fylls i efter körningen.

| Fråga | Svar |
|---|---|
| Leksak eller Lo | |
| Lagom styrka (%) | |
| Skorrar (läte, klangfärg, styrka) | |
| Låga toner hörs | |
| Klangfärg | |
| Knäpp | |
| Sus i vila | |
| Räknetid per block, högst (us) | |

## Lätena och klangfärgerna

Varje läte är en eller två toner som glider i tonhöjd, med mjuk ansats och en avklingning som planar ut mot noll. Det längsta är 560 ms. Tabellen står i `src/laten.cpp` och i skissen.

| Läte | Längd | Hur |
|---|---|---|
| Hoppar till | 180 ms | Snabbt upp från 560 till 940 Hz och lite tillbaka |
| Kisar nöjt | 460 ms | Mjukt upp och långsamt ner, svagare |
| Blir nyfiken | 260 ms | Rak ton som går upp på slutet, som "hm?" |
| Blir skeptisk | 320 ms | Rak ton som sjunker, som "hm." |
| Blir ledsen | 520 ms | Lång glidning nedåt från 660 till 430 Hz, svag |
| Somnar | 560 ms | En suck: sjunkande ton med andning, svagast |
| Vaknar | 420 ms | Långsam glidning uppåt med lite andning |

| Klangfärg | Hur |
|---|---|
| Ren | Nästan ren ton, med lite övertoner. Mjuk, som en visslad ton |
| Trä | Kort ljusare anslag som klingar av, som en mjuk klubba mot trä |
| Nynna | Fler övertoner, svagt vibrato och lite andning. Mest likt ett hummande |

Antagande om högtalaren: den är inte mätt (B29). Antaget återger den ungefär 500 Hz till 8 kHz. Grundtonerna ligger mellan 420 och 980 Hz och övertonerna under cirka 4 kHz.

## Förslag: när Lo låter

Kopplas in i robotens firmware senare. Bygger på händelserna i [beteendeskissen](../../docs/beteende-skiss.html) (F3).

| Reaktion | Läte | Hur ofta |
|---|---|---|
| Hoppar till: knuff, lyft, skakning, vält | Hoppar till | Bara första händelsen i en följd |
| Kisar nöjt: klapp | Kisar nöjt | Första klappen, högst en gång per minut |
| Nyfiken: första petningen | Blir nyfiken | Bara när tålamodet är fullt |
| Skeptisk: tålamodet tar slut | Blir skeptisk | En gång när uttrycket byts |
| Tårarna börjar (B32) | Blir ledsen | En gång |
| Somnar | Somnar | En gång |
| Väcks av klapp eller petning | Vaknar | En gång. Väcks Lo av en knuff hörs Hoppar till |

Regler för alla läten:

- Minst 8 sekunder mellan två läten.
- Samma läte högst en gång per minut.
- Inga läten i vila (B14) eller medan Lo rör sig själv.
- Ett tyst läge som stänger av alla läten, till exempel för möten.
- Lätet börjar samtidigt som ansiktets reaktion.

## Ljudvägen på kortet

Allt nedan är läst ur Waveshares material, inte gissat:

| Vad | Värde | Källa |
|---|---|---|
| Krets för ljudet | PCM5101A (DAC, U9) | Schemat `hardware/schematic/ESP32-S3-Touch-LCD-1.46-Schematic.pdf` och filnamnet `Audio_PCM5101` i Waveshares exempel |
| Förstärkare | NS8002 (U7), en kanal | Schemat |
| Bitklocka (BCK) | GPIO48 | Schemat (`I2S_BCK`), `Audio_PCM5101.h` (`I2S_BCLK 48`), `PCM5101.h` (`BSP_I2S_SCLK`) |
| Ordklocka (LRCK) | GPIO38 | Schemat (`I2S_LRCK`), `Audio_PCM5101.h` (`I2S_LRC 38`), `PCM5101.h` |
| Data (DIN) | GPIO47 | Schemat (`I2S_DIN`), `Audio_PCM5101.h` (`I2S_DOUT 47`), `PCM5101.h` |
| Systemklocka (MCLK) | Används inte. SCK på PCM5101A sitter mot jord | `PCM5101.h` (`BSP_I2S_MCLK GPIO_NUM_NC`), schemat |
| Samplingstakt och format | 44100 Hz, 16 bitar, stereo, Philips-format | `Audio_Init` i Waveshares ESP-IDF-exempel `PCM5101.c` |
| Kanal | Bara vänster utgång (OUTL) går till förstärkaren. OUTR är inte ansluten | Schemat (`PCM_AUDIO_L`) |
| Tystning | XSMT sitter mot 3,3 V, alltså aldrig tystad. Ingen styrsignal | Schemat |
| Förstärkarens på-signal | Finns inte. I Waveshares schema, läst som utdragen text, ligger SD (stift 1) i samma nät som förstärkarens GND. Ett allmänt datablad för 8002-kretsar, "8002 DataSheet V1.0" med samma stiftordning, säger att stift 1 stänger av förstärkaren vid hög nivå. Förstärkaren är alltså alltid på. Inte kontrollerat i Nsiways datablad för NS8002 och inte på kortet. Inget går via I/O-expandern TCA9554 | Schemat som utdragen text och "8002 DataSheet V1.0" |
| Styrka | Bara i programvaran. Waveshares exempel skalar proven på samma sätt | `bsp_i2s_write` i `PCM5101.c` |

Waveshares exempel finns på https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46: `examples/arduino/examples/LVGL_Arduino/Audio_PCM5101.*` och `examples/esp-idf/ESP32-S3-Touch-LCD-1.46-Test/main/Audio_Driver/PCM5101.*`. Lästa 2026-12-04. Arduino-exemplet använder ljudbiblioteket ESP32-audioI2S. Det behövs inte här: testet använder I2S-drivrutinen i ESP-IDF som följer med ramverket, och inga bibliotek läggs till.

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar kortet och I2S, läser tangenter och pekyta. Ljudet räknas i en egen uppgift, block om 256 prov |
| `src/laten.h`, `src/laten.cpp` | Lätena: tabellen och räknesättet. Ingen Arduino-kod och inget dynamiskt minne, så det går att provköra på en dator |
| `src/waveshare/` | Waveshares drivrutiner för skärm, pekyta och I/O-expander. En oförändrad kopia av mappen i `firmware/ansikte-test` |
| `test/kor-prov.sh` | Kör proven på datorn |
| `test/prov.cpp` | Prov för C++-koden. Skriver råfiler och WAV-filer |
| `test/jamfor.js` | Plockar ut räknesättet och tabellen ur skissen och jämför med C++, prov för prov |

Drivrutinerna ligger nu i flera testprojekt. De samlas på ett ställe när `firmware/lo/` får dem.

## Proven på datorn

Kräver `g++` och `node`. Från repots rot:

```
sh firmware/ljud-test/test/kor-prov.sh
```

Proven kontrollerar för varje läte, klangfärg och tre styrkor (100, 40 och 15 %):

- Lätet börjar och slutar i noll, så att det inte knäpper.
- Inget prov klipps, och inget når full skala.
- Inget läte är längre än 600 ms.
- Block av olika storlek ger exakt samma prov som ett i taget, och efter slutet kommer bara nollor.
- Tabellens regler: ansats först, avklingning sist, och en del utan ansats fortsätter utan hopp från förra delen.
- Skissen och C++-koden ger exakt samma prov.

WAV-filerna hamnar i `test/ut/wav/`, en per läte och klangfärg, vid 100 % styrka. De byggs av proven och checkas inte in.

## Så räknas ljudet

Allt räknas med heltal, både i C++ och i skissen. Därför blir proven exakt lika, och skissen visar vad kortet spelar. Tonen är en sinus från ett polynom, med upp till tre övertoner. Trä får ett kort FM-anslag som klingar av. Nynna får vibrato och lite filtrerat brus som andning. Tonhöjden glider rakt, mjukt eller snabbt först. Höljet tonar in med en mjuk kurva och klingar av mot exakt noll.
