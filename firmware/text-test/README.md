# Texttest

Testprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det visar text ritad med egen kod, rad för rad, på samma sätt som ansiktet (B31). Det finns inget LVGL och därmed inget färdigt typsnitt, så här finns tre typsnitt att välja mellan.

Testet svarar på tre frågor:

- Vilket typsnitt passar Lo? Text ska vara sällsynt på Lo, men när den syns ska den se ut att höra till.
- Går texten att läsa på den riktiga skärmen, på avstånd och nära?
- Hur lång tid tar det att rita och skicka en skärm med text?

Två skärmar behöver text (B18): säkert läge, med ansiktet, en gul statusring och en kort text, och en dold skärm med räknarna för omstarter. Texterna i testet är exempel.

## Läget

- Inte provat på kortet.
- Kompilerat med PlatformIO 2026-12-04, utan varningar i projektets egna filer. Kompilerat igen 2026-12-05 utan ändringar. Med alla tre typsnitten: flash 8,9 % (585 388 byte), RAM 10,6 % (34 792 byte). Med ett typsnitt: cirka 478 000 byte flash. Buffertarna för banden reserveras när programmet startar och räknas inte in i RAM-siffran.
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- Textritningen (`src/text.cpp`) är provkörd på en dator: alla tecken finns, all text ryms innanför cirkeln, och ritat i band om 20 rader, bara där något ändrats, blev bilden exakt samma som en hel omritning. Se Prov på datorn längre ned.

## Kandidaterna

Alla tre har licensen SIL OFL 1.1, som tillåter att typsnittet byggs in i firmware. Källor och licenstexter: [typsnitt/kallor.md](typsnitt/kallor.md).

| Typsnitt | Karaktär | Vikt | Versalhöjd stor / liten | Flash, båda storlekarna |
|---|---|---|---|---|
| Inter | Neutral grotesk, nära Brauns typsnitt. Rak och saklig | 500 | 32 / 22 punkter, 2,9 / 2,0 mm | 52 392 byte |
| Nunito | Rundade ändar, samma mjuka form som ögonens kapslar | 600 | 32 / 22 punkter, 2,9 / 2,0 mm | 54 680 byte |
| Atkinson Hyperlegible Next | Gjord för att vara lätt att läsa. Tydliga skillnader mellan lika tecken, nollan har snedstreck | 500 | 29 / 20 punkter, 2,6 / 1,8 mm | 52 330 byte |

Två storlekar per typsnitt: stor (44 punkter per em) för rubriker och säkert läge, liten (30 punkter per em) för räknarna och rad två. Skärmen har cirka 11 punkter per millimeter. Tecknen är siffror, A till Z, a till z, å ä ö Å Ä Ö, mellanslag och `. , : - % / ( ) + ?`. Siffrorna är lika breda, så att räknare inte hoppar i sidled.

Bilder från datorn, en per kandidat: [inter](test/bilder/inter.png), [nunito](test/bilder/nunito.png), [atkinson-hyperlegible-next](test/bilder/atkinson-hyperlegible-next.png). Varje bild visar säkert läge, räknarna, teckentavlan och en förstoring fyra gånger av kanterna.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/text-test` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
3. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`. Första bygget tar några minuter.
4. Öppna seriell monitor med **PlatformIO: Serial Monitor**. Ha den öppen under hela testet.
5. Titta på säkert läge en stund. Läs texten på armlängds avstånd och på det avstånd du brukar sitta från Lo.
6. Tryck på skärmen för att gå till räknarna, och en gång till för teckentavlan. Tryck `r` några gånger i monitorn när räknarna visas.
7. Tryck på skärmen igen. Då kommer nästa typsnitt, i säkert läge. Gör samma sak med alla tre.
8. Kopiera texten ur monitorn och klistra in den i chatten, och skriv vilket typsnitt du valde och varför.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Vad som händer

