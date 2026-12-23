# Bygglogg

## 2026-12-01

Repot skapat. Inköpslista och första beslut.

Kundvagn på Amazon: skärmkortet, fyra 9G metallservon, två ESP32 WROOM-32 och en sats smältinsatser M2–M6. Inköpslistan uppdaterad efter den.

Bytte skärmkort från 1.28 till 1.46 för att få mikrofon och högtalare. Läste schemat och tog fram stiftlisten J9.

Beställning lagd på Amazon: skärmkort 1.46, servon, WROOM-kort, insatser, M2-skruvar och kopplingsplattor.

## 2026-12-02

Granskade hopbyggnaden och justerade mekanik, kabeldragning och strömväg inför CAD (beslut B8): avtagbara poddlock med M3-axelskruv utifrån, vridservo vridet 90 grader i kroppen, kabelslits bredvid servoaxeln med servoförlängningskabel, styrkant på lagerringen, högre sockel med Wago 221-klämmor, servicelucka i bakhuvudet för flashning och flyttade ljudöppningar till huvudet. Uppdaterade inköpslistan och förhandsvisningen. Bytte till lödfria delar: USB-C-uttag med skruvplint, servoförlängningskabel och Wago 221 i stället för lös kabel och lödpunkter.

Teknisk kontroll med Waveshares måttritning och schema (beslut B9). Glaset är Ø 44,77 mm och kortet 12,3 mm djupt, så huvudet blir cirka Ø 60 mm. J9 stift 1 sitter direkt på USB-C:s 5 V, så kortet matas där genom en Schottky-diod. Lutservot flyttades till mitten av huvudet med en tryckt axel ut till gaffeln, kroppen blev cirka 38 × 38 mm, sockeln fick stål och förlängdes bakåt mot tippning, och serviceluckan ersattes av uppdatering via Wi-Fi. Ritningen uppdaterad. Testbiten väntar.

Skrev bildguiden `docs/testbank.html` för servotestbänken (WROOM-kort, kopplingsplatta, ett servo i taget från USB) och testprogrammet `firmware/servo-test`. Ej provat på hårdvara än.

Testbänken provad: servo 1, märkt **L** (lut), går att styra från monitorn. Med hornet monterat står det rakt vid **99** (inte 90). Mittläget sparas per servo och läggs in i robotens firmware.

Servo 2, märkt **V** (vrid), står rakt vid **101**.

Servo uppmätt, måtten står i `docs/matt.md`.

Ritade testbiten `hardware/skal/testbit.py` (servofack, skruvhål, insatshål och glasring). Inte printad än.

Testbit v2: kabelskåran borttagen eftersom den överlappade höger servoskruvhål. Glasringen har nu 4 mm gods och är flyttad. v1 finns kvar. Både DFM-kontrollerna är OK.

## 2026-12-03

Skapade `docs/display-test.html` och `firmware/display-test` för skärmkortet. Testet visar fem färger, ett ansikte med markeringar i hörnen och ett pektest med koordinater i seriell monitor. Det använder Waveshares egna drivrutiner. Programmet kompilerar (6 % flash, 7 % RAM) med pioarduino 53.03.11. Det är ännu inte provat på kortet.

Granskade hela konceptet inför v1 utifrån `docs/prompt-v1-fardig.md`. Resultatet står i `docs/granskning-v1.md`, besluten B10 till B18 i `docs/decisions.md` och checklistan i `docs/fardig-v1.md`. Inget är provat på hårdvara, det här är pappersarbete.

- Waveshares schema läst på nytt: USB-C och J9 stift 1 sitter på samma ledning utan diod, och J9 stift 2 är batteriledningen. Rörelsesensorn är en QMI8658C.
- Dioden flyttad till huvudet, kondensatorn i huvudet struken, och dator och vägg kopplas inte in samtidigt (B13).
- Lutaxeln får en hålig axel och en M2-tapp. Poddlock, M3-skruv och lager utgår (B11).
- Vridservots axel bär vikten och ringen blir styrring (B12).
- Inköpslistan rensad från elva rader att köpa till sex.
- Bygget delat i sex etapper. Etapp 1 är displaytestet, testbiten, mätning av kortet och bänkprovet av servot utan puls.
- Dennis sa ja till firmwareplanen (B18). Ingen kod är skriven än.
- Hemma finns laddare, stål, gummifötter, multimeter och superlim. Kondensatorn finns också hemma. Kvar att beställa är fem rader, se `docs/bom.md`.

Ritade `docs/sprangskiss.html`: alla delar skalenligt i 3D, med reglage mellan ihopsatt och isärtagen. Utkast efter B9 och `matt.md`, inga mått låsta. När delarna lades på plats syntes tre saker, som står i granskningens tillägg: 250 g stål ryms inte som muttrar i en 14 mm hög sockel, lutservots främre fläns hamnar inom kortets djup, och tre Wago i huvudet blir för trångt. Två mätningar till lades in i etapp 1. `docs/matt.md` har fått tomma rader för kvällens mätningar.

Löste de tre sakerna samma dag, på papper (B19, B20, B21). Sprängskissen och inköpslistan är uppdaterade.

- Sockeln blir 76 × 104 × 16 mm med ett viktfack fram som räcker även för lösa muttrar (B19).
- Lutservot vänds ett kvarts varv, med långsidan nedåt. Flänsen går då fritt från kortet utan att något kapas eller huvudet växer (B20).
- Två kablar går genom lederna i stället för en, och dioden flyttas till sockeln. Huvudet får en klämma i stället för tre (B21). Nytt kopplingsschema i granskningens tillägg.
- Inköpet ändras på en rad: tre förlängningskablar i stället för två.
- Tre mätningar till i etapp 1: var J9 sitter, var kabeln lämnar servot, och hur mycket stål som ryms på 70 × 55 mm.

Dennis valde en fast strömkabel i stället för USB-C-uttaget (B22): en avklippt USB-A-kabel kläms direkt i S1 och S2. Beställningen är därmed fyra rader.

Testbit v2 printad och provad (2026-12-03): servofacket lagom, servots egna skruvar passar i 1,7 mm, M2 går fritt först i 2,4 mm. Insatser och glas inte provade.

Glasringen i testbit v2 provad (2026-12-03): glaset passar perfekt med 0,15 mm spel per sida.

Foto av kortets baksida (2026-12-03): J9:s märkning stämmer med stiftlistan i `bom.md`, och högtalaren följde med. Två saker att kontrollera före CAD: högtalaren verkar ligga delvis där lutservot ska sitta (B20), och de tre M2-fästena ser ut att vara distanser på baksidan, så kortet skruvas bakifrån och inte på piggar i frontringen.

Kortet mätt (2026-12-03): glas, synlig skärm, djup 12,3 och nedre hålen 23,54 stämmer med Waveshares ritning. Tredje M2-hålet sitter 35 mm från vart och ett av de nedre, cirka 33,0 mm upp. Bakom mitten, där lutservot hamnar, är högsta punkten 11 mm. Servot får då cirka 2,9 mm luft och axeln behöver inte flyttas.

