# Rörelsetest på bänken

Testprogram för testbänken med ESP32 WROOM-32 och ett servo i taget ([testbank.html](../../docs/testbank.html)). Det kör modulerna `servo` och `rorelse` ur firmwareplanen (B18, [granskningen](../../docs/granskning-v1.md) del 5) på ett riktigt servo, innan servona kan kopplas till skärmkortet.

- `servo` räknar pulsen till två servon: mjuka rörelser med högsta fart och acceleration, gränser i tre lager, släppa och ta tillbaka (B10, B12, B14).
- `rorelse` delar en önskad blick mellan skärmen och servona: ögonen leder, huvudet följer, och varje uttryck har en hållning (B10).
- Samma rörelse syns i [beteendeskissen](../../docs/beteende-skiss.html), där Lo visas uppifrån och från sidan. C++-koden är en rak översättning av skissens block RORELSE, och proven jämför dem.

Alla tal är startvärden. De sätts när huvudet rör sig på riktigt.

## Läget

- **Kompilerat med PlatformIO 2026-12-05** för WROOM-kortet (espressif32 6.9.0, ESP32Servo 3.0.6): flash 22,9 % (299 941 byte av 1 310 720), RAM 6,8 % (22 324 byte). Koden skrevs på en dator utan PlatformIO. Kompilatorn hittade inga fel och inga varningar i projektets egna filer, inte heller med `-Wall -Wextra`, och inget behövde ändras. **Inte provat på bänken.**
- Modulerna (`servo`, `rorelse`, `bank`) är provkörda på en dator, med double och med float. Se Prov på datorn nedan.
- `main.cpp` och `lim-esp32servo.cpp` provas också på datorn mot påhittade Arduino-filer (`test/pahitt/`), som ett komplement till kompileringen.
- `skarmkort/lim-ledc.*` är limmet för skärmkortet (LEDC på GPIO12 och GPIO13, B13). Det används inte av bänkprogrammet. Kompilerat för skärmkortet 2026-12-05 i ett tillfälligt projekt utanför repot (`firmware/lo/platformio.ini`, limfilen, `servo.*` och en kort `main.cpp`), utan fel och utan varningar. Inte provat på kortet. **Öppet:** `ledcAttach` tar lägsta lediga kanal, och kanal 0 och 1 delar timer. Startas bakgrundsljuset först (kanal 0, 20 kHz) får vridservot kanal 1 och ställer om samma timer till 50 Hz och 14 bitar. Se kommentaren i `lim-ledc.cpp`.

## Filer

| Fil | Innehåll |
|---|---|
| `src/servo.*` | Puls till två servon. Ingen Arduino-kod |
| `src/rorelse.*` | Blicken leder, huvudet följer, hållning per uttryck. Ingen Arduino-kod |
| `src/bank.*` | Bänkprogrammets kommandon och logg. Ingen Arduino-kod |
| `src/lim-esp32servo.*` | Limmet mot biblioteket ESP32Servo 3.0.6 |
| `src/main.cpp` | Seriell monitor, takten 50 gånger per sekund |
| `skarmkort/lim-ledc.*` | Limmet för skärmkortet. Kompilerat i ett tillfälligt projekt, inte provat |
| `test/` | Prov på datorn (`make`) |

## Så kör du

Samma koppling som servotestet: servot på G18, ström från USB. Inget annat behövs.