1. Säkert läge visas med Inter: ansiktet (uttrycket Vaken) i rörelse, den gula statusringen och två rader text under ögonen. Ansiktet går i 30 bilder per sekund.
2. Ett tryck på skärmen ger räknarskärmen: Omstarter, och en rad per orsak med antal.
3. Nästa tryck ger teckentavlan med alla tecken.
4. Nästa tryck ger säkert läge med nästa typsnitt: Nunito och sedan Atkinson Hyperlegible Next. Sedan börjar det om.

## Tangenter i monitorn

| Tangent | Gör |
|---|---|
| `s` | Nästa skärm |
| `k` | Nästa typsnitt |
| `r` | Räkna upp en räknare. Bara den raden ritas om |
| `m` | Mät skärmen igen |
| `h` | Visa hjälpen |

## Så läser du raderna

När en skärm visas ritas den hel, och tiderna skrivs:

```
Räknare, Inter: hel skärm rita 3,1 ms, skicka 21,4 ms. Bara texten 0,6 ms (210 rader med text i 9 bitar).
```

`rita` är tiden för att rita alla 412 rader, med ansiktet i säkert läge. `skicka` är tiden i anropen som skickar raderna. `Bara texten` är tiden för att rita texten ovanpå, utan bakgrund och utan att skicka.

Med `r` på räknarskärmen:

```
Räknare: strömfall 3, vakthund 0, krasch 1, vanlig start 37. 24 rader omritade, rita 0,3 ms, skicka 1,2 ms.
```

I säkert läge kommer en rad per sekund, som i animeringstestet:

```
Säkert läge  30,0 bilder/s | rader 101 (max 160) | rita 2,4 | skicka 5,3 | arbete 7,9 (max 10,2) av 33,3 ms
```

Siffrorna i exemplen är påhittade. Tiderna är millisekunder per bild. Är `arbete (max)` mindre än 33,3 ms hinner kortet med 30 bilder per sekund trots texten.

## Titta på skärmen när du väljer

- **Läsbarhet på avstånd:** går "Säkert läge" att läsa där du sitter? Rad två är mindre. Går den att läsa?
- **Läsbarhet nära:** går räknarna att läsa utan att kisa? Den dolda skärmen läses nära, så den får vara mindre.
- **Å, ä och ö:** sitter ringen och prickarna tydligt, och krockar de inte med raden ovanför?
- **Kanterna:** är bokstävernas kanter jämna, eller syns trappsteg? Ser texten tunnare eller fetare ut än på bilderna?
- **Lika tecken:** skiljer sig 0 och O, 1, l och I? Atkinson är gjord för det.
- **Formen:** vilken passar Lo bäst bredvid ögonen? Nunitos runda ändar liknar ögonens form. Inter ligger närmast Brauns saklighet. Atkinson är tydligast.
- **Färgen:** texten har ögonens ljusa grågröna (`#D3D8D2`), etiketterna en svagare ton av samma färg och ringen statusgul (`#F1B73A`). Hör de ihop?

## Resultat

Fylls i efter körningen.

| Mätning | Inter | Nunito | Atkinson |
|---|---|---|---|
| Säkert läge, hel skärm: rita och skicka (ms) | | | |
| Bara texten (ms) | | | |
| Räknare, en rad omritad (ms) | | | |
| Säkert läge, arbete max (ms) | | | |
| Läsbart på avstånd | | | |
| Läsbart nära | | | |
| Passar Lo | | | |

Valt typsnitt:

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Startar kortet, byter skärm och typsnitt, mäter tiderna, läser tangenter och pekyta |
| `src/text.h`, `src/text.cpp` | Textritningen: Skylt med textbitar, ritning rad för rad, ändrade rader. Ingen Arduino-kod och ingen dynamisk minnesallokering |
| `src/typsnitt.h` | Hur typsnitten är lagrade |
| `src/typsnitt.cpp` | Typsnittstabellen. Genererad av `typsnitt/skapa-typsnitt.py`, ändras inte för hand |
| `src/skarmar.h`, `src/skarmar.cpp` | De tre skärmarna och den gula ringen. Ingen Arduino-kod |
| `src/ansikte.h`, `src/ansikte.cpp` | Ansiktet. En oförändrad kopia från `firmware/ansikte-test` |
| `src/waveshare/` | Waveshares drivrutiner. En oförändrad kopia från `firmware/ansikte-test` |
| `typsnitt/` | Typsnittsfilerna, licenstexterna, [kallor.md](typsnitt/kallor.md) och skriptet som gör tabellen |
| `test/` | Prov på datorn: `prov.cpp`, `Makefile` och bilderna i `bilder/` |