Djup från glasets framsida (2026-12-03): J9-stiftens spetsar 12,1 mm, M2-distansernas ovansida 10,9 mm.

Displaytestet flashat från datorn (2026-12-03). Första hämtningen tog 12 minuter, och paketet framework-arduinoespressif32-libs fick hämtas om eftersom det var trasigt. Skärmen, bakgrundsljuset och pekytan fungerar, och kryssen hamnar under fingret. Testprogrammet ritade streck och skräp: bufferten skrevs över under överföringen, och SPD2010 vill ha x i jämna fyrtal. Version 2 ritar i en hel bild i PSRAM och skickar hela rader med två växlande buffertar. Den kompilerar men är inte provad.

Displaytest v2 provat på kortet (2026-12-03): godkänt. Rent ansikte utan streck, ringen längs kanten syns runt om, de fyra gula punkterna syns, och pekkryssen hamnar under fingret även nära kanten. Lärdom till robotens firmware: skicka hela rader, eller x i fyrtal, och skriv aldrig i en buffert som skickas.

Formgav Los yttre utifrån `docs/prompt-formgivning.md` (2026-12-03). Pappersarbete: inget är ritat i build123d och inget är printat.

- Tre riktningar skissades i `docs/formskisser.html` med sprängskissens ritteknik: A Bygel, B Sten och C Visir. Dennis valde A.
- Dennis ändrade sju saker: armar och ben bort, tunn platta, plattjärn som vikt, lödda skarvar i stället för Wago, strömkabeln på sidan, poddarna som egna delar och slutfärg från början.
- Fyra varianter av A prövades: ring eller glas i liv, ljust eller mörkt. Vald: ring och ljust, palett DR10.
- Mätningen av kortet fördes in: frontringen bär inte kortet, mikrofonhålet flyttades till klotets undersida och högtalaren får plats bakom nackgallret.
- Tippningen räknades om med snöret i skärmhöjd, runt fötterna och med kortets vägda 14 g. Plattan 76 × 112 mm ger då cirka 2,4 N mot kravet 2,45 N. Dennis valde 76 × 120 mm, som ger cirka 2,7 N bakåt och cirka 2,5 N med huvudet vridet 40°.
- Besluten står som B23 till B29. Delarna beskrivs i `docs/formgivning.md`, där också det som valdes bort står. Checklistan fick fem rader, inköpslistan sex och `docs/matt.md` nio tomma rader.
- Paletten och skrivarfilen lästes från GitHub (`ai-config` och `3dprint`), eftersom de inte finns på den här datorn.
- Inte gjort: sprängskissen visar fortfarande sockeln i B19, och etapp 4 till 6 i granskningen är inte omskrivna efter B24.

## 2026-12-04

Ansiktet (B30): Dennis tyckte att displaytestets ansikte kändes som en leksak. Munnen syns nu bara när Lo pratar, och ögonen bär uttrycket. Rörlig skiss i `docs/ansikte-skiss.html` med elva uttryck, bland dem tårar och svett. Bildtakten är räknad och inte mätt.

Skrev animeringstestet `firmware/ansikte-test` (2026-12-04). Det visar ansiktet ur skissen på skärmkortet och skriver bilder per sekund, ritad tid och skickad tid i seriell monitor. Ingen hel bild sparas: bara ändrade rader ritas om och skickas, i band om 20 rader med två växlande buffertar. Kanterna jämnas ut med fyra delrader per rad. Inte kompilerat med PlatformIO och inte provat på kortet. Ritkoden är provkörd på datorn: 60 000 bilder där de ändrade raderna gav samma bild som en hel omritning, i snitt cirka 105 rader per bild.

Beteendet (2026-12-04): ansiktet kan rita uttrycken, men inget väljer dem. Dennis valde egen ritning i stället för LVGL (B31) och sa ja till när tårar och svett används (B32). Skrev `docs/beteende-skiss.html`: klapp, petning, knuff, lyft, skakning och vält knuffar pigghet, humör och oro, och uttrycket väljs ur värdena. Förslaget står som F3 och är inte beslutat, och alla tal är startvärden. Skissens modell är provkörd på datorn i tretton händelseförlopp och med slumpade tryck, utan fel. Dennis har inte prövat den än, och inget av det finns i firmware.

Dokumenten ikapp med besluten (2026-12-04). Pappersarbete: inget är ritat i build123d och inget är printat.

- `docs/sprangskiss.html` visar nu formen efter B23 till B29: plattan med tre bitar plattjärn, lock och fötter, kroppen i ett stycke, krage, bygel, poddar med lock, klotet med frontring, skärmkort, bakskal och nackgaller, lutservot med långsidan nedåt, hålig axel och M2-tapp, lödda skarvar, diod och kondensator i kroppen, strömkabeln på Los högra sida och transportlåsets röda knopp. Delarna har färgerna i B24 och skärmen ögonen i B30. Mått som är antagna står på sidan.
- Etapp 4 till 6 i `docs/granskning-v1.md` är omskrivna efter B24: delarna printas i slutform och slutfärg i etapp 4, och etapp 6 är arbetsdagen. Meningen om skelettet i början av del 4 och listan Det som står kvar har fått parenteser. `docs/fardig-v1.md` sa inte emot och är inte ändrad.
- Ansiktena i `docs/utseende-forhandsvisning.html` följer B30. Resten av sidan visar läget före granskningen och säger det.
- Åtta punkter i Öppna beslut flyttades till ett nytt avsnitt, Avklarade punkter. Fem punkter som är delvis gjorda står kvar med en parentes om vad som återstår.
- Kontrollerat i headless Chromium: båda sidorna laddar utan konsolfel, och sprängskissen är granskad på skärmbilder ihop, halvvägs och isär i fyra vyer. Reglaget ställdes i kopior av sidan med ett annat startvärde. Musdragning och pekning på delar är inte provade.

Firmware på datorn (2026-12-04). Arbetet gjordes av agenter på en server, och allt är kompilerat där med PlatformIO 6.2.0. Inget är provat på kortet.

- Animeringstestet `firmware/ansikte-test` kompilerat utan ändringar: flash 6,4 %, RAM 9,2 %.
- `firmware/lo` skapat: ansiktet styrt av beteendemodellen, med petning och klapp på pekytan och tangenter för knuff, lyft, skakning och vält. Modellen ger samma tal som skissen i 55 396 steg (byggd med double), och ritningen är provad i 60 000 bilder. Kompilerat: flash 6,5 %, RAM 9,2 %.
- Sensortestet `firmware/sensor-test`: modulen `sinnen` gör om pekyta och rörelsesensor till peta, klapp, knuff, lyft, ner, skaka, vält och upp. Waveshares drivrutin för QMI8658 hämtad. Den har två fel, som kringgås genom att registren skrivs efter databladet. 20 prov på datorn godkända. Alla trösklar är gissade. Kompilerat: flash 6,3 %, RAM 7,1 %.
- Texttestet `firmware/text-test`: tre typsnitt med OFL-licens, textritning rad för rad utan LVGL. Proven på datorn godkända: band om 20 rader ger samma bild som hel omritning. Kompilerat: flash 8,9 %, RAM 10,6 %.
- Läten som förslag (F4): skissen `docs/laten-skiss.html` och testprogrammet `firmware/ljud-test`. Sidan och C++-koden ger exakt samma prov. Ingen har lyssnat än. Kompilerat: flash 6,4 %, RAM 7,3 %.

