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
- Hemma finns laddare, stål, gummifötter, multimeter och superlim. Kvar att beställa är sex rader, se `docs/bom.md`.
