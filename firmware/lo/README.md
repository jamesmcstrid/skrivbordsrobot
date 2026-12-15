# Lo, robotens firmware

Robotens eget program för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Lo väljer ansiktsuttryck själv: beteendemodellen från [beteendeskissen](../../docs/beteende-skiss.html) (förslag F3) styr ansiktet från [animeringstestet](../ansikte-test/README.md) (B30, B31). Händelserna kommer från modulen `sinnen`: petning och klapp från pekytan, knuff, lyft, skakning och vält från rörelsesensorn (B15, B16, B18).

Sedan 2026-12-05 har Lo också skyddet och nätet från [skyddstestet](../skydd-test/README.md) (B18, B33): räknare för omstarter, säkert läge efter tre onormala omstarter i rad, vakthund på huvudslingan, Wi-Fi och uppdatering via nätet med väg tillbaka till den förra versionen. En statusring och en kort text ovanpå ansiktet visar säkert läge och uppdateringar. Se [Skyddet och nätet](#skyddet-och-nätet).

Sedan 2026-12-05 styr beteendet också huvudet: modulerna `servo` och `rorelse` från [rörelsetestet](../rorelse-test/README.md) ger puls till vridservot på GPIO12 och lutservot på GPIO13 (B10, B13, B14). Blicken leder och huvudet följer, varje uttryck har en hållning, och huvudet på sned görs på skärmen. Se [Huvudet och servona](#huvudet-och-servona). Kompilerat med PlatformIO, inte provat på kortet.

Sedan 2026-12-14 går Lo att släcka: tre snabba tryck på skärmen gör skärmen svart och tar bort pulsen från servona, och tre snabba tryck till tänder Lo igen (B39). Se [Släckt läge](#släckt-läge). Provat på datorn och kompilerat med PlatformIO 2026-12-15. Inte provat på kortet.

Sedan 2026-12-14 händer det också saker utan att någon rör vid Lo (B40, B41). Korta bud över Wi-Fi säger till när någon väntar på dig, när något blev klart och när något gick bra eller fel. Klockan från nätet ger Lo en dygnsrytm: på natten somnar Lo om fort, och på dagen vaknar en sovande Lo till en stund då och då och ser sig om. Och Lo minns hur den har blivit behandlad: tryggheten växer av klappar, sjunker av skakningar, sparas på kortet och ändrar hur Lo svarar. Se [Livet: bud, dygn och minne](#livet-bud-dygn-och-minne). Provat på datorn och kompilerat med PlatformIO 2026-12-15. Inte provat på kortet.

Alla händelser går också att ge med tangenter i seriell monitor, utan att röra kortet.

`firmware/lo` är sedan 2026-12-05 hemmet för `sinnen`. Kopian i [sensortestet](../sensor-test/README.md) är kvar som den var och används för inspelningen. Samma dag blev `firmware/lo` hemmet för `skydd`, `intyg`, `nat`, `skydd-kort` och `verktyg/hemligt.py`, och för `servo` och `rorelse`. Kopiorna i skyddstestet och rörelsetestet har samma kod. Limmet `lim-ledc` flyttades hit från rörelsetestet.

## Läget

- **Kompilerat med PlatformIO 2026-12-05,** med sinnena, skyddet, nätet, statusringen och huvudet inkopplade. Utan `hemligt.ini`: flash 9,6 % (629 380 byte), RAM 11,2 % (36 848 byte). Med påhittade uppgifter i en tillfällig `hemligt.ini`: flash 19,0 % (1 243 852 byte), RAM 20,0 % (65 492 byte). Procenten räknas på en programplats, 6 400 kB. Miljön `ota` blir lika stor, `ota-trasig-krasch` 156 till 160 byte större. `ota-trasig-utan-nat` startar aldrig Wi-Fi, så med uppgifter blir den bara 11,0 % (723 144 byte), RAM 12,6 % (41 360 byte). Alla fyra miljöerna byggde utan fel, med och utan `hemligt.ini`, och koden behövde inga ändringar. Inga varningar i projektets egna filer med `-Wall -Wextra`, inte heller när ramverkets `-Wno-unused-parameter`, `-Wno-sign-compare`, `-Wno-enum-conversion` och `-Wno-missing-field-initializers` togs bort. Rollback är på i bygget (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`) och `partitions.bin` har `app0` och `app1` på 6 400 kB var. Inte provat på kortet.
- Versionen med sinnena, före skyddet och huvudet, var flash 6,7 % (438 480 byte), RAM 9,5 % (31 096 byte).
- Versionen före sinnena, committad 2026-12-04, var flash 6,5 % (426 596 byte), RAM 9,2 % (30 296 byte).
- Expandern startas med EXIO4 och EXIO5 som ingångar, `TCA9554PWR_Init(0x18)`, eftersom rörelsesensorns avbrottsstift sitter där. Förklaringen står i [sensortestets README](../sensor-test/README.md#avbrottsstiften). Inte provat på kortet.
- **Provkört på en dator:**
  - Sinnena i firmware/lo: 23 prov av `sinnen` med konstgjorda signaler, alla godkända med 50 olika brus. Se [Prov på datorn](#prov-på-datorn).
  - Takten: knuff, skakning, lyft och vält hittas i 20 av 20 körningar när sensorn läses som `main.cpp` gör, med uppskattade tider för varje del av slingan. Se [Takten](#takten).
  - Kedjan: nitton förlopp från konstgjorda sensor- och pekvärden till uttrycket på skärmen, med huvudet igång, alla godkända med tio olika grunder. Fem minuters stillhet ger inga händelser. Sex av förloppen är nya 2026-12-14: ett gäller släckt läge och fem gäller bud, dygn och minne.
  - Beteendemodellen mot skissens JavaScript: 105 601 steg i 23 förlopp sedan 2026-12-15 (56 539 steg i tio förlopp före B40 och B41). Med double blir talen desamma som skissens (största avvikelse 9e-14). Med float, som på kortet, är största avvikelsen 5e-4, och fem gånger passeras en tröskel en bild senare. Det väntade ur skissen stämmer: trött efter 84,6 s, sover efter 168 s, den fjärde petningen ger Skeptisk, den fjärde knuffen ger Gråter. Välter Lo mitt i ett lyft gråter den efter res upp, och oron har lagt sig efter 15 s (ny 2026-12-05). Med natt 0 och trygghet 0 räknar modellen exakt som före B40 och B41.
  - Ritningen: 120 000 bilder med slumpade händelser, styrkor och reaktioner, varav 30 000 med huvudets rörelse utifrån. De ändrade raderna gav exakt samma bild som en hel omritning.
  - Huvudets rörelse utifrån (B10, ny 2026-12-05): hela ansiktet kan lutas och blicken förskjutas, så som `rorelse` räknar ut dem. Utan anrop ritas ansiktet exakt som förut. Se [Ansiktet utifrån](#ansiktet-utifrån). Inte provat på kortet. `rorelse` är inkopplad sedan samma dag, genom `huvud`.
  - Blinkningar som skulle ha börjat under ett hopp skjuts upp till första bilden efter hoppet (ny 2026-12-05). Förut kunde resten av en blinkning, till exempel andra halvan av en dubbel, synas direkt efter hoppet. Beteendeskissen gör likadant. Inte provat på kortet.
  - Klockan: trettio dygn i 30 bilder per sekund. Ansiktet hoppar med blicken och blinkar exakt lika efter trettio dygn som vid start. Se [Klockan](#klockan).
  - Bilder ritade av C++-koden ligger i [test/bilder/](test/bilder/). De är jämförda med skissen i en webbläsare.
  - Huvudet (ny 2026-12-05): `servo` och `rorelse` ger samma tal som skissens block RORELSE, och kopplingen i `huvud` är provad i åtta delar. Se [Huvudet och servona](#huvudet-och-servona) och [Prov på datorn](#prov-på-datorn).
- **Skyddet, nätet och statusringen (2026-12-05) är kompilerade med PlatformIO samma dag,** utan ändringar. `skydd`, `intyg`, `nat`, `skydd-kort` och `verktyg/hemligt.py` har samma kod som i skyddstestet. Nytt här är kopplingen i `main.cpp` och modulen `status`, med texten från texttestet (`text`, `typsnitt`). `status`, `skydd`, `intyg` och `hemligt.py` är också provkörda på datorn. Typsnitten, skyddet och huvudet gjorde programmet cirka 191 kB större än versionen med sinnena, och Wi-Fi med uppgifter cirka 614 kB till.
- **Huvudet (2026-12-05) är kompilerat med PlatformIO samma dag,** utan ändringar. `servo` och `rorelse` har samma kod som i rörelsetestet. `lim-ledc` kompilerade med `ledcAttachChannel` på kanal 2 och 3 mot Arduino-ESP32 3.1.1. Nytt är modulen `huvud` och kopplingen i `main.cpp`. `huvud`, `servo` och `rorelse` är också provkörda på datorn.
- **Provat på kortet 2026-12-05:** bildtakten (30 bilder per sekund), ansiktet på skärmen, sensorn, sinnena (petning, klapp, knuff, lyft, ställ ner, skakning, vält, res upp), skyddets räknare, säkert läge, vakthunden, statusringen, Wi-Fi, uppdatering via nätet med intyg och väg tillbaka (`ota-trasig-krasch`), tangenterna och huvudet utan servon. Kortet måste stå stadigt vid start, annars blir sensorn aldrig redo. Ett fel hittades: välter Lo mitt i ett lyft stod oron kvar efter res upp. Rättat samma kväll i `beteende` och i beteendeskissen, med prov i `modell-prov.js` och `kedja-prov.cpp`. Rättningen är provad på kortet. Se [build-loggen](../../docs/build-log.md).
- **Släckt läge (2026-12-14) är skrivet på en dator utan PlatformIO.** Modulen `slackt` och kopplingen till servona och `sinnen` är provkörda med `clang++`, se [Prov på datorn](#prov-på-datorn). `main.cpp` syntaxprovades då bara mot stubbar. Kompilerat med PlatformIO 2026-12-15, se nästa punkt. Inte provat på kortet.
- **Livet (2026-12-14, B40 och B41) är skrivet på en dator utan PlatformIO.** Modulerna `bud`, `dygn`, `minne` och `liv`, tilläggen i modellen och `verktyg/bud.py` är provkörda med `clang++` och `python3`, se [Prov på datorn](#prov-på-datorn). `main.cpp`, `bud-kort.cpp`, `dygn-kort.cpp` och `minne-kort.cpp` är bara syntaxprovade mot stubbar. Anropen till ramverket (UDP, SNTP och Preferences) är lästa i källkoden för Arduino-ESP32 3.1.1, inte körda. Inte provat på kortet.
- **Kompilerat med PlatformIO 2026-12-15,** första gången med släckt läge och livet, på Dennis Windows-dator: miljön `ota` med `hemligt.ini` byggde utan fel och utan ändringar i koden. Flash 19,4 % (1 272 720 byte), RAM 20,2 % (66 220 byte). Det är 28 868 byte flash och 728 byte RAM mer än 2026-12-05. Varningarna är inte granskade, och de andra tre miljöerna är inte byggda. Uppladdat via nätet samma dag. Om versionen blev intygad och vad Lo gör är inte rapporterat än. `bud-kort.cpp` och `dygn-kort.cpp` följer med även i bygget utan `hemligt.ini`, där de aldrig öppnar något eftersom Wi-Fi står av. Det bygget blir alltså större än 9,6 %, hur mycket är inte mätt.
- **Inte provat på kortet:** `ota-trasig-utan-nat`, den röda ringen, om texten krockar med ögonen när Lo tittar nedåt, servona och huvudets rörelse på bänken, och allt som är nytt 2026-12-14: trippeltrycket och släckt läge, buden, klockan, väckningarna och minnet.
- **Uppladdning via nätet från Windows:** Wi-Fi-nätet måste vara privat, brandväggen måste släppa in TCP 31501 från det lokala nätet, och Tailscale får inte ha en väg till hemnätet medan uppladdningen pågår. Uppladdningen ska gå ut på port 31501: kör `$env:PLATFORMIO_UPLOAD_FLAGS = "--host_port=31501"` i PowerShell-fönstret först. Går kortets namn med `.local` inte att slå upp (hände 2026-12-15): skriv kortets adress i `kortets_adress` i `hemligt.ini`. Då hittar också `verktyg/bud.py` kortet. Se [build-loggen](../../docs/build-log.md).
- **Alla trösklar i `sinnen` är gissade.** De står i `src/sinnen.h` och är märkta GISSAT. De sätts efter inspelningen med sensortestet.
- **Gränserna för trippeltrycket är gissade.** De står i `src/slackt.h` och är märkta GISSAT.
- **Alla tal för dygnet, minnet och scenerna är gissade.** De står i `src/dygn.h`, `src/minne.h`, `src/liv.cpp` och sist i `Konstanter` i `src/beteende.h`.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Ställ kortet upprätt med skärmen mot dig, stadigt mot något tungt, till exempel en bok. Lägg kabeln så att den inte drar i kortet.
2. Koppla skärmkortet till datorn med USB-C.
3. Öppna mappen `firmware/lo` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
4. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`. Första bygget tar några minuter. Blir det fel: kopiera hela felutskriften till chatten.
5. Öppna seriell monitor med **PlatformIO: Serial Monitor**. Rör inte kortet de första två sekunderna.
6. Läs raderna om starten. Väntat: `Start: omstart via USB (ESP-IDF ...)` eller `ström på`, `vanligt läge`, `Versionen kör från app0. Behöver inget intyg.` och `Wi-Fi står av: programmet byggdes utan hemligt.ini.` Står det `vakthund` eller `annat` efter flashningen: skriv av siffran efter `ESP-IDF` och säg till.
7. Läs raden om rörelsesensorn. Väntat: `Rörelsesensor QMI8658 på 0x6B, revision ... CTRL2=23 CTRL3=63 CTRL5=11 CTRL7=43. I vila 1,0.. g.` Står det `Ingen rörelsesensor` eller `orimliga värden` fungerar Lo ändå med pekytan. Gå vidare och skriv det i chatten.
8. Låt Lo vara i en minut och se att raderna kommer en gång per sekund, med 30 bilder per sekund.
9. Tryck `l`. Tio rader per sekund börjar med `Sensor`. Står det `redo` sist på raden är sensorn redo. Tryck `l` igen för att stänga av.
10. Peta på skärmen några gånger med en sekund emellan. Lo blir nyfiken, sedan skeptisk. Raderna säger `Peta (sinnen)`.
11. Dra fingret fram och tillbaka över skärmen. Lo kisar nöjt (`Klapp (sinnen)`).
12. Knacka med knogen i bordet cirka 10 cm från kortet, tre gånger med några sekunder emellan. Lo hoppar till (`Knuff (sinnen)`).
13. Lyft kortet lugnt, håll det i luften i tre sekunder och ställ tillbaka det upprätt. Lo hoppar till och blir orolig (`Lyft`, sedan `Ställ ner`).
14. Lyft kortet och skaka det i två sekunder. Ställ tillbaka. Lo svettas (`Lyft`, `Skaka`, `Ställ ner`).
15. Lägg kortet på sidan i tre sekunder och ställ upp det igen. Lo ser förvånad ut och gråter sedan (`Välter`, `Res upp`).
16. Hände något som inte skulle hända, eller inte hände det som skulle: tryck `l`, gör om det och titta på raderna `Stöt` och `Beröring`. De säger varför.
17. Tryck `3`, och `6` två gånger, för att prova tangenterna. Raderna säger `(tangent)`.
18. Kopiera texten ur monitorn och klistra in den i chatten, med det du såg på skärmen.

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Har kortet redan ett program med Wi-Fi och uppdatering via nätet går det utan USB: `pio run -e ota -t upload`, se [Miljöerna](#miljöerna). Då behövs `hemligt.ini` i den här mappen, med samma namn på kortet och samma lösenord för uppdatering som programmet på kortet byggdes med. Stegen 10 till 15 går att göra utan monitorn.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

Står kortet inte upprätt vid start lär sig sensorn fel läge som upprätt. Ställ det upprätt, vänta en sekund och tryck `u`.

## Skyddet och nätet

Samma moduler och regler som i [skyddstestet](../skydd-test/README.md), flyttade hit 2026-12-05 (B18, B33). Reglerna för räknarna, vilka omstarter som räknas som onormala och vägen tillbaka står där, under [Reglerna i skydd](../skydd-test/README.md#reglerna-i-skydd) och [Vägen tillbaka](../skydd-test/README.md#vägen-tillbaka). Här står det som är annorlunda i Lo.

- **Starten** följer granskningen (del 5, Start utan ryck): en sekund väntan, sedan orsaken till starten och läget, och först därefter skärmen, sensorn och Wi-Fi. Vakthunden startas med läget, 5 sekunder, och matas en gång per bild.
- **Säkert läge** kommer efter tre onormala omstarter i rad, var och en inom en minut efter start. Då är servona spärrade (`servonFarRora()` i `main.cpp` svarar nej under hela starten), ringen är gul och texten under ögonen säger "Säkert läge" och "Servona är av". Ansiktet, sinnena, Wi-Fi och uppdatering via nätet går som vanligt. Servona startas aldrig och servostiften rörs inte. Monitorn säger `Servona är spärrade av skyddet.`, och spärren syns med `r` och `p`.
- **Ut ur säkert läge:** laddaren ur och i, en uppdatering via nätet, flashning via USB, eller `n` följt av `s`.
- **Under en uppdatering via nätet** står huvudslingan och ansiktet still i upp till en halv minut. Ringen fylls medan data kommer, och vakthunden matas.

### Statusringen

Ringen ligger i kanten, ovanpå ansiktet, och har alltid en text på två rader under ögonen. Färgerna kommer ur paletten DR10 (B24).

| Ring | Text | Läge |
|---|---|---|
| Ingen | Ingen | Vanligt läge. Ansiktets egen gröna ring (uttrycket Lyssnar) syns som förut |
| Gul | Säkert läge / Servona är av | Säkert läge |
| Grön, fylls medurs under en minut | Ny version / Väntar på intyg | Ny version via nätet som inte är intygad än |
| Ljus grågrön, fylls medurs | Ny version / Tas emot | En uppdatering tas emot |
| Röd | Backar / Till förra | Versionen har gett upp. Kortet startar oftast om direkt, så ringen syns bara om backningen inte gick |

Gäller flera samtidigt vinner den som står först: tar emot, backar, säkert läge, väntar. Färgen är ett val som `main.cpp` gör i `sattStatus()`, med `status::satt(ring, fyllnad)`. Ringen ritas av modulen `status` ovanpå ansiktets rader, utan att `ansikte` ändras. Den slår ihop ansiktets och sina egna ändrade rader, så att varje rad ritas en gång.

Skillnader mot skyddstestet: ingen grön ring i vanligt läge och ingen blinkande prick. Att slingan går syns på ansiktet, och Wi-Fi syns med `w`.

Texten ritas med `text` och typsnittet Inter från texttestet, tills typsnittet är valt (`status::TYPSNITT`, B31). Rad två rymmer 216 till 227 punkter i den lilla storleken, räknat på typsnittets hela höjd, beroende på typsnittet. De längsta texterna är 205 till 218 punkter. Provet `status` kontrollerar att alla texter ryms med alla tre typsnitten.

### Uppgifterna i hemligt.ini

Utan `hemligt.ini` byggs Lo med Wi-Fi av. Varje projekt har en egen fil (B33), så uppgifterna i skyddstestet följer inte med.

1. I repots rot: `git check-ignore -v firmware/lo/hemligt.ini` ska svara med en rad ur `.gitignore`. Svarar den inget: skapa inte filen, säg till.
2. I mappen `firmware/lo`: `cp hemligt-mall.ini hemligt.ini`.
3. Fyll i nätets namn och lösenord, kortets namn och ett eget lösenord för uppdatering, som i skyddstestet. Kortet kan få samma namn som där, eftersom bara en av versionerna kör åt gången.
4. Kontrollera filen: `python3 verktyg/hemligt.py`. Den ska säga "Filen går att läsa" och visa "ifyllt" eller "tomt" per rad, aldrig värdena.
5. Flasha via USB igen (`pio run -e esp32-s3-devkitc-1 -t upload`). Bygget ska skriva "hemligt.ini: Wi-Fi-uppgifterna är med i bygget.", och monitorn "Wi-Fi uppe" och "Uppdatering via nätet lyssnar".

### Miljöerna

| Miljö | Gör |
|---|---|
| `esp32-s3-devkitc-1` | Flashning via USB. Första gången, och sista utvägen |
| `ota` | Uppladdning via nätet: `pio run -e ota -t upload`. Adressen och lösenordet tas ur `hemligt.ini` |
| `ota-trasig-krasch` | Trasig med flit: kraschar 20 s efter start, före intyget. Startprogrammet ska ta den förra versionen |
| `ota-trasig-utan-nat` | Trasig med flit: startar aldrig Wi-Fi och backar själv efter tre minuter |

### Prova skyddet på Lo

Prova skyddstestet först. Sedan samma sak med Lo, med Los tangenter: `K` i stället för `k`, `V` i stället för `v`, `s` i stället för `o` och `S` i stället för `O`.

1. Tryck `r` och `w`. Kopiera raderna till chatten.
2. Tryck `K` tre gånger, varje gång inom en minut efter start. Efter tredje: gul ring, texten "Säkert läge" och "Servona är av" under ögonen, och monitorn säger `SÄKERT LÄGE`. Ansiktet ska gå som vanligt.
3. Titta på texten: står den under ögonen utan att krocka med dem, också när Lo tittar nedåt? Går den att läsa?
4. Tryck `V` en gång. Efter cirka 5 s startar vakthunden om kortet, och det är fortfarande säkert läge.
5. Tryck `n` och sedan `s`. Lo startar i vanligt läge, utan ring.
6. Med `hemligt.ini` ifylld: ladda upp via nätet, `pio run -e ota -t upload`. Ringen blir ljus och fylls, kortet startar om, ringen blir grön och fylls under en minut med texten "Ny version" och "Väntar på intyg", och försvinner när versionen är intygad.
7. `pio run -e ota-trasig-krasch -t upload`: efter 20 s kraschar den nya versionen och den förra startar. Ladda upp en vanlig version igen med `pio run -e ota -t upload`.
8. Kopiera texten ur monitorn till chatten, med det du såg på skärmen.

## Huvudet och servona

Modulen `huvud` kopplar beteendet till `rorelse` och `servo`, på samma sätt som `huvudSteg` i [beteendeskissen](../../docs/beteende-skiss.html). `rorelse` delar blicken mellan skärmen och servona: ögonen leder, huvudet följer cirka 0,2 s senare och tar 60 % av vinkeln, och varje uttryck har en hållning (B10). `servo` räknar mjuka rörelser med högsta fart och acceleration, gränser i tre lager och när pulsen släpps och tas tillbaka (B12, B14). Tabellerna med hållning, gränser och fart står i [rörelsetestets README](../rorelse-test/README.md). Pulsen går ut genom `lim-ledc`: 50 Hz och 14 bitar på GPIO12 (vrid) och GPIO13 (lut), LEDC-kanal 2 och 3 (B13).

### Ordningen i varje bild

1. Tangenter och sensor ger händelser när som helst mellan bilderna. `vidHandelse` lämnar reaktionen (hoppar, tittar, kisar) till `huvud::reaktion`.
2. `uppfattning::bild`: händelserna från `sinnen` når beteendet.
3. `huvud::bild(tid, dt, servonFarRora())`: blicken (`ansikte::blickNu`, före förskjutningen), uttrycket och styrkan ur kopplingen, hoppet, reaktionen, fingret och vält går in i `rorelse`. `rorelse` och `servo` räknar i steg om högst 20 ms, två steg per bild. Ansiktet får lutningen (`ansikte::lutning`) och förskjutningen av blicken (`ansikte::blickForskjutning`).
4. Pulsen skickas till båda servona med `lim::puls`, före ritningen.
5. `koppling::bild`: beteendet väljer uttryck, och ansiktet tar sitt steg med lutningen och förskjutningen.
6. De ändrade raderna ritas och skickas.

Uttrycket och blicken som huvudet får är därför en bild gamla, 33 ms. Mellan bilderna läses sensorn med `servonRor()`, som är `huvud::ror()`: sann medan någon axel rör sig (B15).

### Start, säkert läge, vält och släpp

- **Start utan ryck** (granskningen del 5): en sekund väntan, skyddets start och läget, sedan skärm och sensor. Servostiften rörs inte förrän skyddet tillåter servona och sensorn har lärt sig upprätt läge med huvudet stilla, högst 10 s (`huvud::K.startVantaMax`). Utan sensor startar servona direkt. Då kopplas LEDC in med pulsen 0, och monitorn säger `Servona startar`. Första pulsen kommer när huvudet ska röra sig och läggs där huvudet antas stå: vridningen i mittläget och lutningen i viloläget, +10 grader. Står huvudet redan i uttryckets hållning kommer ingen puls alls.
- **Säkert läge:** `servonFarRora()` svarar nej. Servona startas aldrig, `lim::start` anropas inte och stiften rörs inte. Ansiktet ritas som utan huvud, med uttryckets egen lutning. Slutar skyddet tillåta servona efter start tas pulsen bort direkt. Det händer inte med dagens skydd, där läget bestäms vid start.
- **Vält:** när beteendet säger att Lo ligger (från `sinnen` eller tangenten `6`), eller `sinnen` gör det, gör `rorelse` nödstopp i `servo`. Pulsen är 0 i samma bild och inget rör sig förrän Lo står igen (fardig-v1.md: Lo stannar om den välter). Efteråt tas pulsen tillbaka där huvudet senast stod.
- **Släpp (B14):** pulsen tas bort 0,3 s efter varje rörelse. Rörelser som blicken ber om kommer högst var sjätte sekund. Ett finger på skärmen ger puls på båda servona, som håller emot tills fingret släpper.
- **Knuff och lyft (B15):** läses inte medan servona rör sig och 0,3 s efter. Ett knack i bordet just då blir ingen knuff.

### Det som saknas

- Lutningen läses inte från rörelsesensorn före första pulsen, som B14 och granskningen säger. Det kräver att sensorns axlar i huvudet är kända, och det blir de i etapp 5. `huvud::mattLutning` finns för det men anropas inte. Står huvudet långt från viloläget vid start kan första pulsen rycka.
- Ansiktet visar inte sovande ansikte vid start (granskningen, Start utan ryck, punkt 4).
- Mittlägena och riktningen är testbänkens (1566 och 1545 mikrosekunder, plus är högre puls). De mäts om när hornen monteras (B18). Lo kan inte kalibrera från monitorn än.
- Blockerat huvud (granskningen del 5, Skydd) finns inte.
- Lo ritar 30 bilder per sekund, så pulsen ändras 30 gånger per sekund medan LEDC skickar 50. Granskningen tänkte sig en slinga i 50 Hz. Rörelsen räknas ändå i steg om högst 20 ms, som i skissen.

### Prova huvudet

Först utan servon, bara USB-C till datorn som i [Så kör du](#så-kör-du).

1. Flasha och öppna monitorn. Rör inte kortet.
2. Efter cirka tre sekunder ska det stå `Servona startar: vridningen i mittläget, lutningen i viloläget.` Tryck `p`. Väntat: `servona igång`, vrid nära 0 och lut nära 10 grader, och oftast `ingen puls`. Huvudet följer blicken ibland, så vinklarna kan vara några grader från det.
3. Tryck `3` och direkt `p`. Lutningen är på väg mot 17 grader och har `puls ... steg`. Tryck `p` efter två sekunder: `ingen puls` igen.
4. Tryck `6`. Monitorn säger `Lo ligger: servona har stannat, ingen puls.` Tryck `p`: ingen puls. Tryck `6` igen: `Lo står: servona får röra sig igen.`
5. Tryck `r`. Raden ska säga `Servon: tillåtna av skyddet, igång.`
6. Tryck `K` tre gånger, varje gång inom en minut efter start, som i [Prova skyddet på Lo](#prova-skyddet-på-lo). Efter tredje: `Servona är spärrade av skyddet. Servostiften rörs inte.`, och ingen rad om att servona startar. `p` säger `spärrade`. Tryck `n` och sedan `s` för att komma ur säkert läge.
7. Kopiera texten ur monitorn till chatten.

Sedan med servona på bordet, i etapp 3 i [granskningen](../../docs/granskning-v1.md). Datorn och väggen kopplas aldrig in samtidigt (B13).

1. Bygg kopplingen på bordet enligt etapp 3, med servona lösa och hornen fria. Inget får kunna ta i hornen.
2. Kontrollera att USB-kabeln är urdragen. Koppla in väggen.
3. Titta på hornen när strömmen kommer: rycker de? Hur mycket?
4. Vänta tio sekunder. Hornen ska stå still och vara tysta, och röra sig ibland när Lo tittar åt sidan.
5. Peta på skärmen och knacka i bordet. Hornen ska börja och sluta mjukt, utan ryck, och vara tysta mellan rörelserna.
6. Lägg ett finger på skärmen och håll det kvar. Servona ska hålla emot.
7. Lägg kortet på sidan. Servona ska stanna. Ställ upp det igen.
8. Dra ur väggen och skriv i chatten vad du såg. Säg till om hornen rörde sig åt fel håll eller längre än cirka 40 grader.

## Skärmen

`sinnen` räknar petning och klapp (B18). Pekytan läses en gång per bild, högst var 30:e millisekund, som förut.

- **Ett kort tryck** är en petning. Den räknas när fingret släpps, och fingret räknas som släppt efter 0,12 sekunder utan tryck. Fingret får inte ha flyttat sig mer än 25 bildpunkter och inte legat kvar mer än 1 sekund.
- **Ett drag** över skärmen är en klapp, första gången efter 90 bildpunkter och sedan var 220:e. Draget räknas först när fingret lämnat en cirkel på 15 bildpunkter runt landningen, och sedan i steg om minst 6.
- Blicken följer fingret så länge det ligger på skärmen.
- **Tre snabba tryck** släcker eller tänder Lo. De räknas i `slackt`, inte i `sinnen`. Se [Släckt läge](#släckt-läge).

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

## Släckt läge

Tre snabba tryck på skärmen släcker Lo, och tre snabba tryck till tänder Lo igen (B39). Modulen `slackt` räknar trycken, och `main.cpp` släcker och tänder.

| | Tänd | Släckt |
|---|---|---|
| Skärmen | Lyser, 70 % | Svart: bakgrundsljuset är av |
| Servona | Rör sig som vanligt | Ingen puls, från samma bild |
| Pekytan | Petning, klapp och blick | Bara trippeltrycket räknas. `sinnen` får "inget finger" |
| Rörelsesensorn och beteendet | Går | Går, men syns inte |
| Wi-Fi, uppdatering via nätet, skyddet och vakthunden | Går | Går |
| Läten | Finns inte i Lo än | Ska vara tysta när de kommer: fråga `slackt::ar()` |

- **Ett tryck** räknas när fingret legat på skärmen i högst 0,3 s och inte flyttat sig mer än 60 bildpunkter.
- **Tre tryck i följd** byter läget, när det går högst 0,4 s från att ett tryck landar till att nästa landar. Lo byter läge inom cirka 0,07 s efter att det tredje trycket släppts.
- **Efter ett byte** räknas inga tryck på en sekund. Fyra, fem eller sex tryck i rad byter därför bara en gång.
- **Trycken räknas på pekytans råa prov,** före `sinnen`. `sinnen` räknar fingret som släppt först efter 0,12 s utan tryck, så där blir tre snabba tryck en enda beröring.
- **Trycken som släcker Lo känns också som petningar,** en till tre beroende på takten. De går inte att skilja från vanliga petningar förrän det tredje har kommit. Trycken som tänder Lo känns inte.
- **Inget du gör med Lo tänder den utom trippeltrycket:** inte ett enstaka tryck, inte ett drag, inte ett knack i bordet och inte ett lyft.
- **Bilden ritas som vanligt medan Lo är släckt.** Bara bakgrundsljuset är av, så att rätt ansikte syns direkt när Lo tänds. Beteendet går också. Har Lo varit släckt i mer än cirka tre minuter sover Lo när den tänds, tills något händer.
- **Efter en omstart är Lo alltid tänd.** Läget ligger bara i minnet. Det gäller också omstarten efter en uppdatering via nätet, och när vakthunden startar om kortet.
- **Tangenten `t`** gör samma sak som trippeltrycket.
- **Buden `slack` och `tand`** (B40) släcker och tänder Lo över Wi-Fi. `tand` tänder bara en Lo som ett bud har släckt. Har du släckt med trippeltryck eller `t` är det bara du som tänder. Se [Bud utifrån](#bud-utifrån).

Talen står i `slackt::Installningar` i `src/slackt.h`. Alla är gissade.

Programmet styr inte förstärkaren, som alltid är på (F4), och inte lampor som kortet tänder själv, om det finns några. Lo skickar inget ljud, så högtalaren ska vara tyst.

### Prova släckt läge

Går utan seriell monitor. Med monitorn öppen står det `Släckt (trippeltryck)` och `Tänd (trippeltryck)`, och ` | släckt` sist på raden som kommer varje sekund.

1. Ladda upp programmet, via nätet med `pio run -e ota -t upload` eller via USB. Vänta tills ringen efter uppdateringen är borta.
2. Tryck tre gånger snabbt mitt på skärmen, som ett trippelklick. Skärmen ska bli svart direkt efter det tredje trycket.
3. Vänta tio sekunder, helst i ett mörkt rum. Är skärmen helt svart? Lyser något annat på kortet? Hörs något ur högtalaren?
4. Peta en gång, dra fingret över skärmen och knacka i bordet. Lo ska förbli släckt.
5. Tryck tre gånger snabbt igen. Ansiktet ska synas direkt.
6. Peta tre gånger med en sekund emellan. Lo ska bli nyfiken och förbli tänd.
7. Lägg fingret på skärmen, håll det kvar i tre sekunder och dra det sedan runt. Lo ska förbli tänd.
8. Gör trippeltrycket tio gånger i den takt som känns naturlig, med ett par sekunder emellan. Räkna hur många gånger Lo bytte läge.
9. Använd Lo som vanligt en stund. Slocknade Lo någon gång utan trippeltryck? Skriv vad du gjorde då.
10. Senare, med servona på bordet (etapp 3): släck Lo medan huvudet rör sig. Hornen ska stanna och vara tysta. Tänd igen: hornen ska börja röra sig utan ryck.
11. Skriv i chatten vad du såg.

Byter Lo inte läge varje gång: säg om trycken var snabba eller lugna, så ändras `mellanMax` eller `tryckMax`. Slocknar Lo av ett enda långt tryck tappar pekytan enstaka prov medan fingret ligger kvar, och då höjs `glappMin` till 0,09.

## Livet: bud, dygn och minne

Tre saker som händer utan att någon rör vid Lo (B40, B41). Modulen `liv` kopplar dem till beteendet, och `main.cpp` gör det som rör kortet.

I säkert läge står alla tre av: inget uttag öppnas för bud, klockan hämtas inte och minnet varken läses eller sparas. Det sparade minnet är orört och läses igen vid nästa vanliga start. Skälet är att inget av det nya ska kunna hindra en uppdatering via nätet, som är enda vägen in när kortet sitter i huvudet.

| | Vad | Behöver |
|---|---|---|
| Bud | Korta meddelanden utifrån blir händelser i beteendet, eller släcker och tänder Lo | Wi-Fi |
| Dygn | På natten somnar Lo om fortare. På dagen vaknar en sovande Lo till då och då | Wi-Fi, för klockan |
| Minne | Tryggheten ändras av hur Lo behandlas, sparas på kortet och ändrar hur Lo svarar | Ingenting |

Utan Wi-Fi är dygnet och buden tysta, och Lo beter sig som före 2026-12-14 så när som på minnet.

### Bud utifrån

Lo lyssnar på UDP-port 4210. Ett bud är ett datagram med en rad text, `lo1 <ord>` eller `lo1 <ord> <nummer>`. Lo vet inte vad som hände hos avsändaren, bara vad det betyder:

| Ord | Betyder | Lo gör |
|---|---|---|
| `fraga` | Någon väntar på dig | Vaknar, blir nyfiken och ser på dig. Ser på dig igen var sjätte till tionde sekund och somnar inte, tills `svar` kommer, du klappar eller petar på Lo, eller tio minuter har gått |
| `svar` | Du har svarat | Slutar vänta |
| `klart` | Något blev klart | Kisar nöjt. Humöret stiger lite |
| `bra` | Något gick bra | Kisar nöjt och blir glad. Oron sjunker |
| `illa` | Något gick fel | Blir ledsen och lite orolig. Två i följd ger tårar |
| `slack` | Släck Lo | Som trippeltrycket: skärmen svart och servona utan puls |
| `tand` | Tänd Lo | Tänder Lo, men bara om det var ett bud som släckte |

- **Den som har släckt själv bestämmer.** Har du släckt Lo med trippeltryck eller `t` tänder inget bud Lo. Ett trippeltryck tänder alltid, också när ett bud släckte.
- **Samma bud två gånger räknas en gång.** Ett bud med samma ord och nummer som det förra inom tre sekunder är en dubblett. UDP kan tappa datagram, så `verktyg/bud.py` skickar varje bud två gånger.
- **Spärren:** åtta bud får komma i följd, sedan ett nytt var fjärde sekund. Högst fyra datagram tas emot per bild.
- **Buden är inte skyddade.** Vem som helst på samma nät kan skicka dem. Ett bud kan ändra Los min och släcka skärmen, inget annat. Det går inte att tända en Lo som du har släckt för hand, och inte att nå uppdateringen eller minnet den vägen.
- **Släckt går beteendet som vanligt,** så buden når fram och syns när Lo tänds.

`verktyg/bud.py` skickar buden från datorn:

```
python3 verktyg/bud.py fraga
python3 verktyg/bud.py svar klart
python3 verktyg/bud.py slack --visa
```

Adressen tas i den här ordningen: `--till <adress>`, miljövariabeln `LO_ADRESS`, och sist `hemligt.ini` i den här mappen (`kortets_adress`, annars `kortets_namn` med `.local` efter). Skriptet skriver ingenting, tar högst två sekunder och slutar alltid med 0, också när Lo inte går att nå, så att det kan köras av andra program. Med `--visa` berättar det på stderr vad som hände. Adressen visas aldrig. "Skickat" betyder att datagrammet lämnade datorn, inte att Lo fick det.

### Koppla Claude Code till Lo

Claude Code kan köra ett kommando när det väntar på dig och när det är klart (hooks). Formatet nedan är läst i dokumentationen 2026-12-14 (code.claude.com/docs/en/hooks). Inte provat.

1. Öppna `~/.claude/settings.json` i en textredigerare. Finns filen inte: skapa den.
2. Lägg in blocket nedan. Finns det redan ett `"hooks"` i filen: lägg de tre händelserna i det.
3. Byt `<repot>` mot hela sökvägen till det här repot, på alla tre ställen.
4. Spara, och starta om Claude Code.
5. Be Claude om något som kräver ett godkännande. Lo ska vakna och se på dig. När Claude är klar ska Lo kisa nöjt.

```json
{
  "hooks": {
    "Notification": [
      {
        "matcher": "permission_prompt",
        "hooks": [
          { "type": "command", "command": "python3 <repot>/firmware/lo/verktyg/bud.py fraga", "async": true, "timeout": 5 }
        ]
      }
    ],
    "UserPromptSubmit": [
      {
        "hooks": [
          { "type": "command", "command": "python3 <repot>/firmware/lo/verktyg/bud.py svar", "async": true, "timeout": 5 }
        ]
      }
    ],
    "Stop": [
      {
        "hooks": [
          { "type": "command", "command": "python3 <repot>/firmware/lo/verktyg/bud.py svar klart", "async": true, "timeout": 5 }
        ]
      }
    ]
  }
}
```

- `Notification` med `permission_prompt`: Claude väntar på ett godkännande. Lo får `fraga`.
- `UserPromptSubmit`: du har skrivit något. Lo får `svar`.
- `Stop`: Claude är klar med sin tur. Lo får `svar` och `klart`.
- **En lucka:** inget händer i Claude Code just när du godkänner. Lo väntar därför kvar tills Claude är klar med turen, tills du klappar eller petar på Lo, eller i tio minuter.
- Skriptet hittar Lo genom `hemligt.ini` i `firmware/lo`. Ligger repot på en annan dator än den Claude Code kör på: sätt `LO_ADRESS` där.

Andra program kan skicka samma bud, till exempel `slack` när ett möte börjar och `tand` när det slutar. Det enda som behövs är ett UDP-datagram.

### Dygnet

Klockan hämtas från nätet med SNTP första gången Wi-Fi är uppe, från `pool.ntp.org` och `time.cloudflare.com`. Tidszonen är svensk tid med sommartid. Båda står i `src/dygn-kort.h`. Det är den enda trafik Lo själv startar ut från ditt nät. Kortets egen klockkrets läses inte, så efter en omstart har Lo ingen klocka förrän nätet har svarat.

| Klockan | Natt | Lo |
|---|---|---|
| 07.00 till 19.00 | 0 | Somnar efter 168 s utan händelser. En sovande Lo vaknar till i medel var 30:e minut |
| 19.00 till 22.00 | 0 | Vaknar till i medel en gång i timmen |
| 22.00 till 23.00 | stiger till 1 | Natten kommer. Från 22.30 vaknar Lo inte till av sig själv |
| 23.00 till 06.30 | 1 | Piggheten sjunker fyra gånger fortare: Lo somnar efter 42 s, och cirka 16 s efter en petning |
| 06.30 till 07.00 | sjunker till 0 | Från 06.45 kan Lo vakna till. Första gången inom tio minuter |

- **Lo vaknar till av sig själv** bara när den sover, klockan är ställd och det inte är natt. Tiden till nästa väckning slumpas, minst fem minuter och högst tre gånger medlet. Efter en väckning är Lo vaken i 84 s och somnar sedan om.
- **På natten rör sig huvudet bara om någon rör vid Lo.** En petning eller ett bud väcker Lo som vanligt.
- **Provet med trettio dygn** gav 24,5 väckningar per dag och 4,1 per kväll, ingen på natten, och aldrig tätare än 6,4 minuter.
- **Utan klocka** är det alltid dag, och Lo sover tills något händer.

När dygnet väcker Lo spelas en liten scen. Vilken beror på tryggheten:

| Scen | Lo gör | När |
|---|---|---|
| Ser sig om | Blicken åt ena sidan, åt andra och tillbaka, drygt fyra sekunder | Oftast: tre gånger av fyra för en Lo som varken är trygg eller skygg |
| Ser på dig | Ser på dig och kisar nöjt | En gång av fyra. Sex av tio för en trygg Lo (trygghet över 0,4) |
| Spanar | Snabba blickar åt sidorna, och till slut nedåt i stället för på dig | Sju gånger av tio för en skygg Lo (trygghet under -0,3). En skygg Lo ser aldrig på dig i en scen |
| Morgon | Ser på dig och kisar, ser sig om, och ser på dig igen, nio sekunder | Dagens första väckning, utom för en skygg Lo |

Scenen spelas åt vänster eller höger på slump. Huvudet följer blicken som vanligt. En händelse avbryter scenen: då svarar Lo på händelsen i stället.

### Minnet

Lo minns ett värde, tryggheten, från -1 (skygg) till 1 (trygg), och två räknare: klappar genom tiderna och dagar Lo har varit igång.

| Händer | Tryggheten |
|---|---|
| En klapp | +0,004. Högst en klapp räknas per fem minuter |
| En skakning | -0,06, som femton klappar |
| En hårdhänt knuff (flera knuffar tätt) | -0,03 |
| Lo välter | -0,02 |
| En petning när tålamodet redan är slut | -0,002 |
| Tiden | Glider mot 0: två tredjedelar är borta efter 60 dygn med Lo igång |

- **Bara det Lo känner genom sinnen räknas.** Tangenterna i monitorn och buden ändrar inte minnet.
- **Takten:** åtta klappar om dagen, fem dagar av sju, ger 0,5 efter en månad och nära 1 efter tre. En klapp i sekunden i en timme ger 0,05.
- **Sparandet:** en post på 16 byte med kontrollsumma i kortets NVS-minne, namnrymden `minne`. Den skrivs högst en gång per tio minuter, och bara när en händelse har ändrat tryggheten, en ny dag har börjat eller glömskan har ändrat tryggheten med 0,02. I provet med ett års vardag blev det som mest 9 skrivningar på ett dygn. Före en anmäld omstart (`s`, och efter en uppdatering via nätet) sparas minnet direkt. Dras strömmen kan upp till tio minuter gå förlorade.
- **Går posten inte att läsa** börjar Lo om från noll.

Tryggheten ändrar hur Lo svarar:

| | Skygg (-1) | Varken eller (0) | Trygg (1) |
|---|---|---|---|
| En klapp höjer humöret med | 0,13 | 0,22 | 0,31 |
| Petningar tätt tills tålamodet är slut | 3 | 4 | 5 |
| Oron lägger sig, två tredjedelar på | 12 s | 8 s | 4 s |
| I luften stiger oron mot | 0,85: svett | 0,85: svett | 0,45: orolig, ingen svett |
| Scenen när Lo vaknar till | Spanar | Ser sig om | Ser på dig |

### Prova livet

Stegen 1 till 9 går utan seriell monitor.

1. Ladda upp programmet med `pio run -e ota -t upload` i `firmware/lo`. Blir det fel i bygget: kopiera hela felutskriften till chatten. Det här är första gången koden kompileras med PlatformIO.
2. Vänta tills ringen efter uppdateringen är borta.
3. Öppna en terminal i `firmware/lo` och kör `python3 verktyg/bud.py fraga --visa`. Lo ska bli nyfiken och se rakt på dig, och se på dig igen ungefär var åttonde sekund.
4. Kör `python3 verktyg/bud.py svar`. Lo ska sluta se på dig.
5. Kör `klart`, `bra` och `illa` på samma sätt, med tio sekunder emellan. Lo ska kisa nöjt, bli glad och bli ledsen.
6. Kör `python3 verktyg/bud.py slack`. Skärmen ska bli svart. Kör `tand`. Ansiktet ska komma tillbaka.
7. Släck Lo med tre snabba tryck och kör `tand`. Lo ska förbli släckt. Tänd med tre snabba tryck.
8. Låt Lo vara tills den sover, cirka tre minuter, och fortsätt med annat. På dagen ska Lo vakna till av sig själv inom en och en halv timme, oftast inom en halvtimme, se sig om och somna om efter en och en halv minut. Efter 19 tar det upp till tre timmar, och efter 22.30 händer det inte. Skriv ungefär hur ofta det händer, och om det stör.
9. Titta på Lo nästa morgon mellan 06.45 och 06.55, om Lo har stått på över natten. Lo ska vakna, se på dig och kisa.
10. Med monitorn: tryck `m`. Raderna visar klockan, när Lo vaknar till nästa gång, tryggheten och hur många bud som kommit.
11. Tryck `+` fyra gånger. Lyft kortet i tre sekunder. Lo ska bli orolig men inte svettas. Tryck `-` åtta gånger och lyft igen. Lo ska svettas.
12. Tryck `+` tills tryggheten står på 0,25, och sedan `s`. Efter omstarten ska det stå `Minnet är läst: trygghet  0,25`.
13. Tryck `-` tills tryggheten är 0,00 igen, så att provet inte ligger kvar i minnet.
14. Tryck `d` och låt Lo vara. Lo ska somna efter knappt en minut. Peta: Lo ska somna om efter en kvart minut. Tryck `d` igen.
15. Tryck `a` medan Lo sover. Lo ska vakna och spela en scen, som när dygnet väcker den.
16. Skriv i chatten vad du såg.

Kommer buden inte fram: kör med `--visa`. Står det att Lo inte svarade på namnet går namnet inte att slå upp. Skriv då kortets adress i `kortets_adress` i `hemligt.ini`, eller ge den med `--till`.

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
| `r` | Räknarna för omstarter: orsak till den här starten, raden, starter per orsak, servospärren och statusringen |
| `w` | Wi-Fi, uppdatering via nätet, vilken plats versionen kör från och intyget. Lösenord visas aldrig |
| `n` | Nollställ räknarna och raden. Läget ändras först vid nästa start |
| `s` | Starta om, anmält. En vanlig omstart |
| `S` | Starta om utan anmälan, som en felväg i programmet. Räknas som onormal |
| `V` | Häng slingan med flit. Vakthunden ska starta om kortet efter 5 s |
| `K` | Krascha med flit |
| `p` | Huvudet: om servona väntar, är igång, stoppade eller spärrade, vinkel, mål och puls för varje servo, och lutningen och förskjutningen på skärmen |
| `t` | Släck eller tänd Lo, som ett trippeltryck på skärmen |
| `7` | Bud: någon väntar på dig (`fraga`) |
| `8` | Bud: du har svarat (`svar`) |
| `9` | Bud: något blev klart (`klart`) |
| `0` | Bud: något gick bra (`bra`) |
| `i` | Bud: något gick fel (`illa`) |
| `a` | Vakna till, som när dygnet väcker Lo, med en scen |
| `d` | Låtsas att det är mitt i natten, av och på |
| `m` | Klockan och nästa väckning, minnet (trygghet, klappar, dagar, sparningar) och buden (godkända, dubbletter, ogiltiga, stoppade) |
| `+` och `-` | Tryggheten upp eller ner 0,25, för att pröva. Sparas som allt annat |

Tangenterna för skyddet är desamma som i skyddstestet, utom att omstarterna ligger på `s` och `S` (`o` är redan Börja om) och att det som startar om kortet med flit är stora bokstäver.

Tangenterna går direkt till beteendet, förbi `sinnen`. `4` och `6` växlar efter beteendets läge, så efter en tangent kan `sinnen` och beteendet vara oense om Lo är lyft eller ligger. Ett tryck till rättar det.

Tangenterna `7` till `0` och `i` ger samma händelser som buden, utan nät. De går förbi dubbletterna och spärren. Ingen tangent ändrar minnet utom `+` och `-`: klappar och skakningar från tangenterna räknas inte.

## Så läser du raderna

Varje händelse skrivs när den kommer, och varifrån: sinnen, en tangent, ett bud (utifrån) eller dygnet.

```
Knuff (sinnen). Lo hoppar till och ser sig om.
Välter (tangent). Lo ligger ner och ser förvånad ut.
Någon väntar (utifrån). Någon väntar på dig. Lo ser på dig.
Vaknar till (dygnet). Lo vaknar till av sig själv.
```

Livet skriver också när något ändras: `Wi-Fi är uppe: klockan hämtas från nätet.`, `Lyssnar efter bud på UDP-port 4210.`, `Klockan är ställd: ...`, `Minnet är sparat på kortet.` och `Släckt (bud)`. Vid start står det `Minnet är läst: trygghet ...` eller `Inget minne sparat än: ...`.

Och en rad per sekund:

```
Skeptisk   62% | pigg  0,91  humör -0,05  oro  0,00  nyfiken  0,12  tålamod  0,25 | ostörd 3 s | 30,0 bilder/s, arbete max 7,4 ms
```

Siffrorna i exemplet är påhittade.

Sist på raden står ` | lämnas ifred` när tiden går fortare (`f`), ` | någon väntar` efter budet `fraga`, ` | natt` när det är natt, och ` | släckt` eller ` | släckt av bud` när Lo är släckt.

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
| `src/main.cpp` | Startar kortet, håller takten, läser tangenter, pekyta och sensor, skriver raderna. Flaggan för servona (B15, `servonRor()`), servospärren i säkert och släckt läge (`servonFarRora()`), bakgrundsljuset av och på (`verkstallSlackt()`), huvudet och pulsen varje bild, och valet av statusring (`sattStatus()`). Tar emot datagrammen och läser klockan varje bild, och lämnar dem till `liv` |
| `src/ansikte.h`, `src/ansikte.cpp` | Ansiktet. En kopia av animeringstestets ritkod med fem tillägg: styrka, korta reaktioner, blick utifrån, byte utan blinkning och huvudets rörelse utifrån (lutning och förskjutning av blicken) |
| `src/beteende.h`, `src/beteende.cpp` | Beteendemodellen, en port av skissens modellblock. Alla tal står i `Konstanter` i `beteende.h` |
| `src/koppling.h`, `src/koppling.cpp` | Kopplar ihop modell och ansikte som skissens `tick`, `byt` och `hand`. Låter blicken följa fingret |
| `src/sinnen.h`, `src/sinnen.cpp` | Pekyta och rörelsesensor blir händelser. Kopierad från `firmware/sensor-test`, se nedan |
| `src/rorelsesensor.h`, `src/rorelsesensor.cpp` | Startar QMI8658C och läser de sex talen. Kopierad från `firmware/sensor-test`, se nedan |
| `src/huvud.h`, `src/huvud.cpp` | Kopplar beteendet, blicken och vält till `rorelse` och `servo`, ger ansiktet lutning och förskjutning och ger pulsen ut. Start utan ryck och spärren. Ny |
| `src/servo.h`, `src/servo.cpp` | Puls till två servon: mjuka rörelser, gränser i tre lager, släppa och ta tillbaka, nödstopp. Från rörelsetestet |
| `src/rorelse.h`, `src/rorelse.cpp` | Blicken leder, huvudet följer, hållning per uttryck. Från rörelsetestet |
| `src/lim-ledc.h`, `src/lim-ledc.cpp` | Pulsen ut på GPIO12 och GPIO13 med LEDC, kanal 2 och 3. Från rörelsetestet |
| `src/sensorlasning.h`, `src/sensorlasning.cpp` | När sensorn ska läsas, halvlästa värden och skalan. Ny |
| `src/uppfattning.h`, `src/uppfattning.cpp` | Kopplar sinnen till beteendet: råvärden in, händelser till kopplingen en gång per bild. Loggraderna. Ny |
| `src/skydd.h`, `src/skydd.cpp` | Räknare, rad, säkert läge och vakthundens anrop. Från skyddstestet |
| `src/intyg.h`, `src/intyg.cpp` | När en ny version räknas som fungerande. Från skyddstestet |
| `src/skydd-kort.h`, `src/skydd-kort.cpp` | Lagringen i NVS, vakthunden och orsaken till start på kortet. Från skyddstestet |
| `src/nat.h`, `src/nat.cpp` | Wi-Fi, uppdatering via nätet och anropen till startprogrammet. Från skyddstestet |
| `src/status.h`, `src/status.cpp` | Statusringen och texten ovanpå ansiktet, och ihopslagningen av ändrade rader. Ny |
| `src/slackt.h`, `src/slackt.cpp` | Trippeltrycket som släcker och tänder Lo, och läget släckt eller tänd (B39). Buden `slack` och `tand` (`slackt::bud`). Ny 2026-12-14 |
| `src/liv.h`, `src/liv.cpp` | Kopplar buden, dygnet och minnet till beteendet, och spelar scenerna när Lo vaknar till (B40, B41). Ny 2026-12-14 |
| `src/bud.h`, `src/bud.cpp` | Tolkar ett datagram, sorterar bort dubbletter och håller antalet nere (B40). Ny 2026-12-14 |
| `src/dygn.h`, `src/dygn.cpp` | Hur mycket natt det är, och när Lo vaknar till av sig själv (B41). Ny 2026-12-14 |
| `src/minne.h`, `src/minne.cpp` | Tryggheten och räknarna, posten med kontrollsumma, och när den sparas (B41). Ny 2026-12-14 |
| `src/bud-kort.h`, `src/bud-kort.cpp` | UDP-uttaget på kortet. Ny 2026-12-14 |
| `src/dygn-kort.h`, `src/dygn-kort.cpp` | Klockan från nätet (SNTP), tidszonen och servrarna. Ny 2026-12-14 |
| `src/minne-kort.h`, `src/minne-kort.cpp` | Minnets plats i NVS. Ny 2026-12-14 |
| `src/text.h`, `src/text.cpp`, `src/typsnitt.h`, `src/typsnitt.cpp` | Textritningen och de tre typsnitten. Oförändrade kopior från texttestet |
| `src/waveshare/` | Waveshares drivrutiner. Se [src/waveshare/README.md](src/waveshare/README.md) |
| `verktyg/hemligt.py` | Läser `hemligt.ini` före bygget och ger uppgifterna till programmet och till uppladdningen. Från skyddstestet |
| `verktyg/bud.py` | Skickar bud till Lo från datorn (B40). Bara Pythons standardbibliotek. Ny 2026-12-14 |
| `hemligt-mall.ini` | Mallen för `hemligt.ini`, utan uppgifter |
| `typsnitt/` | Licenstexterna (SIL OFL 1.1) för de tre typsnitten i `src/typsnitt.cpp` |
| `test/` | Prov på datorn, se nedan |

Allt utom `main.cpp`, `rorelsesensor.cpp`, `skydd-kort.cpp`, `nat.cpp`, `lim-ledc.cpp`, `bud-kort.cpp`, `dygn-kort.cpp` och `minne-kort.cpp` saknar Arduino-kod och går att provköra på en dator.

`nat`, `skydd`, `skydd-kort`, `intyg` och `hemligt.py` är orörda av B40 och B41, så kopiorna i skyddstestet har fortfarande samma kod. Det nya som rör kortet ligger i egna filer.

### Varifrån servo, rorelse och limmet kommer

- **`servo` och `rorelse`** kommer från `firmware/rorelse-test/src` och har sitt hem här sedan 2026-12-05. Koden är densamma i båda mapparna. Bara kommentaren överst om var hemmet är skiljer. Ändras något görs det här och kopieras till rörelsetestet. Proven `servo-prov.cpp`, `rorelse-prov.cpp` och `rorelse-prov.js` är också samma.
- **`lim-ledc`** låg i `firmware/rorelse-test/skarmkort/` och finns nu bara här.

### Varifrån skyddet, nätet och texten kommer

- **`skydd`, `intyg`, `nat`, `skydd-kort`, `verktyg/hemligt.py` och `hemligt-mall.ini`** kommer från `firmware/skydd-test` och har sitt hem här sedan 2026-12-05. Koden är densamma i båda mapparna. Bara kommentaren överst om var hemmet är skiljer. Ändras något görs det här och kopieras till skyddstestet. Proven `skydd-prov.cpp`, `intyg-prov.cpp` och `hemligt-prov.py` är också samma.
- **`ring`** från skyddstestet följde inte med. Den ritar varje bildpunkt, också svart utanför ringen, och går inte att lägga ovanpå ansiktet. `status` ritar ringen i stället, med samma kantutjämning som ansiktets egen ring.
- **`text` och `typsnitt`** är oförändrade kopior från `firmware/text-test`, med alla tre typsnitten tills ett är valt. Då görs `typsnitt.cpp` om med bara det typsnittet (`python3 skapa-typsnitt.py inter` i `firmware/text-test/typsnitt`) och kopieras hit. Källorna står i `firmware/text-test/typsnitt/kallor.md`. Licenstexterna ligger i `typsnitt/` här, som `kallor.md` kräver.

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

Det här kan resten av firmwaren använda. Sedan 2026-12-05 ger `huvud` lutningen och förskjutningen varje bild, med värdena från `rorelse` (B10):

- `framat(t, dt)`: klockan, en gång per bild. Se [Klockan](#klockan).
- `valj(uttryck, t, blinka)`: byt uttryck med eller utan blinkning.
- `sattStyrka(s)`: formen blandas mellan Vaken och uttrycket. Rytmen (blick, blinkningar, andning) följer uttrycket från 0,5. Trött nickar till över 0,6.
- `tarar(på)` och `svett(på)`: slås på av modellen, inte av uttrycket.
- `hoppaTill`, `kisaNojt`, `tittaDit`: korta reaktioner ovanpå uttrycket.
- `blickMal(på, x, y)`: blickens mål utifrån. Utan mål hoppar blicken av sig själv. Ett finger går före målet.
- `blickNu` och `blickensMal`: var blicken är och vart den är på väg, i bildpunkter från viloläget (x ±24, y ±15). Före förskjutningen nedan. Det är den blicken `rorelse` ska få.
- `lutning(på, grader)`: hela ansiktet vrids kring skärmens mitt. Plus är medurs, samma tecken som `rorelse::Ut::sned`, högst ±12 grader (B10). Med `på` ersätter lutningen uttryckets egen lutning, eftersom `rorelse` redan har den i hållningen. Så gör beteendeskissen. `lutningNu()` ger lutningen som ritas.
- `blickForskjutning(x, y)`: ögonen och munnen ritas x, y bildpunkter från blicken, för huvudets skull (`rorelse::Ut::flyttX` och `flyttY`). Samma enhet och tecken som blicken, räknat i ansiktets riktning. Tar inte blicken utanför ±24 och ±15. `blickPaSkarmen` ger blicken som den ritas.

Båda anropas före `steg` varje bild och gäller tills de ändras. `start` nollställer dem.

Lutningen räknas på formernas hörn och mittpunkter, inte per bildpunkt: en `cosf` och en `sinf` per bild, som uttryckens egen lutning redan gjorde. Det som kostar är att ögonen rör fler rader. Vaken, uppmätt på datorn: 101 ändrade rader per bild i snitt och högst 127 utan lutning, 132 och 158 med 12 grader. Det är under hälften av skärmens 412 rader, som B30 räknar med.

## Prov på datorn

Kräver `g++` och `node`. Bilderna kräver också Python med Pillow. På en Mac utan `g++`: `make CXX="clang++ -isysroot <sökväg till SDK>"`.

1. Öppna en terminal i `firmware/lo/test`.
2. Kör `make`. Det bygger och kör sju prov:
   - **Modellen mot skissen.** `modell-prov.js` plockar ut blocket mellan `MODELL-START` och `MODELL-SLUT` ur `docs/beteende-skiss.html` och kör samma förlopp genom det och genom C++-modellen, byggd med double och med float. Alla värden, valt uttryck, styrka och text jämförs efter varje steg. Sist kontrolleras det som väntas ur skissen. Ändras skissens modell syns det här.
   - **Ritningen.** `ritning-prov.cpp` kör 4 × 30 000 bilder och jämför de ändrade raderna med en hel omritning efter varje bild. Del C har huvudets rörelse utifrån, och körs också utan den för att se hur många fler rader lutningen kostar. Klockan går ett varv i varje del.
   - **Ansiktet.** `ansikte-prov.cpp`: utan rörelse utifrån blir bilderna exakt desamma (12 000 bilder, två sätt). Lutning och förskjutning mätta i bilden: linjen mellan ögonen lutar som lutningen inom 0,1 grad, och ögonen flyttas lika långt som förskjutningen inom 0,3 bildpunkter. Gränserna. Sist 600 hopp från Vaken: ingen blinkning under hoppet, och ögonen helt öppna i första bilden efter. Provet faller med den gamla blinkkoden (286 av 600 halvslutna).
   - **Klockan.** `klocka-prov.cpp` låter klockan gå i trettio dygn och kör sedan ansiktet i 1100 sekunder vid start och efter trettio dygn. Se [Klockan](#klockan).
   - **Sinnen.** `sinnen-prov.cpp`: sensortestets prov av `sinnen` med konstgjorda signaler, och tre nya om tider som slår runt efter 25 dygn. 23 prov.
   - **Takten.** `takt-prov.cpp`: först `sensorlasning` för sig, sedan knuff, skakning, lyft och vält på tre sätt att läsa sensorn. Se [Takten](#takten).
   - **Kedjan.** `kedja-prov.cpp`: konstgjorda förlopp genom `uppfattning`, `sinnen`, `koppling`, `beteende` och `ansikte`, och uttrycket som syns. Se nedan.
3. Kör `make manga` för sinnen med 50 olika brus och kedjan med tio olika grunder.
4. Kör `make bilder` för att rita om bilderna i `test/bilder/`. Behöver `python3` inte ha Pillow: `make bilder PYTHON=<python med Pillow>`.

`make rent` tar bort byggfilerna i `test/build/`.

`make` kör också fyra prov för skyddet, nätet och statusringen (2026-12-05). De går att köra var för sig med `make skydd`, `make intyg`, `make hemligt` och `make status`:

- **Skyddet.** `skydd-prov.cpp`, samma som i skyddstestet: förlopp av omstarter, anmälan, strömavbrott mitt i en skrivning och 200 000 slumpade starter mot en egen modell av reglerna. `make skydd-manga` kör med 30 olika slumpfrön.
- **Intyget.** `intyg-prov.cpp`, samma som i skyddstestet: intyg efter en minut med nätet uppe, backning efter tre minuter utan, och 100 000 slumpade förlopp.
- **hemligt.py.** `hemligt-prov.py`, samma som i skyddstestet. Alla uppgifter är påhittade och skrivs i en tillfällig mapp utanför repot.
- **Statusringen.** `status-prov.cpp`: ringens val i alla 16 kombinationer av lägen, att alla texter ryms med alla tre typsnitten (rad två har 216 till 227 punkter, texterna är högst 218), ringen punkt för punkt, och 3000 bilder med ansiktet i rörelse och ringar och fyllnader som byts, där bara de rader som `status` samlar ritas och skärmen jämförs med en hel omritning efter varje bild.

`make` kör också tre prov för servona och huvudet (2026-12-05), var för sig med `make servo`, `make rorelse` och `make huvud`:

- **Servona.** `servo-prov.cpp`, samma som i rörelsetestet: fart och acceleration med 32 350 slumpade mål, 600 000 vilda kommandon, släppa, ta tillbaka, håll emot och nödstopp. Med double och med float.
- **Rörelsen mot skissen.** `rorelse-prov.js` plockar ut blocket mellan `RORELSE-START` och `RORELSE-SLUT` ur `docs/beteende-skiss.html` och kör samma 136 675 rader genom det och genom `servo` och `rorelse`. Med double är största avvikelsen 3,6e-15. Med float skiljer 0,54 % av raderna mer än 0,05, när ett beslut vid en tröskel faller åt andra hållet.
- **Huvudet.** `huvud-prov.cpp` kör `huvud`, `rorelse`, `servo`, `ansikte`, `koppling` och `beteende` som `main.cpp` och låtsas vara limmet:
  - Säkert läge: en minut med händelser, servona kopplas aldrig in och ingen puls skickas.
  - Start: servona kopplas in i den bild sensorn blir redo, eller efter 10 s. Första pulsen ligger där huvudet står, också när lutningen mätts till ett annat värde.
  - Hållningen: alla nio uttryck som beteendet väljer ger hållningen i servona och lutningen på skärmen.
  - Från beteendet: fyra petningar ger Skeptisk och huvudet vänds bort. Efter en knuff börjar huvudet röra sig efter 0,17 s, och då står ögonen redan åt sidan.
  - Tio minuter med händelser: farten och accelerationen överskrids aldrig, ingen puls rycker, `huvud::ror` är sann i varje bild där servona rör sig, ingen puls medan Lo ligger, gränserna håller, och servona har puls cirka 11 % av tiden.
  - Beröring, spärr efter start och 40 000 bilder med vilda värden in: ingen puls utanför mjukvarugränsen, ingen puls när servona inte är tillåtna eller Lo ligger.

`make` kör också ett prov för släckt läge (2026-12-14), för sig med `make slackt`:

- **Trippeltrycket.** `slackt-prov.cpp` ger fingret i kontinuerlig tid och provar det var 33:e millisekund, som pekytan läses i `main.cpp`:
  - Kända förlopp, vart och ett med 34 lägen mellan fingret och proven: tre snabba tryck byter läget en gång, ett eller två tryck gör det inte, inte heller tre petningar med mer än 0,4 s mellan landningarna, tre långa tryck eller tre korta drag. Fyra till nio tryck i rad byter en gång. Två trippeltryck med 1,5 s emellan byter två gånger. Klockan slår runt mitt i trycken.
  - Tre tryck på 60 till 150 ms med 60 till 180 ms emellan, där vart tionde prov kommer 20 ms sent: 20 000 av 20 000 hittas. Tre petningar med 0,42 till 0,9 s emellan: inget byte på 20 000 försök. Riktigt snabba tryck är inget krav: med 50 ms tryck och 50 ms emellan hittas 95 %, med 30 ms 30 %, eftersom ett tryck då kan hamna mellan två prov.
  - 400 000 slumpade prov i fyra inställningar, med glidande finger, sena prov och tappade prov. Modulen byter läge i exakt samma prov som en egen modell av reglerna, som delar upp hela förloppet i beröringar i efterhand.
  - En svaghet som provet visar: ett tryck på knappt en sekund där pekytan tappar två enstaka prov med 0,3 s emellan räknas som tre tryck med `glappMin` 0,05, i 34 av 34 lägen. Med 0,09 händer det inte. Om pekytan tappar prov medan fingret ligger kvar är inte känt.

`make` kör också fyra prov för livet (2026-12-14), var för sig med `make bud`, `make dygn`, `make minne` och `make liv`:

- **Buden.** `bud-prov.cpp`: tolkningen av datagram tecken för tecken, dubbletter, spärren och 200 000 slumpade datagram. `bud-prov.py` kör `verktyg/bud.py` mot samma tolkning: orden och porten jämförs med `src/bud.cpp` och `src/bud.h`, datagrammen tolkas av C++-koden, ett bud skickas till en mottagare på samma dator, och skriptet ska vara tyst, sluta med 0 och inte hänga när adressen inte finns. Kräver `python3`.
- **Dygnet.** `dygn-prov.cpp`: natten över dygnet utan hopp, utan klocka, trettio dygn med en Lo som somnar om 84 s efter varje väckning, och klockan som kommer och går.
- **Minnet.** `minne-prov.cpp`: posten (varje ändrad bit upptäcks), reglerna mot modellen (hårdhänt knuff och tjat är samma sak i `minne` som i `beteende.cpp`, i 24 000 slumpade händelser), tryggheten över tid, sparandet (hur ofta, efter omstart, trasig lagring, fel vid skrivning, utan lagring, och när `millis` slår runt), dagarna, och ett år med vardag.
- **Livet.** `liv-prov.cpp` kör den lätta delen av slingan, utan sinnen och ritning, så att hela dygn går fort. Varje bud blir rätt händelse en gång. Ett dygn från klockan 10: väckningar på dagen och kvällen, ingen på natten, 16 s vaken efter en petning klockan tre, och morgonens väckning mellan 06.45 och 06.55 med scenen morgon. Scenerna: vilken som väljs i 1000 väckningar per trygghet, att blicken går dit manuset säger vid rätt tid och åt båda håll, och att en händelse, ett bud eller sömn avbryter. Minnet: tangenter och bud räknas inte, sinnen räknas, och tryggheten finns kvar efter omstart.

Kedjan och takten kör sin kopia av slingan i `test/varld.h`, med trippeltrycket och livet inkopplade som i `main.cpp`. Buden läggs i en kö och når Lo i nästa bild, och klockan går med världens tid. Kedjan går med huvudet igång (`Sim::huvudPa`), som på kortet. Före knack och lyft väntar förloppen tills huvudet stått still i 0,5 s (`vantaPaStilla`). Utan den väntan föll kedjan med 2 av 30 grunder: knacket kom medan huvudet rörde sig och blev ingen knuff, som B15 säger. Provet av takten går utan huvudet och sätter flaggan i B15 för hand.

Resultat 2026-12-05 med clang på en Mac: alla prov i `make` godkända, också `make skydd-manga` och `make manga`.

Resultat 2026-12-14 med clang på en Mac, efter släckt läge: alla prov i `make` godkända, också `make manga`.

Resultat 2026-12-14 med clang på en Mac, efter bud, dygn och minne: alla prov i `make` godkända från ett rent bygge, också `make manga`. De tretton äldre förloppen i kedjan gick igenom oförändrade med livet inkopplat i slingan. `bud-prov`, `minne-prov` och `liv-prov` är också körda med kontroll av minnesfel (`-fsanitize=address,undefined`) utan anmärkning.

Resultat 2026-12-15 med clang på en Mac, efter att ändringarna från 2026-12-14 lagts ovanpå rättningen från 2026-12-05 (vält mitt i ett lyft): alla prov i `make` godkända från ett rent bygge, också `make manga`. Kedjan har nitton förlopp och modellen jämförs i 23 förlopp, 105 601 steg.

Takten och kedjan kör i en konstgjord värld, `test/varld.h`: Lo på bordet, i handen eller på sidan, ett finger, en modell av sensorn (940 nya värden per sekund, lågpass 25 Hz, brus ungefär dubbelt databladets, gyrots nollpunkt, sensorns steg och läsning byte för byte, så att halvlästa värden förekommer) och en kopia av slingan i `main.cpp` med uppskattade tider. Den upprätta riktningen ligger med flit så att en axel står exakt på en gräns mellan två höga byte.

Kedjan, 2026-12-05 och de sex sista raderna 2026-12-14 (tider i sekunder från start, nollpunkt och upprätt läge lärs in de första tre sekunderna):

| Förlopp | Händelser | Ansiktet |
|---|---|---|
| Skakning | lyft, skaka, ställ ner | hoppar till, orolig, svettas |
| Vält och upp | välter, res upp | hoppar till, förvånad, gråter efter upp |
| Lyft, läggs på sidan i luften, reses upp (ny 2026-12-05) | lyft, välter, res upp | ledsen eller gråter inom 2 s efter upp, ingen svett efteråt, oron under 0,3 efter 15 s |
| Lyft, bärs i 4 s, ner | lyft, ställ ner | orolig, svettas, orolig, vaken 7 s efter ner |
| Knack i bordet | knuff | hoppar till, nyfiken |
| Tre petningar med 0,4 s emellan | peta, peta, peta | nyfiken |
| Drag fram och tillbaka, 900 bildpunkter | klapp × 4 | glad |
| Stilla i fem minuter | inga | trött efter 84,6 s, sover efter 168 s. Oro, humör och nyfikenhet står på noll |
| Petning som stöter till kortet | peta, ingen knuff | nyfiken |
| Utan sensor: knack och petning | peta | sensorn läses aldrig |
| Sensorn slutar svara | peta | sagt en gång i loggen |
| micros() slår runt efter 71 minuter | knuff, lyft, ställ ner | som vanligt |
| Knack medan huvudet rör sig (B15) | inga | vaken |
| Trippeltryck, släckt, trippeltryck (B39) | peta, knuff, peta | släckt efter tre tryck: ingen puls till servona, och ett drag, en petning och ett knack tänder inte. Tänd efter tre tryck till, och servona går igen |
| Budet `fraga` två gånger, `svar` efter tre och en halv minut (B40) | inga från sinnen. Utifrån: någon väntar, svarat | nyfiken inom 2 s, ser på dig minst tre gånger första halvminuten, somnar inte medan någon väntar, sover tre minuter efter svaret |
| Klockan 06.40, stilla i en kvart (B41) | inga från sinnen. Dygnet: vaknar till | sover inom två minuter på natten, väcks mellan 06.45 och 06.55, ser på dig två gånger och åt båda sidor, somnar om |
| Buden `slack` och `tand`, och trippeltryck emellan (B40) | peta | släckt av budet: ingen puls till servona. Tänd av budet. Släckt för hand: budet tänder inte |
| Lyft med trygghet 1, och med trygghet -1 (B41) | lyft, ställ ner, lyft, ställ ner | trygg: orolig, ingen svett. Skygg: svettas |
| Skakning och klapp från tangent, sedan en riktig skakning (B41) | lyft, skaka, ställ ner | tangenterna ändrar inte tryggheten. Skakningen från sinnen sänker den med 0,06 |

De två långa förloppen, `fraga` och klockan 06.40, går utan rörelsesensor. Skälet står under [Halvlästa värden](#halvlästa-värden).

| Bild | Visar |
|---|---|
| `uttryck.png` | Alla elva uttryck i full styrka, 1,1 sekunder efter bytet |
| `styrka.png` | Nyfiken, Glad, Skeptisk, Trött och Gråter i styrka 30, 60 och 100 % |
| `reaktioner.png` | Hoppa till och kisa nöjt, bild för bild |
| `huvud.png` | Lutning av hela ansiktet och förskjutning av blicken utifrån (B10) |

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

`sensorlasning` känner igen ett sådant värde och läser då sensorn en gång till. Provet av takten, fem minuter stilla med en axel exakt på en gräns: utan lagning 123 knuffar, med lagning inga. 1 131 av 29 920 läsningar lagades. Det är det värsta läget, 3,8 lagade per sekund. Provat på kortet 2026-12-05: 1 till 5 lagade per sekund när Lo står still, så lagningen behövs.

Låsningen i sensorn (syncSmpl = 1) skulle ta bort felet helt, men kräver enligt databladet för A-versionen ett kommando i CTRL9, och det är inte känt om kortet har C eller A.

**Lagningen tar inte allt (mätt 2026-12-14).** I den konstgjorda världen, med en axel exakt på en gräns, får en stillastående Lo ibland en knuff av sig själv: en stöt på 0,059 g som varar 0,01 s. Mätningen var 100 frön med tio minuter stilla var, alltså 1 000 minuter. Med huvudet igång gav det en knuff. Med servona stilla (Lo släckt, eller huvudet av) gav samma frön två. Det är en till två knuffar per 1 000 minuter, ungefär en per tio timmar, i det värsta läget. Orsaken är inte spårad prov för prov. Räknarna visade två omläsningar och ett lagat värde strax före knuffen, så det är troligen fallet som `sensorlasning.h` beskriver: två halvlästa värden i rad på samma axel, där det andra inte flyttas tillbaka. Felet fanns före 2026-12-14 och hittades när kedjan fick längre förlopp. Det är inte rättat. Eftersom kortet lagar ungefär lika många värden per sekund som modellens värsta läge kan samma sak hända där. Det är inte sett på kortet. Därför går de två långa förloppen om livet utan rörelsesensor. En enstaka knuff ändrar inte minnet.

## Gissat och okänt

- Alla trösklar i `sinnen`. De sätts efter inspelningen med sensortestet, och görs om när Lo är hopsatt.
- Gränserna för trippeltrycket i `slackt`. De sätts efter provet på kortet.
- Om pekytan ger ett prov varje gång den läses medan fingret ligger kvar. Tappar den enstaka prov kan ett långt tryck räknas som flera, se [Släckt läge](#släckt-läge).
- Att skärmen är helt svart med bakgrundsljuset på 0. `Set_Backlight(0)` ger pulsbredden 0 på GPIO5. Inte sett på kortet.
- Tiderna i provet av takten: läsningen 1,45 ms, pekytan 1,5 ms, ett band 1 ms. Ur skärmens klocka och I2C-takten, inte mätta.
- Att sensorn ger halvlästa värden på samma sätt som i modellen. Att de finns är sett på kortet 2026-12-05 (1 till 5 lagade per sekund). Om två kommer i rad på samma axel, som i modellen, är inte känt.
- Att `sinnen` ger samma händelser med det riktiga filtret i sensorn. Modellen i provet är ett filter av första ordningen. Databladet säger inte vilken ordning.
- Upprätt läge lärs in när kortet stått still i en sekund efter start. Står det snett då blir allt fel tills `u` trycks.
- Var texten under ögonen hamnar när ansiktet lutas eller blicken förskjuts utifrån. Baslinjerna (rad 306 och 344) är texttestets, där ögonen slutade på rad 242. Provet `status` kontrollerar att texten börjar under rad 250, inte att den går fri från ögonen i alla lägen.
- Hur lång tid ringen tar att rita på kortet. När ringen byts ritas hela skärmen om en gång, och när den fylls bara en kort båge. Inte mätt.
- Att Wi-Fi och uppdatering via nätet inte sänker bildtakten. `nat::tick` körs en gång per bild. Inte mätt.
- Att buden kommer fram på kortet. Anropen (`WiFiUDP::begin`, `parsePacket`, `read`, `clear`) är lästa i källkoden för Arduino-ESP32 3.1.1, inte körda. Att uttaget överlever att Wi-Fi faller och kommer tillbaka är inte känt: `bud-kort` stänger och öppnar det för säkerhets skull.
- Att namnet med `.local` går att slå upp från datorn. Uppdateringen via nätet använder samma namn, så det bör gå där den går.
- Vad det kostar i tid att ta emot ett datagram. Ramverket reserverar 1460 byte för varje datagram som kommer. Utan datagram är det en fråga till uttaget per bild.
- Att klockan blir rätt: att SNTP når servrarna från ditt nät, och att tidszonen i `dygn-kort.h` ger svensk tid med sommartid. Inte kört.
- Hur lång tid en skrivning av minnet till NVS tar. Den görs i slingan, högst en gång per tio minuter. Skyddet skriver redan på samma sätt.
- Alla tal för dygnet: när natten börjar och slutar, hur ofta Lo vaknar till, och hur länge. Om väckningarna är lagom ofta eller stör går bara att säga med Lo på bordet.
- Alla tal för minnet: hur fort tryggheten växer och sjunker, och hur mycket den ändrar svaren.
- Hur scenerna ser ut på skärmen och med huvudet. Måtten i `src/liv.cpp` är gissade.
- Om hookarna i Claude Code fungerar som dokumentationen säger, och om de körs i alla sätt att köra Claude Code.
- Om en enstaka knuff per tio timmar av ett halvläst värde också händer på kortet, se [Halvlästa värden](#halvlästa-värden).

## Skillnader mot skissen

- **Talen som står direkt i skissens kod** har fått namn och ligger i samma struct som `K`, till exempel `klappHumor = 0.22` och `oroTauLuft = 1.2`. Värdena är desamma.
- **Tiden utan händelse** räknas alltid i double, så att den håller i dagar. Övriga tal är float på kortet. Det är en double-addition per bild, inget som körs per rad eller bildpunkt.
- **Ansiktets klocka** går ett varv var 1024:e sekund. Skissen har ingen sådan gräns, eftersom JavaScript räknar i double.
- **Ansiktet ler inte längre när fingret släpps,** som i animeringstestet. I skissen kommer leendet bara efter en klapp, och så gör Lo här.
- **Pratar och Lyssnar** finns kvar i ansiktet men väljs inte av modellen.
- **Buden, natten och tryggheten** finns i skissen sedan 2026-12-14, som knappar och två reglage. Där sätts natten och tryggheten för hand. I Lo kommer de ur klockan och minnet.
- **Scenerna när Lo vaknar till** finns inte i skissen. Väckningen finns, som knappen Vakna till.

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