Samlat ihop efteråt (2026-12-04):

- Ansiktets klocka i `firmware/lo` var float och skulle ha stannat efter cirka tolv dygn. Nu går den ett varv var 1024:e sekund, och alla sparade tider flyttas med (`ansikte::framat`). Nytt prov: efter trettio dygn hoppar blicken och blinkar ögonen exakt som vid start.
- Sensortestet startade I/O-expandern med alla stift som utgångar, också EXIO4 och EXIO5 där sensorns INT2 och INT1 sitter. Databladet för QMI8658C har ingen bit som stänger av INT-stiften, och INT2 pulsar i sensorns takt. Nu är EXIO4 och EXIO5 ingångar. Övriga program startar expandern som förut.
- Tre ställen i granskningen rättade efter B25 och B26: etapp 1 (stål på 70 × 55 mm), etapp 3 (kopplingsplattan i stället för Wago och sockeln) och steg 8 i fråga 10 (vridservots kontakt i kroppen).
- Förstärkarens avstängningsstift lästes i ett allmänt 8002-datablad och i texten ur Waveshares schema. Står i F4.
- Raderna från agenterna förda in i `decisions.md` (öppna beslut, F3 och nya F4), `granskning-v1.md`, `README.md` och `AGENTS.md`. Alla fem programmen byggda och alla prov körda igen.

Expandern i de andra programmen (2026-12-04). `firmware/lo`, `firmware/ansikte-test`, `firmware/text-test` och `firmware/ljud-test` startar nu också expandern med EXIO4 och EXIO5 som ingångar, medan `firmware/display-test` har kvar Waveshares start med alla stift som utgångar eftersom det är provat och godkänt på kortet. Inget av det är provat på kortet, och flash och RAM är oförändrade.

## 2026-12-05

Fem saker till, skrivna av subagenter 2026-12-04 och 2026-12-05. Fyra kördes på Dennis dator, som saknar PlatformIO: logiken är provad med `clang++`, men delarna mot korten har aldrig gått genom en kompilator. Testbiten ritades på en server där `cad` finns. Subagenterna avbröts en gång av abonnemangets femtimmarsgräns och fortsatte sedan från filerna på disk. Inget är provat på kortet eller på bänken.

- Testbit v3 (`hardware/skal/testbit_v3.py`), ritad 2026-12-04: provpoddar för lock och insats, tre håliga axlar printade liggande, en vägg med lager- och tapphål, hål för nackgallret och en mätkam för kablarna. DFM-kontrollen är OK med sex avsiktliga varningar. Inte printad. Den håliga axeln blir cirka Ø 14,8 mm, större än poddlocket på Ø 13, och står som öppet beslut.
- Mikrofontest (`firmware/mikrofon-test`): ljudnivå på skärmen och i monitorn, referens med ett tryck och skillnad i dB för att prova mikrofonhålet (B29). Stiften och kanalen är belagda i schemat, Waveshares exempel och wikin. Kretsens namn är inte belagt. Waveshares exempel läser med för få klockpulser per ram enligt databladet, så testet läser i 48 000 Hz. Proven på datorn går igenom.
- Skyddstest (`firmware/skydd-test`): räknare för omstarter, säkert läge, vakthund, Wi-Fi och uppdatering via nätet med väg tillbaka. Rollback är påslaget i Arduino-ESP32 3.1.1 och `default_16MB.csv` har två platser för program, belagt i källorna. Dennis svarade på tre frågor (B33): tre minuter utan Wi-Fi innan en version backar, en egen `hemligt.ini` per projekt, och en omstart från programmet räknas bara som vanlig om den är anmäld i förväg. Proven på datorn går igenom.
- Rörelsetest (`firmware/rorelse-test`): modulerna `servo` och `rorelse` och ett bänkprogram för WROOM-kortet. Huvudet rör sig nu i `docs/beteende-skiss.html`, med ett förslag på hållning per uttryck. Skissen och C++-koden ger samma tal i 136 675 rader. Servona har puls 9 % av tiden i ett vanligt förlopp och 0 % när Lo sover. `ansikte` kan ännu inte luta hela ansiktet, så huvudet på sned finns bara i skissen.
- Sinnena in i `firmware/lo`: `sinnen` och `rorelsesensor` flyttade dit och kopplade till beteendet, så att lyft, skakning, knack och vält ger händelser utan tangenter. Sensorn läses cirka 100 gånger per sekund, också mellan banden när en bild ritas. Läst bara en gång per bild blev ett knack en knuff i 6 av 20 körningar, mot 20 av 20 nu. Ett fel i `sinnen` rättat: en mjuk början på en stöt kunde göra att knacket inte blev en knuff. Samma version av `sinnen` är kopierad till `firmware/sensor-test`, där proven också går igenom. Alla trösklar är fortfarande gissade.

Kompilerat med PlatformIO (2026-12-05). Arbetet gjordes av en agent på en server med PlatformIO 6.2.0. Inget är provat på kortet eller på bänken.

