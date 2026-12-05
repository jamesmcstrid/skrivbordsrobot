# Animeringstest för ansiktet

Testprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det visar Los ansikte i rörelse och mäter hur många bilder per sekund kortet orkar. Utseendet följer [skissen](../../docs/ansikte-skiss.html) och beslut B30.

Testet svarar på två frågor:

- Hinner kortet rita och skicka ansiktet i 30 bilder per sekund, och finns det marginal till 60?
- Ser ansiktet bra ut på den riktiga skärmen: kanter, färg och snabba rörelser?

## Läget

- Inte provat på kortet.
- Kompilerat med PlatformIO 2026-12-04, utan andra ändringar än expanderns start och utan varningar i projektets egna filer. Kompilerat igen 2026-12-05 utan ändringar: flash 6,4 % (422 568 byte), RAM 9,2 % (29 992 byte). De 480 byte mer än 2026-12-04 är sökvägen till ramverket på byggdatorn, som står i filnamnen i ramverkets kontroller. Buffertarna för banden reserveras när programmet startar och räknas inte in i RAM-siffran.
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- Ritkoden (`src/ansikte.cpp`) är provkörd på en dator: 60 000 bilder, där de ändrade raderna gav exakt samma bild som en hel omritning.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/ansikte-test` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
3. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`. Första bygget tar några minuter.
4. Öppna seriell monitor med **PlatformIO: Serial Monitor**. Ha den öppen under hela testet.
5. Låt programmet gå ett varv genom alla elva uttryck, drygt en minut.
6. Tryck `6` i monitorn och låt det gå ett varv till.
7. Tryck `f` och låt det gå ett varv till.
8. Kopiera texten ur monitorn och klistra in den i chatten.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Vad som händer

1. Skärmen blir mörkblå en kort stund. Då mäts hur lång tid det tar att skicka en hel bild.
2. Ansiktet visas. De första fem sekunderna går i fri fart, så fort kortet hinner.
3. Sedan går det i 30 bilder per sekund. Uttrycket byts var sjätte sekund: Vaken, Nyfiken, Glad, Förvånad, Skeptisk, Trött, Gråter, Svettas, Pratar, Lyssnar, Sover.

Rör vid skärmen så följer blicken fingret. När du släpper ler ögonen en kort stund.

## Tangenter i monitorn

| Tangent | Gör |
|---|---|
| `3` | 30 bilder per sekund |
| `6` | 60 bilder per sekund |
| `f` | Fri fart, så fort kortet hinner |
| `n` | Nästa uttryck, och stanna där |
| `a` | Byt uttryck automatiskt igen |
| `h` | Visa hjälpen |

## Så läser du raderna

Först kommer två mätningar:

```
Skicka en hel bild utan att rita: 21,4 ms. Som mest 46 hela bilder per sekund, 15,8 MB per sekund.
Rita en hel bild utan att skicka: 3,2 ms.
```

Sedan en rad per sekund:

```
Gråter    30,0 bilder/s | rader 104 (max 152) | rita 1,9 | skicka 5,2 | pek 0,2 | arbete 7,4 (max 9,9) av 33,3 ms
```

Siffrorna i exemplen är påhittade.

| Fält | Betyder |
|---|---|
| bilder/s | Hur många bilder som faktiskt visades den sekunden |
| rader | Hur många av skärmens 412 rader som ritades om per bild, i snitt och som mest |
| rita | Tid för att räkna fram och rita raderna |
| skicka | Tid i anropen som skickar raderna till skärmen |
| pek | Tid för att läsa pekytan |
| arbete | Allt arbete för en bild, i snitt och som mest |
| av 33,3 ms | Tiden som finns per bild vid den valda takten |

Tiderna är millisekunder per bild. Är `arbete (max)` mindre än tiden som finns håller kortet takten.

När Lyssnar börjar och slutar tonar statusringen. Då ritas hela bilden om några bilder i rad, och `rader (max)` blir 412. Det är det tyngsta fallet.

## Titta också på skärmen

- **Kanterna:** är ögonens kanter jämna, eller syns trappsteg?
- **Snabba rörelser:** syns en skarv eller ett hack i bilden när blicken hoppar eller en tår faller? Programmet synkar inte mot panelens uppdatering.
- **Färgen:** ser ögonens ljusa grågröna ut som skalets färg, eller drar den åt något håll?
- **30 mot 60:** syns det någon skillnad?
- **Känslan:** känns det levande, eller fortfarande som en leksak?

## Resultat

Fylls i efter körningen.

| Mätning | Värde |
|---|---|
| Skicka en hel bild (ms) | |
| Rita en hel bild (ms) | |
| Fri fart, bilder per sekund (lägst och högst) | |
| 30 bilder per sekund: arbete, max (ms) | |
| 60 bilder per sekund: håller takten? | |
| Kanter, skarvar, färg | |

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar kortet, mäter tiderna, läser tangenter och pekyta |
| `src/ansikte.h`, `src/ansikte.cpp` | Ansiktet: uttryck, rörelse och ritning rad för rad. Ingen Arduino-kod, så det går att provköra på en dator |
| `src/waveshare/` | Waveshares drivrutiner. En oförändrad kopia av mappen i `firmware/display-test` |

Drivrutinerna ligger nu i två testprojekt. De samlas på ett ställe när `firmware/lo/` skapas.

## Så ritas bilden

Ingen hel bild sparas i minnet. Varje rad ritas från noll: svart bakgrund, statusringen och sedan ögonen, dropparna och munnen. Bara de rader som ändrats sedan förra bilden ritas och skickas, i band om högst 20 rader. Två buffertar turas om, så att en buffert aldrig skrivs över medan den skickas. Det är lärdomen från displaytestet. Raderna skickas alltid i full bredd, eftersom SPD2010 vill ha x i jämna fyrtal.