Ansiktet ritar sin egen ring bara när Lo lyssnar, och då grön. Här ritas den gula ringen ovanpå, i `skarmar.cpp`. I `firmware/lo` bör ringens färg bli ett val i ansiktet i stället.

## Så ritas texten

Varje tecken är en liten bitmapp med täckning: hur mycket av varje bildpunkt tecknet täcker, i 16 nivåer (fyra bitar). När en rad ritas blandas textens färg in med täckningen som styrka, på samma sätt som ansiktet blandar ögonens färg mot svart. Därför blir kanterna jämna.

Text läggs i en `Skylt` som textbitar med typsnitt, färg, plats och justering (vänster, mitten, höger). Tecknens platser räknas ut när texten läggs eller byts, med kerning (avstånd mellan bestämda par, som T och a). När en rad ritas går koden bara igenom de tecken som rör raden.

Ritningen följer samma villkor som ansiktet: ingen hel bild sparas, varje rad ritas från noll, och raderna skickas i full bredd i band om högst 20 rader med två buffertar som turas om. Ordningen per rad är ansiktet, ringen och sist texten. Skylten håller reda på vilka rader en byggd eller bytt text rör. De slås ihop med ansiktets ändrade rader, så att varje rad ritas en gång per bild.

Skärmen är rund. `Skylt::ryms()` svarar på om all text ligger innanför en cirkel med radien 184 punkter, alltså minst 12 punkter (cirka 1 mm) innanför statusringen. `text::platsBredd(y0, y1)` säger hur bred en rad får vara på en viss höjd. I säkert läge får rad två vara cirka 240 punkter bred. "Servona är av" ryms, men "Väntar på ny version" gör det inte i den lilla storleken.

## Prov på datorn

Kräver `g++` och `make`. I `firmware/text-test/test`:

```
make          # alla prov och bilderna, knappt en minut
make snabb    # färre varv och inga bilder
```

Provet byggs med kontroller för minnesfel (AddressSanitizer och UBSan). Det kontrollerar:

- att alla tecken finns i båda storlekarna, att siffrorna är lika breda och att tabellerna är sorterade,
- att all text ryms innanför cirkeln, också räknare med fem siffror, att etikett och tal inte krockar, och att texten i säkert läge börjar under ögonen,
- att band om 20 och 7 rader ger samma bild som en hel omritning,
- säkert läge med rörligt ansikte i 3000 bilder, där texten och färgen byts då och då: bara ändrade rader ritade, i band om 20, jämfört med en hel omritning varje bild,
- räknare som byts 2000 gånger, och slumpad text (också felaktig UTF-8 och tecken som saknas) på slumpade platser, också utanför skärmen, 3000 gånger.

Resultat 2026-12-04: alla prov gick igenom för alla tre typsnitten. Alla bilder var exakt lika. Texten i säkert läge börjar på rad 272 till 274 och ögonen slutar på rad 242. Yttersta teckenhörnet ligger 155 till 170 punkter från mitten, gränsen är 184. Ett byte av ett tal på räknarskärmen ritar om cirka 18 rader.

## Byta storlek eller tecken

Storlekar, vikter och tecken står överst i `typsnitt/skapa-typsnitt.py`. Ändra där och kör om skriptet, se [typsnitt/kallor.md](typsnitt/kallor.md). Kör sedan proven på datorn och titta på bilderna. När valet är gjort görs tabellen med bara det typsnittet, till exempel `python3 skapa-typsnitt.py inter`.