- De fem programmen från Dennis dator kompilerade utan ändringar. Kompilatorn hittade inga fel och inga varningar i projektets egna filer, inte heller i ett extra bygge med `-Wall -Wextra`. De enda varningarna med `-Wall -Wextra` är sex stycken i Waveshares oförändrade filer, som inte rördes.
- `firmware/lo`: flash 6,7 % (438 480 byte), RAM 9,5 % (31 096 byte).
- `firmware/sensor-test`: flash 6,3 % (414 688 byte), RAM 7,1 % (23 312 byte).
- `firmware/mikrofon-test`: flash 6,7 % (437 652 byte), RAM 9,7 % (31 912 byte).
- `firmware/skydd-test`, alla fyra miljöerna: utan `hemligt.ini` flash 6,5 % (423 604 till 423 748 byte), RAM 6,9 %. Med påhittade uppgifter i en tillfällig `hemligt.ini`, som togs bort direkt: flash 15,8 % (1 038 280 byte), RAM 15,6 %. Utan uppgifter tar kompilatorn bort koden för Wi-Fi och uppdatering.
- `firmware/rorelse-test` för WROOM-kortet: flash 22,9 % (299 941 byte av 1,25 MB), RAM 6,8 % (22 324 byte). Plattformen espressif32 6.9.0 med verktyg och ramverk och biblioteket ESP32Servo 3.0.6 hämtades för det, cirka 1,2 GB.
- `firmware/rorelse-test/skarmkort/lim-ledc.*` kompilerade för skärmkortet i ett tillfälligt projekt utanför repot. Läst i ramverkets källa: `ledcAttach` tar lägsta lediga kanal, och kanal 0 och 1 delar timer. Startas bakgrundsljuset först får vridservot samma timer och ställer om den till 50 Hz. Står som öppen fråga i filen, inte rättat.
- `firmware/ansikte-test`, `firmware/text-test` och `firmware/ljud-test` byggda igen utan ändringar. Cirka 480 byte mer flash än 2026-12-04, vilket är sökvägen till ramverket på servern.
- Rollback och partitionstabellen kontrollerade i de filer som bygget använder: `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` är på, `verifyRollbackLater()` i `nat.cpp` ersätter den svaga i kärnan, och `partitions.bin` har `app0` och `app1` på 6 400 kB var. Resultatet står i `firmware/skydd-test/README.md`.
- Alla prov på datorn går igenom med g++ 12 på Linux, utan ändringar: `make` i `test/` för `lo`, `sensor-test`, `rorelse-test`, `skydd-test` och `mikrofon-test`, och proven för `text-test` och `ljud-test`.

- Ansiktet i `firmware/lo`, skrivet av en subagent på Dennis dator och provat med `clang++`: `ansikte` kan luta hela ansiktet och förskjuta blicken utifrån (B10), så som `rorelse` räknar ut dem, och är redo för att `rorelse` flyttas in. Utan anrop blir bilden exakt som förut, jämfört bild för bild med koden före ändringen. Blinkningar som skulle börja under ett hopp skjuts upp till första bilden efter hoppet, i firmware och i beteendeskissen. `start` nollställer nu också vilken sida tårar och flackande blick börjar på, så att en av provbilderna (Gråter 60 %) fick tåren på andra sidan. Inte kompilerat med PlatformIO och inte provat på kortet.

- Skyddet och nätet in i `firmware/lo`, skrivet av en subagent på Dennis dator och provat med `clang++`: `skydd`, `intyg`, `nat`, `skydd-kort`, `verktyg/hemligt.py`, `hemligt-mall.ini` och de fyra miljöerna för uppladdning flyttade från `firmware/skydd-test`, som är kvar med samma kod. `firmware/lo` är modulernas hem. Lo får räknare för omstarter, säkert läge, vakthund, Wi-Fi och uppdatering via nätet med väg tillbaka, och bygger utan `hemligt.ini` med Wi-Fi av. Ny modul `status`: statusringen och två rader text ovanpå ansiktet, med färgen som ett val i `main.cpp`. Texten ritas med `text` och typsnitten från `firmware/text-test`, oförändrade. Alla texter ryms på rad två med alla tre typsnitten. Omstarterna ligger på `s` och `S`, eftersom `o` redan var Börja om. Proven går igenom i båda mapparna. `main.cpp` är bara syntaxprovad mot stubbar. Inte kompilerat med PlatformIO och inte provat på kortet.

- Timern i `lim-ledc` rättad: servona kopplas med `ledcAttachChannel` till LEDC-kanal 2 och 3, som delar timer 1. Bakgrundsljuset får då timer 0 för sig själv, oavsett vilket som startas först. Avgjort mot `esp32-hal-ledc.c` för Arduino-ESP32 3.1.1. Inte kompilerat efter ändringen.
- Huvudet in i `firmware/lo`, skrivet av en subagent på Dennis dator och provat med `clang++`: `servo` och `rorelse` flyttade från `firmware/rorelse-test`, som är kvar med samma kod, och limmet `lim-ledc` flyttat från `firmware/rorelse-test/skarmkort/`, som är borttagen. `firmware/lo` är modulernas hem. Ny modul `huvud` kopplar beteendet, blicken och vält till `rorelse` och `servo`, ger ansiktet lutning och förskjutning av blicken och ger pulsen till GPIO12 och GPIO13. Servona startar först när skyddet tillåter dem och sensorn har lärt sig upprätt läge, aldrig i säkert läge, och pulsen tas bort direkt när Lo ligger. `servonRor()` är sann medan servona rör sig (B15). Ny tangent `p` visar huvudets läge. Nytt prov `huvud-prov.cpp`, och kedjan går med huvudet igång: ett knack medan huvudet rör sig blir ingen knuff. Alla prov går igenom i båda mapparna. Lutningen läses inte från sensorn före första pulsen än. `main.cpp` och `lim-ledc.cpp` är bara syntaxprovade mot stubbar. Inte kompilerat med PlatformIO och inte provat på kortet.

- Lo med skyddet, nätet, statusringen och huvudet kompilerat med PlatformIO, av en agent på en server med PlatformIO 6.2.0. `main.cpp`, `huvud`, `status`, `lim-ledc` och kopiorna av skyddet och texten gick igenom kompilatorn första gången, utan ändringar. Alla fyra miljöerna byggde utan fel. Utan `hemligt.ini`: flash 9,6 % (629 380 byte), RAM 11,2 % (36 848 byte). Med påhittade uppgifter i en tillfällig `hemligt.ini`, som togs bort direkt: flash 19,0 % (1 243 852 byte), RAM 20,0 % (65 492 byte). Inga varningar i projektets egna filer med `-Wall -Wextra`, inte heller med ramverkets avstängda varningar påslagna. Rollback är på och `partitions.bin` har `app0` och `app1`. `firmware/skydd-test` (alla fyra miljöerna) och `firmware/rorelse-test` byggde igen med samma storlek som förut och utan varningar. Proven i `test/` för `lo`, `rorelse-test` och `skydd-test` går igenom. Inte provat på kortet.

Lo provat på kortet (2026-12-05, kväll). Första gången robotens firmware körs på skärmkortet. Flashat via USB från Dennis dator, utan `hemligt.ini`, utan servon och utan matning i J9.