1. Koppla ur USB. Koppla servot märkt **V** till bänken enligt [testbank.html](../../docs/testbank.html): signal till G18.
2. Öppna mappen `firmware/rorelse-test` i VS Code med **File → Open Folder**. Just den mappen, inte hela repot.
3. Koppla in USB. Klicka på **PlatformIO: Upload** och vänta på `SUCCESS`. Står det `Connecting...` länge: håll inne **BOOT** tills procenten börjar räknas.
4. Öppna **PlatformIO: Serial Monitor**. Hjälpen visas. Servot har ingen puls och ska stå still.
5. Titta på hornet. Står det rakt (som efter `101` för V eller `99` för L i servotestet) är det 0 grader här. Står det snett: skriv `m` och ungefär hur många grader, till exempel `m 20`. Skriv sedan `t`. Servot får puls där det står. Skriv `s` för att släppa.
6. Skriv `30`, vänta, `-30`, vänta, `0`. Titta på start och stopp.
7. Skriv `g 40 15` och, medan servot rör sig, `-20`. Titta på bytet.
8. Skriv `g 20 10` och sedan `g -20 10`. Skriv `f 5` och sedan `g 20 5`. Jämför de två farterna.
9. Skriv `u nyfiken`, vänta tills det står `Programmet är klart.`, och gör samma med `u skeptisk` och `r hoppar`.
10. Skriv `b`. Förloppet tar 36 sekunder. Titta på servot och läs blickens värde i loggen.
11. Släppa och ta tillbaka: skriv `20` och vänta tills det står `Släppt.` Vrid hornet försiktigt och långsamt för hand till ungefär 0 grader. Skriv `t`. Servot får puls där det tror att det står (20) och rycker dit. Skriv `s`, vrid hornet till ungefär 0 igen, skriv `m 0` och sedan `t`. Nu ska det inte rycka.
12. Skriv `30` och direkt `n` medan servot rör sig. Servot ska sluta direkt. Skriv `n` igen.
13. Koppla ur USB, byt till servot märkt **L**, koppla in USB och skriv `l`. Gör om steg 5 till 10. Lutningen går bara från -5 till +18 grader.
14. Kopiera texten ur monitorn och klistra in den i chatten, tillsammans med vad du såg.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

## Titta efter

- **Mjuk start och stopp:** servot ska börja långsamt, gå jämnt och bromsa in. Inget ryck i början eller slutet.
- **Inga hack vid nytt mål** (steg 7): servot ska bromsa och vända i en båge, utan att stanna tvärt eller hoppa.
- **10 grader per sekund** (steg 8): syns rörelsen som små steg i stället för en jämn rörelse? Syns stegen också vid 5? B10 säger att servot inte rörs långsammare än 10, och det här visar om gränsen ligger rätt.
- **Ryck när pulsen kommer tillbaka** (steg 5 och 11): hoppar servot när det får puls efter att ha varit släppt, fast det står där programmet tror? Hur många grader?
- **Surr:** hörs servot när det står still med puls? När det är släppt ska det vara tyst.
- **Uttrycken** (steg 9): ser hållningen ut som uttrycket? Är farten lagom?
- **Blicken leder** (steg 10): i loggen flyttar sig `ögon` direkt till blicken, och huvudet startar cirka 0,2 s senare. Känns väntan rätt när du ser servot?

## Kommandon

Skriv och tryck Enter. Hjälpen visas med `h`.

| Kommando | Gör |
|---|---|
| `v`, `l` | Servot spelar vridning (V) eller lutning (L): mittläge, gränser och fart |
| `20` | Gå till 20 grader med högsta farten (vrid 60, lut 40 grader per sekund) |
| `g 20 15` | Gå till 20 grader med 15 grader per sekund |
| `u nyfiken` | Spela ett uttrycks hållning i 8 s, sedan Vaken i 8 s. Namnen: vaken nyfiken glad forvanad skeptisk trott grater svettas pratar lyssnar sover |
| `r hoppar` | Spela en reaktion: hoppar, kisar, tittar |
| `b` | Blicken leder: fem blickar på 36 s. Blicken, ögonen och vinkeln skrivs i loggen |
| `s` | Släpp: ingen puls när servot står still |
| `t` | Ta tillbaka: puls där servot står, och håll kvar tills `s` |
| `m 5` | Servot står på 5 grader just nu. Tas bara emot utan puls. Gör det som rörelsesensorn gör för lutningen i roboten (B14) |
| `n` | Vält: pulsen bort direkt, inga kommandon tas emot. `n` igen: Lo står |
| `a` | Släpp i vila av eller på. På från början (B14) |
| `f 5` | Lägsta fart i grader per sekund. 10 från början (B10) |
| `k 1566 10.56 1` | Mittläge i mikrosekunder, mikrosekunder per grad och riktning, för det valda servot |
| `p` | Visa läget |
| `x` | Avbryt ett pågående program |