- Bildtakten håller 30 bilder per sekund hela tiden. Arbetet per bild är oftast 15 till 18 ms av 33, upp till 21 ms vid händelser och 21 till 27 ms medan Lo ligger. Första bilden efter start tar 30 ms.
- Ansiktet ser mjukt och rent ut på skärmen, utan streck och ryck. Tårar och svett syns.
- Skyddet: starten räknas som `ström på`, inga onormala omstarter, vanligt läge, och raden nollställs efter en minut. Versionen kör från `app0`, nästa uppdatering går till `app1`. Wi-Fi är av som väntat. Säkert läge, vakthunden och uppdatering via nätet är inte provade.
- Rörelsesensorn svarar på 0x6B med rätt register. 99,8 till 100 prov per sekund, längsta glapp 11,5 ms och inga läsfel. Läsningen mellan banden räcker, sensorns kö behövs inte. Lagningen av halvlästa värden behövs: 1 till 5 lagade per sekund när Lo står still. Gyrots nollpunkt är cirka −1,9, 1,4 och −0,3 grader per sekund.
- Sensorns axlar: x pekar uppåt längs skärmen (upprätt ger x cirka +1 g) och z ut genom kortets baksida (på rygg ger z −1 g). y är inte mätt.
- Sinnena: petning, klapp, knuff från knack i bordet, lyft och ställ ner, skakning, vält och res upp kommer alla från pekytan och sensorn. Förloppen stämmer med skissen: lyft ger svett, skakning ger svett och sedan tårar och Ledsen. Klappen kom åtta gånger på två sekunder med snabba drag, och humöret var fullt efter sex.
- Huvudet utan servon: servona startar efter att sensorn är redo, vinklarna står nära mitten, ingen puls i vila, och pulsen stoppas när Lo ligger.
- Lo lär sig upprätt läge vid start. Kortet låg först på rygg, och då blev upprätt i handen ett vält. Kortet måste stå stadigt vid start: när det vickade mot en bok var stöten 0,005 till 0,022 g, över gränsen `stillaAcc` på 0,015 g, och sensorn blev aldrig redo. Servona startade då efter 10 s utan sensorn. Stående stadigt var stöten 0,000 till 0,001 g och sensorn redo efter cirka en sekund.
- Fel i `beteende`: när Lo välter mitt i ett lyft slutar `sinnen` räkna Lo som lyft, men beteendet får ingen `Ställ ner`. Oron står då kvar på 0,85 efter `Res upp`, och Lo svettas i stället för att gråta tills den lyfts och ställs ner igen. Hände båda gångerna Lo lades på sidan. Rättat samma kväll: `valt()` i `beteende.cpp` sätter `s.lyft = false`, och beteendeskissen gör likadant. Nya prov: förloppet `lyft-valt` i `modell-prov.js` och "lyft och vält i luften" i `kedja-prov.cpp`, från sensorn till uttrycket. Båda föll före rättningen på samma sätt som kortet (Svettas efter res upp, oron kvar på 0,85) och går igenom efter. Efter rättningen gråter Lo direkt efter res upp, och oron är 0,06 efter 15 s. Alla prov i `firmware/lo/test` går igenom, också `make manga`. Flashat och provat på kortet samma kväll: lyft och vält ger oron 0,40 medan Lo ligger, Gråter direkt efter res upp, Ledsen efter cirka 20 s, och oron är 0,06 efter 15 s.
- `I vila` vid start var 0,883 och 0,718 g, fast sensorn visar 1,00 g när den kör. Provet tas cirka 0,1 s efter att sensorn startats. Under 0,6 g stänger Lo av sensorn för den starten. Inte rättat.
- Tangenterna fungerar: `3` ger knuff, `6` ger vält och sedan res upp. Utan lyft före vältet blir Lo ledsen och gråter efter res upp, som det ska. Det visar att felet med oron bara kommer när Lo välter mitt i ett lyft.
- Skyddet på Lo, samma kväll: tre krascher med `K` inom en minut efter start gav säkert läge. Servona är spärrade (`r` och `p` visar det), ansiktet går med 30 bilder per sekund, och arbetet per bild är cirka 20 ms i stället för 16, eftersom ringen och texten ritas ovanpå. Första bilden i säkert läge tog 46,9 ms. `V` hängde slingan och vakthunden startade om kortet efter 5 s, med orsaken `vakthund` och fortfarande säkert läge. `n` och `s` gav en anmäld omstart i vanligt läge, utan ring. Skyddstestet provades inte först, eftersom Lo har samma kod.
- Statusringen i säkert läge, sedd på kortet och i foto: gul, tunn och jämn runt kanten. Texten "Säkert läge" och "Servona är av" går att läsa. Den står mycket nära ögonen, och "läge" nuddar nästan högra ögat. Om den krockar när Lo tittar nedåt är inte bedömt.
- `I vila` efter omstarter utan strömavbrott var 1,010 till 1,096 g. De låga värdena (0,718 och 0,883) kom bara när strömmen kopplades in.
- Wi-Fi och uppdatering via nätet, natten till 2026-12-06, med `hemligt.ini` ifylld av Dennis. Wi-Fi kommer upp efter cirka en sekund och signalen varierar mellan −48 och −78 dBm på samma plats. En gång tappades Wi-Fi och kom tillbaka inom en sekund. Bildtakten påverkas inte av Wi-Fi.
- Uppladdning via nätet fastnade först efter `Authenticating...OK` med "No response from device". Två orsaker på datorn: Tailscale hade en väg till hemnätet, så trafiken till kortet gick via Tailscale och kortet kunde inte koppla tillbaka, och Wi-Fi-nätet var satt som offentligt i Windows, så brandväggsregeln för privata nät gällde inte. Löst med Wi-Fi som privat nät, en brandväggsregel för TCP 31501 från det lokala nätet, `--host_port=31501` i `PLATFORMIO_UPLOAD_FLAGS`, och Tailscale nedkopplat under uppladdningen.
- Uppladdningen fungerar: ljus ring som fylls med "Ny version" och "Tas emot", omstart, grön ring med "Väntar på intyg" och intyg efter 60 s med Wi-Fi uppe. Medan den gröna ringen fylls är arbetet per bild 25 till 28 ms mot 16 annars, och bilden när ringen tas bort tog 47 och 52 ms. Bildtakten höll cirka 30 men marginalen är liten.
- Väg tillbaka: `ota-trasig-krasch` kraschade efter 20 s före intyget, och startprogrammet startade den förra versionen. Monitorn sa "Platsen app0 har en version som startprogrammet backade från." Sedan en vanlig uppladdning igen, intygad i `app0`. Den röda ringen syntes inte, som väntat. `ota-trasig-utan-nat` är inte provad.
- Uppladdningsverktyget i pioarduino skriver ut OTA-lösenordet i klartext på raden `Options` (det körs med `--debug`). Lösenordet hamnade i chatten och ska bytas. Inte rättat.
- Inte provat: `ota-trasig-utan-nat` och servona på bänken.

Att göra härnäst: fortsätt i den ordning som Öppna beslut i `decisions.md` anger.

## 2026-12-06