Loggen skriver en rad var 0,1 sekund medan servot rör sig, och när pulsen kommer och går:

```
Puls på.  249.44 s  vrid   0.00 grader    0.0 grader/s  puls 1283 steg 1566.2 us
          249.58 s  vrid   1.96 grader   28.0 grader/s  puls 1300 steg 1586.9 us
Framme.   249.84 s  vrid   7.50 grader    0.0 grader/s  puls 1348 steg 1645.5 us
Släppt.   250.16 s  vrid   7.50 grader    0.0 grader/s  ingen puls
```

Pulsen räknas i steg om 1,22 mikrosekunder (50 Hz och 14 bitar, granskningen del 5). Biblioteket ställs på samma upplösning. Med bibliotekets egen inställning, 10 bitar, vore ett steg 19,5 mikrosekunder, cirka 1,9 grader.

## Vinklar och gränser

0 grader är mittläget: 1566 mikrosekunder för V och 1545 för L, testbänkens 101 och 99 med servotestets skala (500 till 2400 över 180 grader). Plus är högre puls. I roboten bestäms riktningen när hornen monteras, och mittlägena mäts om (B18).

| | Vrid | Lut |
|---|---|---|
| Programmet använder (B10) | −40 till +40 | −5 till +18 |
| Mjukvarugränsen (B12): inget kommando kommer utanför | −45 till +45 | −8 till +20 |
| Det servot tål | 500 till 2400 mikrosekunder | samma |
| Högsta fart (B10) | 60 grader per sekund | 40 |
| Högsta acceleration (förslag) | 200 grader per sekund² | 150 |
| Viloläge (B10) | 0 | +10 |

## Huvudets hållning per uttryck

Förslag. Vrid och lut i grader, sned görs på skärmen. Fart är andel av axelns högsta fart. Följer är hur mycket av blicken huvudet tar (1 är 60 % av blickens vinkel, B10).

| Uttryck | Vrid | Lut | Sned | Fart | Följer | Tanken |
|---|---|---|---|---|---|---|
| Vaken | 0 | +10 | 0 | 50 % | 1 | Viloläget, ser upp mot den som sitter vid bordet |
| Nyfiken | 0 | +16 | +9 | 70 % | 1 | Sträcker sig upp, huvudet på sned |
| Glad | 0 | +14 | 0 | 60 % | 0,7 | Lyfter ansiktet mot dig |
| Förvånad | 0 | +17 | 0 | 100 % | 0,5 | Rycker upp huvudet. Också när Lo hoppar till |
| Skeptisk | −12 | +6 | −5 | 40 % | 0,3 | Vänder bort huvudet och sänker det lite. Ögonen tittar kvar |
| Trött | 0 | +3 | −3 | 30 % | 0,5 | Huvudet sjunker |
| Gråter | 0 | −3 | 0 | 30 % | 0,3 | Hänger med huvudet |
| Svettas | 0 | +13 | 0 | 60 % | 0 | Spänd och stilla. Darrningen görs på skärmen |
| Pratar | 0 | +14 | 0 | 50 % | 0,5 | Vänd mot dig |
| Lyssnar | 0 | +16 | +6 | 50 % | 0 | På sned och stilla. Servona tysta medan mikrofonen lyssnar |
| Sover | 0 | −4 | −4 | 30 % | 0 | Nedsjunket, vridningen i mitten |

| Reaktion | Huvudet |
|---|---|
| Hoppar till | Förvånads hållning direkt, utan att vänta på vila. Startar 0,16 s efter blicken |
| Tittar (efter en petning) | 4 grader mer uppåt och följer blicken helt i 3 s. Startar direkt |
| Kisar nöjt (efter en klapp) | 4 grader mer på sned i 1,5 s, bara på skärmen. Servona står still |