- B34: hornet kapas 4,5 mm från mitten. Med fickans spel 0 från testbit v3 blir den håliga axeln cirka Ø 13,4 mm, och podden på Ø 20 får 3,3 mm gods. Locket på Ø 13 räcker fortfarande inte och står som öppet beslut.
- B35: poddlocket blir Ø 15 mm och podden står kvar på Ø 20, med 2,5 mm kant. Lockets passning och bron över fickan är provade vid Ø 13, inte vid Ø 15. Formbeskrivningen, sprängskissen och formskisserna är ändrade.
- Waveshares STEP-modell och måttritning för kortet med glas hämtade och lagda i `hardware/skarmkort/`. Modellens nollpunkt är glasets mitt. Ur den: J9 sitter 14,3 mm åt Los högra sida i höjd med glasets mitt, det övre M2-hålet 17,75 mm ovanför mitten och de nedre 14,95 och 15,45 mm under. Distansernas djup (10,9) och hålens avstånd stämmer med mätningen 2026-12-03. J9:s stift når 12,95 mm i modellen mot 12,1 mätt, och mätningen gäller.
- J9:s stiftspetsar: modellens 12,95 mm gäller i stället för skjutmåttets 12,1. Dennis bedömer att modellen är mer exakt, och det djupare värdet är det säkra. Bygelkablarna når då cirka 23 mm bakom glaset.
- Förslag Ägg med bygel i `docs/formskisser.html`: samma huvud, krage och bygel, men kroppen är ett ägg (Ø 54 × 50 mm, 45-graders kon nedtill) på en rund platta (Ø 104 × 7). Lo blir cirka 145 mm hög i stället för 125, och stålbitarna ryms inte i den runda plattan. Inget beslutat.
- B36: kroppen blir ett ägg på rund platta. Dennis och barnen valde ägget. Huvudet, kragen, bygeln och poddarna står kvar. Äggets mått, plattans diameter och vikten är öppna. Grovt räknat kräver en platta på Ø 104 cirka 480 g stål och Ø 130 cirka 330 g. Powerbankens celler används inte. Plattjärnet köps inte förrän plattan är vald.
- Ägget i formskisserna är nu Ø 82 × 50, lika brett som bygelns ytterkant och lika högt som förut. Botten Ø 53, topp Ø 34. Första ägget på Ø 54 står kvar som jämförelse. CT118 fick 4 kärnor och 8 GB minne, eftersom skisserna inte hann ritas medan cad-motorn körde.
- B37: rund platta Ø 130 × 9 mm med gummilist runt kanten och tre bitar plattjärn 30 × 6 × 85 mm, cirka 360 g. Grovt räknat tål Lo cirka 2,9 N bakåt, också med vridet huvud. Gummifötterna ersätts. Skissen visar plattan.
- Huvudet ritat i build123d av en Sonnet-agent och granskat (`hardware/skal/huvud.py`): frontring, bakskal med armar för kortet och fästen för lutservot, hålig axel och nackgaller. Kontrollen mot Waveshares STEP-modell ger ingen krock med kortet, servot eller bygelkablarna. Servot har 3,05 mm till kortet och 3,12 mm till J9-kablarna. DFM är OK utan fel på både modellerna och STL-filerna. Bakskalet har kvar överhäng på armarnas plana ytor och kupolens inre topp, en spetsig kant vid försänkningarna och ett vågrätt lagerhål Ø 13,6 som i testbit v3. Huvudet väger 61,6 g med kort och servo, med tyngdpunkten 2,1 mm framför lutaxeln. Den nedre distansen på Los vänstra sida skruvas inte, eftersom servot står framför den. Där bär en arm med skumtejp kortet. Vid första granskningen underkändes bakskalets STL med 0,41 mm vägg vid försänkningarna. Agenten hade bara kört DFM på modellen. Rättat i omgång två, tillsammans med läppen (1,0 mm), luften till kortet (0,3 mm) och väggen vid servots skruvhål (1,25 mm). Inte printat. Lutningen till +25° är inte simulerad.
- Nackgallret trycks nu in utifrån, sist, i ett säte Ø 21,52 mot en kant Ø 20 på insidan, med en skåra nedtill för att bända ut det. Förut trycktes det in inifrån, och då gick det inte att sätta i när kortets skruvar dragits genom nackhålet och huvudet stängts. Kontrollen ger inget snitt, och mejseln når båda distansskruvarna. DFM är OK. Bakskalets tunnaste vägg är nu 0,82 mm i STL-filen, över gränsen 0,8. Frontringen, axeln och gallret är oförändrade.
- Känt fel i bakskalet: sätena för frontringens pelare, där skruvarna från bakhuvudet gängar in, börjar som öar i luften. Slicern varnar för svävande områden. Kontrollen räknade dem bara som överhäng. Provutskriften görs med målat trädstöd under de tre sätena, bara från byggplattan. Rättas till utskriften i slutfärg, med en hylsa runt varje pelare som växer ur väggen i 45°.

## 2026-12-12

- Frontringens pelare gick av i två provutskrifter när skärmen sattes i. Dennis tycker att monteringen av huvudet är pillig och vill hellre ha en praktisk Lo som blir färdig.
- Bilder på roboten Joy (chotdiy, Instagram). Inget repo hittat. Joy klämmer kortet mellan frontringen och en platta, och skalet hänger på lutservot.
- B38: ringen skruvas från sidan och kortet kläms. I `hardware/skal/huvud.py` är pelarna, sätena och försänkningarna i bakhuvudet borttagna. Ringen har tre klackar vid 90, -160 och -20 grader, och bakskalet har en förtjockad vägg med försänkning för en M2x6 vid varje klack. Alla tre armarna har plats för skumtejp, och kortet skruvas inte. Först ritades skruvar framifrån, men försänkningarna blev spår i ringens kant, och Dennis valde sidan.
- Kontroller: utskriftskontrollen är OK för ringen och bakskalet, både modellen och STL-filerna. De överhäng som är kvar fanns förut: armarnas plattor, nackhålets kant och lagerhålet. Tunnaste väggen i bakskalets STL är 1,0 mm, mot 0,82 förut. Hela kontrollen mot kortet och servot ger inga snitt. Klackarna har 0,3 mm luft till bakskalet, och skruven får 4,3 mm gänga. Vinklarna valdes genom att svepa en klack var 5:e grad mot bakskalet, kortet och servot. Inte printat. Om skumtejpen håller kortet stilla är inte provat. Att mejseln når skruvarna förbi bygeln är bara kontrollerat mot poddarnas Ø 20, eftersom bygeln inte är ritad.
- Slicern varnade för svävande områden i det nya bakskalet. Orsaken var kanten som nackgallret vilar mot: dess undersida slutade 2 mm innanför klotets insida och började som en ö i luften, fyra lager innan konen nådde väggen. Felet fanns redan i förra utskriften men skylldes då på pelarnas säten. Rättat: konen under kanten går nu ut till klotets insida, så att kantens undersida sitter i väggen redan i första lagret. Ett skript som skär delen i lager på 0,2 mm och letar efter bitar utan något under sig hittade ön före rättningen och inget efter, varken i bakskalet eller i ringen. Utskriftskontrollen är OK, och tunnaste väggen i STL-filen är 1,2 mm.

## 2026-12-13

- Huvudet är hopsatt. Nästa steg är etapp 3, kopplingen på bordet, eftersom kropp, bygel och platta inte är ritade och inte heller kabelvägen ut ur huvudet. Kortets USB-C är dold bakom ringen, så kortet får ström genom J9 stift 1 och 3 och uppdateras via Wi-Fi.
- J9 stift 1 bekräftat med multimeter. Märkningen på kortet: övre raden 17, 16, 14, 3, 1, 0, DP, DN, G, 5V (pricken vid 5V), nedre raden 13, 12, RXD, TXD, G, 3V3, SDA, SCL, G, BAT. Det stämmer med stifttabellen i `bom.md`: udda stift i övre raden, jämna i nedre. Med USB från datorn: 5,16 V mellan 5V och G, cirka 46 mV på BAT.
- En vanlig dupontkabel (2,54 mm) provades på J9 och låg över stift 13 och 12. J9 har 1,27 mm delning och behöver bygelkablarna i inköpslistan. Raden i `bom.md` är förtydligad.- Första provet med ström genom J9: kortet utanför huvudet, 5V och G från ett strömkort för kopplingsplattor (MB102, matat via USB, byglarna på 5V) på den stora kopplingsplattan. Ingen diod. Skärmen startade, och ett servo på J9 13 (stift 20, GPIO13) rörde sig med `firmware/lo`. Kopplingen till J9 gjordes med vanliga dupontkablar och var för glappig för att prova kontrollerat. Görs inte om på 5V, eftersom BAT sitter 1,27 mm under. Väntar på bygelkablarna med 1,27 mm hona.
- `docs/kopplingsschema.html`: kopplingsschemat för bordet i etapp 3, med J9 som på kortet, S1, S2 och S3, servona och strömkabeln.

## 2026-12-14

Skrivet av AI:n på Dennis dator, som saknar PlatformIO. Logiken är provad med `clang++`. Inget är kompilerat med PlatformIO efter ändringarna och inget är provat på kortet.

- Dennis har flashat över Wi-Fi och det gick bra (sagt 2026-12-14). Det är den väg han vill använda framöver.
- En andra kropp för Lo undersökt: skärmkortet på baksidan av en MagSafe-powerbank, på telefonens rygg. Förslag F5 i `decisions.md` och skiss i `docs/ryggskarm-skiss.html`. Dennis valde att börja med steg 1, Lo på kortet, som är gemensamt med skrivbordsroboten.
- Släckt läge i `firmware/lo` (B39), ny modul `slackt`: tre snabba tryck på skärmen släcker Lo, med bakgrundsljuset av och ingen puls till servona, och tre snabba tryck till tänder Lo. Trycken räknas på pekytans råa prov före `sinnen`, som slår ihop tre snabba tryck till en beröring. Medan Lo är släckt får `sinnen` inget finger, och Wi-Fi, uppdatering via nätet, skyddet och beteendet går som vanligt. Efter en omstart är Lo tänd. Ny tangent `t`. Alla gränser är gissade.
- Nytt prov `slackt-prov.cpp` (`make slackt`): kända förlopp i 34 lägen mellan fingret och proven, 20 000 trippeltryck i slumpad takt som alla hittas, 20 000 följder av tre lugna petningar som aldrig byter läget, och 400 000 slumpade prov i fyra inställningar där modulen byter läge i samma prov som en egen modell av reglerna. Kedjan har ett trettonde förlopp: trippeltryck släcker, servona får ingen puls, ett drag, en petning och ett knack tänder inte, och trippeltryck tänder. Alla prov i `make` och `make manga` går igenom med clang på en Mac.
- Provet visar en svaghet: tappar pekytan två enstaka prov under ett tryck på knappt en sekund räknas det som tre tryck med `glappMin` 0,05. Med 0,09 gör det inte det. Om pekytan tappar prov medan fingret ligger kvar är inte känt, så värdet står kvar tills det är provat på kortet.
- `main.cpp` är syntaxprovad mot stubbar med `clang++`, inte kompilerad med PlatformIO.

- Dennis frågade vad som kan få Lo att sticka ut bland skrivbordsrobotar. AI:n pekade på fem luckor. Dennis valde de två första, händelser utifrån och minne över tid, och bad AI:n titta på den tredje, att Lo gör för lite när ingen rör den.
- Bud utifrån (B40), nya moduler `bud` och `bud-kort`: UDP-datagram på port 4210 med sju ord blir händelser i beteendet eller släcker och tänder Lo. Nytt verktyg `verktyg/bud.py`, som skickar varje bud två gånger och är gjort för att köras som hook i Claude Code. Hookformatet är läst i dokumentationen samma dag, inte kört.
- Beteendemodellen utökad, lika i `docs/beteende-skiss.html` och i `firmware/lo`: fem händelser utifrån, händelsen Vaknar till, läget väntar, och två värden som sätts utifrån, natt och trygghet. Jämförelsen mot skissen: 22 förlopp, 104 458 steg, största avvikelse 9e-14 med double och 5e-4 med float. Med natt 0 och trygghet 0 är talen desamma som förut.
- Dygnet (B41), nya moduler `dygn` och `dygn-kort`: klockan från nätet med SNTP, natt mellan 23.00 och 06.30, och en sovande Lo som vaknar till av sig själv på dagen. Provet med trettio dygn: 24,5 väckningar per dag, 4,1 per kväll, ingen på natten.
- Minnet (B41), nya moduler `minne` och `minne-kort`: tryggheten växer av klappar och sjunker av skakningar, vält, hårdhänta knuffar och tjat, och sparas i NVS. Första försöket var för snabbt: tryggheten nådde taket på två veckor, och en enda klapp sparades aldrig eftersom glömskan åt upp marginalen. Takten sänktes till 0,004 per klapp och högst en klapp per fem minuter, och det en händelse ändrar sparas nu alltid vid nästa tillfälle. Provet med ett års vardag: 0,51 efter 30 dagar, 2 457 skrivningar på året, som mest 9 på ett dygn.
- Ny modul `liv` som kopplar buden, dygnet och minnet till beteendet, så att samma kod körs på kortet och i proven. Den spelar också en liten scen när Lo vaknar till: ser sig om, ser på dig, spanar (en skygg Lo) eller morgon (dagens första väckning). Det är det som gick att göra av den tredje luckan med det ansiktet redan kan.
- `main.cpp` tar emot datagrammen, läser klockan och håller minnets lagring. Nya tangenter: `7`, `8`, `9`, `0` och `i` för buden, `a` vakna till, `d` låtsas natt, `m` klockan, minnet och buden, `+` och `-` för tryggheten. `nat`, `skydd` och `skydd-kort` är orörda, så kopiorna i skyddstestet har samma kod.
- Nya prov: `make bud` (116 kontroller och 64 för `bud.py`), `make dygn` (5 081), `make minne` (24 126) och `make liv` (356). Kedjan har fem nya förlopp, arton i allt. De tretton äldre gick igenom oförändrade med livet inkopplat. Alla prov i `make` och `make manga` godkända från ett rent bygge.
- Hittat på vägen: i den konstgjorda världen får en stillastående Lo en knuff av sig själv ungefär en gång per tio timmar, av ett halvläst sensorvärde som lagningen i `sensorlasning` inte tar. Mätt med 100 frön à tio minuter. Felet är äldre än dagens ändringar och är inte rättat. De två långa nya förloppen i kedjan går därför utan rörelsesensor. Punkt i Öppna beslut.
- `main.cpp`, `bud-kort.cpp`, `dygn-kort.cpp` och `minne-kort.cpp` är syntaxprovade mot stubbar med `clang++`. Anropen till ramverket är lästa i källkoden för Arduino-ESP32 3.1.1. Inget är kompilerat med PlatformIO.