Övriga regler: rörelser under 4 grader i vridning och 3 i lutning görs bara med ögonen. Huvudet vilar minst 6 s mellan rörelser som blicken eller hållningen ber om. Ett finger på skärmen kopplar in servona så att de håller emot. Vält stoppar allt.

## Puls på servona (B14)

Servona släpps 0,3 s efter varje rörelse. Proven kör skissens beteendemodell och blick genom `rorelse` och räknar hur stor del av tiden något servo har puls:

| Förlopp | Puls | Vrid | Lut | Gånger per minut |
|---|---|---|---|---|
| Vanligt: tio minuter med en petning, klapp eller knuff var 40:e sekund | **9 %** | 7 % | 8 % | 6,7 |
| Samma, de fyra minuterna ifred efteråt | 2 % | 1 % | 2 % | 1,5 |
| Livligt: en händelse var 10:e sekund i fem minuter | 16 % | 13 % | 13 % | 10,2 |
| Ensam: vaken tills Lo somnar | 5 % | 5 % | 3 % | 4,4 |
| Sover | 0 % | | | |

Varje gång är cirka 0,8 s: rörelsen och 0,3 s stilla. Talen beror mest på vilan på 6 s mellan rörelser (`rorelse::K.vilaMinst`).

## Prov på datorn

I `test/`, med g++ (eller clang++) och node:

```
make            alla prov
make servo      fart, acceleration, gränser, släppa och ta tillbaka
make rorelse    servo och rorelse mot blocket RORELSE i skissen, och pulsen ovan
make bank       bänkprogrammets kommandon
make lim        main.cpp och limmet mot påhittade Arduino-filer
make rent       tar bort bygg/
```

På en Mac: `make CXX="clang++ -isysroot /Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk"`.

Det proven visar (2026-12-05):

- **Fart och acceleration:** 400 000 steg med 32 350 slumpade mål, 22 989 av dem mitt i en rörelse. Farten och accelerationen överskrids aldrig (högst 1,00000 av gränsen med double, 1,00007 med float), och läget hoppar aldrig. 3 877 rörelser från vila börjar och slutar stilla, exakt på målet.
- **Gränser:** 600 000 vilda kommandon (inte ett tal, oändligt, ±10³⁰, axlar som inte finns, orimliga kalibreringar) och 30 185 rader slumpad text till bänkprogrammet. Ingen puls utanför mjukvarugränsen.
- **Släppa och ta tillbaka:** första pulsen efter återtag ligger där huvudet står, också när lutningen mätts till ett annat läge.
- **Skissen och C++:** 136 675 rader i åtta förlopp. Med double är största skillnaden 3,6·10⁻¹⁵. Med float skiljer 0,54 % av raderna mer än 0,05, när ett beslut vid en tröskel faller åt andra hållet. Största skillnad i vinkel 0,6 grader.
- **Blicken leder:** ögonen flyttar sig direkt, huvudet syns röra sig efter 0,22 s (0,16 s efter en reaktion) och tar 60 % av vinkeln.

## Antaganden

- **Accelerationen** 200 och 150 grader per sekund² är ett förslag. Med dem tar en rörelse på 30 grader cirka 0,8 s, och den minsta rörelse servot gör är 0,5 grader.
- **Blickens skala:** 24 bildpunkter på skärmen motsvarar cirka 15 grader (granskningen, fråga 1), alltså 0,625 grader per bildpunkt.
- **Väntan före huvudet:** 0,17 s efter blicken, 0,11 s efter en reaktion. Huvudet syns röra sig två steg senare (första pulsen, sedan rörelsen).
- **Plus är högre puls** på bänken. I roboten avgörs riktningen när hornen sitter.
- **ESP32Servo:** `setTimerWidth(14)` måste anropas efter `attach()`, eftersom `attach()` sätter tillbaka 10 bitar. Läst i bibliotekets källkod för 3.0.6.