Att göra härnäst: ladda upp `firmware/lo` via nätet. Prova släckt läge, och sedan stegen under Prova livet i mappens README. Det är första gången dagens kod kompileras med PlatformIO, så felutskrifter från bygget är väntade.

## 2026-12-15

- Dennis skulle ladda upp från Windows-datorn. Då visade det sig att gårdagens ändringar låg ocommittade på Macen, och att Macens kopia av repot låg 24 commits efter GitHub. AI:n hade inte kontrollerat det innan arbetet började.
- Ändringarna lagda ovanpå det senaste läget. Besluten hette B34, B35 och B36 på Macen, men de numren var redan tagna (hornet, poddlocket, ägget). De heter nu B39 (släckt läge), B40 (bud) och B41 (dygn och minne), i dokumenten, koden och proven.
- Rättningen från 2026-12-05, att ett vält mitt i ett lyft avslutar lyftet, ligger nu under tilläggen i modellen och skissen. Fem filer krockade och löstes för hand: `AGENTS.md`, den här loggen, `decisions.md`, `firmware/lo/README.md` och `modell-prov.js`.
- Alla prov i `make` godkända från ett rent bygge efter sammanslagningen, också `make manga`. Kedjan har nitton förlopp, och modellen jämförs mot skissen i 23 förlopp, 105 601 steg. Talen i gårdagens rader (arton förlopp, 22 förlopp och 104 458 steg) gällde den gamla kopian.
- Nytt i `main.cpp`: i säkert läge står buden, klockan och minnet av. Kortets USB-port sitter dold bakom ringen sedan huvudet sattes ihop (2026-12-13), så inget av det nya ska kunna hindra en uppdatering via nätet. Syntaxprovat mot stubbar, inte kompilerat med PlatformIO.
- Halvlästa sensorvärden: på kortet lagades 1 till 5 värden per sekund när Lo stod still (2026-12-05). Modellens värsta läge ger 3,8. Den knuff av sig själv som hittades i går i den konstgjorda världen kan alltså finnas på kortet också. Inte sett där, inte rättat.
- Committat och pushat på förmiddagen. Dennis hämtade på Windows-datorn och byggde miljön `ota` med PlatformIO: inga fel, första gången släckt läge och livet kompileras. Flash 19,4 % (1 272 720 byte), RAM 20,2 % (66 220 byte), mot 19,0 % och 20,0 % den 2026-12-05. Varningarna är inte granskade.
- Uppladdningen via nätet stannade direkt: namnet med `.local` gick inte att slå upp från Windows-datorn. Kortet var uppe och svarade på samma namn från Macen, och visade sig som mål för uppdatering. Felet ligger alltså i namnuppslaget på Windows-datorn. Uppladdningen gick dessutom ut på en slumpad port, inte 31501 som brandväggsregeln från 2026-12-05 gäller.
- Andra försöket gick igenom på 103 s, efter de tre steg AI:n föreslog: kortets adress i `kortets_adress` i `hemligt.ini`, Tailscale nedkopplat och `--host_port=31501` i `PLATFORMIO_UPLOAD_FLAGS`. Vilket av dem som behövdes är inte känt.
- `verktyg/bud.py fraga --visa` kört från Windows-datorn: budet skickades, med adressen ur `hemligt.ini`. Vad Lo gjorde är inte rapporterat än, och inte heller om versionen blev intygad. Kortet svarar på ping från Macen efter uppladdningen.
- Raden `Options` från uppladdningen kom med i chatten igen, så lösenordet för uppdatering ska bytas, som redan 2026-12-05.

Att göra härnäst: se vad Lo gjorde av budet. Sedan släckt läge och stegen under Prova livet i mappens README. Byt lösenordet för uppdatering.

## 2026-12-18

- Repot fick licensen Apache 2.0 (`LICENSE`) och en `NOTICE`. Repot var redan publikt men saknade licens, så ingen fick använda koden. Valet gjordes efter en genomgång av `summer-exe/deskbot`, som har samma licens.
- `NOTICE` listar det som kommer från andra: Waveshares drivrutiner och modell av skärmkortet (Waveshares repo saknar licens, så de följer Waveshares villkor), Espressifs två filer (Apache 2.0) och de tre typsnitten (SIL OFL 1.1).
- Öppet: om Waveshares STEP-modell på 14 MB ska bytas mot en länk, som deskbot gör med tillverkarnas modeller.

## 2026-12-23

- Lo hinner inte bli klar till jul. Ett tillfälligt julskal ritat i `hardware/skal/julskal.py`, så att Lo kan stå framme på julafton: kropp med fot, hållare och baklucka. Inga servon, och ström genom kortets egen USB-C. Det gamla huvudet går inte att använda till det, eftersom ringen döljer USB-C. Kortet skruvas i en platt hållare i de tre distanserna, med raka skruvar bakifrån.
- Kontrollerna i `kontroll_julskal.py` är godkända: ingen krock med Waveshares modell av kortet, kortet och hållaren går in rakt bakifrån, och inga svävande bitar i utskriften. Utskriftskontrollen är OK för modellerna och STL-filerna. Räknat välter Lo vid ett tryck på cirka 65 g mitt på glaset, och vid cirka 160 g med 150 g i botten. Därför häftmassa under foten. USB-kontaktens mått är antagna. Inte printat.
- Mikrofonen används inte av `firmware/lo`. Rösten (F1) är inte byggd, så Lo kan inte svara på tal.
- Tomtedelar till julskalet (`hardware/skal/julskal_tomte.py`): röd luva, vit kant, vit tofs och röd rock, som löstagbara delar. Kroppen är oförändrad. Det vita ovanför rocken blir skägget. Hopsatta utan krockar, utskriftskontrollen är OK. Lo blir 128 mm hög och välter räknat vid cirka 86 g mitt på glaset. Första luvan hade en kontur som korsade sig själv och kontrollen missade det, så den kräver nu också ett minsta avstånd till kroppen. Inte printat.
- Dennis väntar med mikrofonen.
- Utskriften av julskalets kropp, hållare och lucka startad kl. 12:38 i vit PLA, alla tre på samma platta: 0,2 mm lager, inget stöd, 25 procent fyllning, 5 mm brim som tas bort före monteringen. Beräknat 4 h 12 min och 60 g. Första lagret på luckan ligger fast. Tomtedelarna är inte utskrivna.
