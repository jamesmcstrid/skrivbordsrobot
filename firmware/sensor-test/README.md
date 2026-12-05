# Sensortest: knuff, lyft, skakning, vält, petning och klapp

Loggprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det läser rörelsesensorn och pekytan, kör modulen `sinnen` och skriver mätvärden och händelser i seriell monitor. Skärmen visar en färg för varje händelse.

`sinnen` gör om pekytan och rörelsesensorn till händelserna i [beteendeskissen](../../docs/beteende-skiss.html): `peta`, `klapp`, `knuff`, `lyft`, `ner`, `skaka`, `valt` och `upp` (B15, B16, B18, F3). Trösklarna går inte att gissa. Testet finns för att spela in riktiga knuffar, lyft och skakningar, så att trösklarna kan sättas efter mätvärden.

## Läget

- **Kompilerat** med PlatformIO 6.2.0 och pioarduino 53.03.11, första gången 2026-12-04 och igen 2026-12-05 med kopian av `sinnen` från `firmware/lo`: flash 414 688 byte (6,3 %), RAM 23 312 byte (7,1 %). Inga fel och inga varningar i projektets egna filer, inte heller med `-Wall -Wextra`.
- **Avbrottsstiften rättade** 2026-12-04: expanderns EXIO4 och EXIO5 är ingångar, så att de inte driver mot sensorns INT2 och INT1. Se [Avbrottsstiften](#avbrottsstiften).
- **Provkört på datorn:** `sinnen` i 20 prov med konstgjorda signaler, alla godkända, också med 50 olika brus. Skriptet som läser loggen är provat på en konstgjord logg.
- **`sinnen` är en kopia från `firmware/lo`** sedan 2026-12-05. Modulens hem är `firmware/lo/src`, och `src/sinnen.h` och `src/sinnen.cpp` här är kopierade därifrån, så att inspelningen görs med samma regler som roboten använder. Kopian har en rättelse (`knuffUppgang`): en mjuk början på en stöt kunde göra att ett knack inte blev en knuff. Proven här går igenom med kopian, och programmet kompilerar med den utan ändringar.
- **Inte provat på kortet.** Det är inte känt att sensorn svarar på 0x6B, att registren blir som de skrivs, eller att 100 prov per sekund hinns med medan pekytan läses.
- **Alla trösklar är gissade.** De står i `src/sinnen.h` och är märkta GISSAT.
- **Kortet sitter inte i Lo än.** En knuff fortplantar sig annorlunda i ett löst kort än i en robot med stålplatta. Inspelningen ger brusnivåer och storleksordningar. Den görs om när Lo är hopsatt (etapp 4 och 5).

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

1. Ställ kortet som det ska sitta i Lo: skärmen lodrät och vänd mot dig. Tejpa fast det mot något tungt som står stadigt, till exempel en bok, eller ställ det i testbiten. Det ska stå så från start.
2. Koppla kortet till datorn med USB-C. Lägg kabeln så att den inte drar i kortet.
3. Öppna mappen `firmware/sensor-test` i VS Code med **File → Open Folder**. Öppna just den mappen, inte hela repot.
4. Klicka på **PlatformIO: Upload** i listen längst ner. Vänta på `SUCCESS`.
5. Öppna seriell monitor med **PlatformIO: Serial Monitor**. Allt den visar sparas också i `logs/device-monitor-<datum>-<tid>.log` i den här mappen. Raden `--- Logging an output to ...` visar var.
6. Rör inte bordet. Skärmen är grå medan nollpunkten lärs in och blir svart efter ett par sekunder. Då är sensorn redo.
7. Tryck `l` i monitorn. Skärmen blir mörkblå och datarader strömmar förbi.
8. Följ inspelningsschemat nedan. Tryck `m` före varje moment.
9. Tryck `m` en sista gång och sedan `l`. Stäng monitorn.
10. Skicka loggfilen, se [Efter inspelningen](#efter-inspelningen).

Från terminalen går det också: `pio run -t upload` och sedan `pio device monitor`, i den här mappen.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

## Inspelningsschema

Tryck `m` före varje moment. Markeringarna numreras 1, 2, 3 och så vidare, och skriptet som läser loggen räknar med just den här ordningen. Missar du ett moment: gör det igen och tryck `m` före. Skriv i chatten vilka nummer som blev fel.

Tar cirka tio minuter. Titta på skärmen under tiden: färgen säger vad Lo tyckte hände.

| `m` nr | Gör så här | Väntade händelser |
|---|---|---|
| 1 | Stilla i en minut. Rör inte bordet. | inga |
| 2 | Skriv vanligt på tangentbordet i 30 sekunder, i ett annat fönster än monitorn (annars tar kortet emot tangenterna). | inga |
| 3 | Tio knackningar med knogen i bordet, cirka 10 cm från kortet. Tre sekunder mellan. | 10 knuff |
| 4 | Tio knackningar i bordet en halv meter bort. Tre sekunder mellan. | 10 knuff, om de känns |
| 5 | Fem lätta knuffar på boken eller hållaren, inte på skärmen. Tre sekunder mellan. | 5 knuff |
| 6 | Fem lyft: lyft lugnt, håll i luften i tre sekunder, ställ tillbaka upprätt, vänta tre sekunder. | 5 lyft, 5 ner |
| 7 | Fem skakningar: lyft, skaka i två sekunder, ställ tillbaka, vänta tre sekunder. | 5 lyft, 5 skaka, 5 ner |
| 8 | Tre vältningar: åt vänster, åt höger och bakåt. Låt ligga i tre sekunder, ställ upp, vänta tre sekunder. | 3 valt, 3 upp |
| 9 | Tio petningar: korta lätta tryck på olika ställen. Två sekunder mellan. | 10 peta |
| 10 | Tio klappar: ett drag över skärmen var, cirka 3 cm. Två sekunder mellan. | 10 klapp |
| 11 | Klappa fram och tillbaka utan att lyfta fingret i fem sekunder. | flera klapp |
| 12 | Håll fingret stilla på skärmen i tre sekunder, fem gånger. Två sekunder mellan. | inga |
| 13 | Slut. Tryck sedan `l`. | |

## Tangenter i monitorn

| Tangent | Gör |
|---|---|
| `l` | Starta eller stoppa loggningen |
| `m` | Skriv en numrerad markering i loggen |
| `u` | Spara läget just nu som upprätt. Kortet ska stå upprätt och still |
| `s` | Skriv en statusrad nu |
| `h` | Visa hjälpen |

Monitorn visar tangenten du trycker. Hamnar den mitt i en datarad hoppar skriptet över den raden.

## Skärmen

| Färg | Betyder |
|---|---|
| Grå | Nollpunkten och upprätt läge lärs in. Rör inte kortet |
| Svart | Redo, loggningen är av |
| Mörkblå | Redo, loggningen är på |
| Gul | peta |
| Grön | klapp |
| Orange | knuff |
| Blå | lyft |
| Turkos | ner |
| Lila | skaka |
| Röd | valt |
| Vit | upp |

Händelsens färg står i en sekund. Skärmen målas om i band om 20 rader, ett band per prov, så det tar cirka 0,2 sekunder innan hela skärmen har bytt färg. Annars skulle målningen ta tid från mätningen.

## Så läser du raderna

Alla rader som inte är data börjar med `#`. Siffrorna i exemplen är påhittade.

```
# Rörelsesensor QMI8658 på 0x6B, revision 0x79. CTRL1=40 CTRL2=23 CTRL3=63 CTRL5=11 CTRL7=43
tid_ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pek,px,py,servo
84210,0.0123,-0.9871,0.1502,1.25,-0.69,0.41,0,0,0,0
# markering 3 84215
# handelse knuff 86532
# status 90000 | redo | prov/s 100,0 | sena 0 | läsfel 0 | arbete max 2,1 ms | pek max 1,4 ms | stöt max 0,214 g | vrid max 3,1 grader/s | vinkel 1,2 | nollpunkt 1,21 -0,68 0,40 | loggar
```

**Startraden** visar registren efter starten. Väntat: `CTRL2=23 CTRL3=63 CTRL5=11` och `CTRL1` med bit 6 satt (till exempel `40`). Står det `VARNING` eller `FEL` fungerar inte sensorn som tänkt.

**Dataraderna**, en per prov, 100 per sekund:

| Kolumn | Betyder |
|---|---|
| `tid_ms` | Millisekunder sedan start |
| `ax_g`, `ay_g`, `az_g` | Acceleration i g på sensorns tre axlar. I vila är längden 1 g, riktad uppåt |
| `gx_dps`, `gy_dps`, `gz_dps` | Vinkelhastighet i grader per sekund. Nollpunkten är inte borttagen |
| `pek` | 1 när fingret är nere, annars 0 |
| `px`, `py` | Fingrets läge i bildpunkter, 0 till 411. 0 när fingret är uppe |
| `servo` | 1 när servona rör sig. Alltid 0 i det här testet. Finns för att samma loggform ska gå att använda när servona kommer |

**Statusraden** kommer var femte sekund:

| Fält | Betyder |
|---|---|
| redo | Nollpunkten och upprätt läge är inlärda. Annars händer inget i rörelsesensorn |
| prov/s | Prov per sekund. Ska vara 100 |
| sena | Hur många gånger ett varv kom mer än 10 ms för sent |
| läsfel | Misslyckade läsningar av sensorn |
| arbete max | Längsta tid för ett varv: sensor, pekyta, sinnen, utskrift och skärm. Ska vara under 10 ms |
| pek max | Längsta tid för att läsa pekytan |
| stöt max | Största avvikelse från tyngdkraften som `sinnen` såg, i g |
| vrid max | Största vridning med nollpunkten borttagen |
| vinkel | Vinkel från upprätt just nu, i grader |
| nollpunkt | Gyrots nollpunkt på tre axlar, som `sinnen` har lärt sig |

## Hinner raderna ut?

En datarad är som längst 74 tecken (`4294967295,-7.9998,-7.9998,-7.9998,-1024.00,-1024.00,-1024.00,1,411,411,0` och radslut), oftast cirka 55. 100 rader per sekund blir som mest 7 400 byte per sekund.

En vanlig serieport i 115 200 baud skickar 10 bitar per byte, alltså 11 520 byte per sekund. Raderna tar då som mest 64 % av den. Skärmkortet skickar dessutom över processorns egen USB (`ARDUINO_USB_CDC_ON_BOOT=1`). Där används inte baudtalet, och USB i full fart klarar mycket mer. Utskriften går till en buffert på 4 096 byte, så att en kort stund där datorn inte hämtar inte stoppar mätningen.

Antagande: att datorn läser i den takten. `prov/s` och `sena` i statusraden visar om det håller.

## Efter inspelningen

Klistra in eller dra in i chatten:

1. Loggfilen `firmware/sensor-test/logs/device-monitor-<datum>-<tid>.log`. Den är cirka 3 MB. Går den inte att bifoga: be AI:n på datorn checka in den i den här mappen och pusha.
2. Hur kortet stod: på vad, och om kabeln drog.
3. Vilka markeringar som blev fel eller gjordes om.
4. Det du såg på skärmen som inte stämde, till exempel "knackningarna långt bort gav ingen färg".

Har du python3 med numpy och make med g++ kan du också köra skriptet själv och klistra in det det skriver:

```
python3 verktyg/las-logg.py logs/device-monitor-<datum>-<tid>.log
```

Skriptet skriver för varje markering vad som skulle göras, toppvärden ur rådata, brus i stillheten, vad `sinnen` såg (stöt, vridning, vinkel), vilka händelser kortet gav och vilka `sinnen` ger på datorn med de nuvarande trösklarna. Nya trösklar går att pröva på samma logg: `python3 verktyg/las-logg.py loggfil knuffAcc=0.06 lyftTid=0.5`.

## Filerna

| Fil | Innehåll |
|---|---|
| `src/main.cpp` | Loggprogrammet: takten, tangenterna, utskriften och skärmen |
| `src/sinnen.h`, `src/sinnen.cpp` | Modulen `sinnen`. Ingen Arduino-kod och inget dynamiskt minne, så den går att provköra på en dator |
| `src/rorelsesensor.h`, `src/rorelsesensor.cpp` | Startar QMI8658C med Waveshares drivrutin, skriver mätområde, takt och filter i registren och läser mätvärdena |
| `src/waveshare/` | Waveshares drivrutiner, oförändrade. Ny här: `Gyro_QMI8658`. Källa och två fel i den: `src/waveshare/README.md` |
| `test/prov.cpp` | Prov av `sinnen` med konstgjorda signaler |
| `test/spela-upp.cpp` | Spelar upp en inspelad logg genom `sinnen` |
| `test/Makefile` | Bygger och kör proven |
| `verktyg/las-logg.py` | Läser en logg och sammanfattar varje markering |

## Proven på datorn

Kräver `make` och `g++` med C++17. I mappen `test`:

```
make              # bygger och kör alla prov
make manga        # samma prov med 50 olika brus
make spela-upp    # bygger uppspelningen, som skriptet använder
bygg/prov --logg konstgjord.log    # skriver proven som en logg, för att prova skriptet
```

Bygget hamnar i `test/bygg/`, som git inte ser.

Proven, och händelserna de väntar:

| Prov | Väntat |
|---|---|
| Stilla med brus i en minut | inga |
| Knack i bordet | knuff |
| Två knack med en sekund emellan | knuff, knuff |
| Svagt knack under tröskeln (tangentbord) | inga |
| Lyft, bärs omkring och ställs ner | lyft, ner |
| Skakning | lyft, skaka, ner |
| Vält åt sidan och upp | valt, upp |
| Vält bakåt, ingen knuff eller lyft först | valt, upp |
| Servot lutar och vrider huvudet, flaggan satt | inga |
| Knack medan servot rör sig (B15) | inga |
| Vält medan servot rör sig | valt |
| Samma lutning utan flaggan | lyft, ner. Visar varför flaggan behövs |
| Petning | peta |
| Petning där pekytan tappar ett prov | peta |
| Petning som stöter till kortet | peta, ingen knuff |
| Drag på 180 bildpunkter | klapp |
| Drag fram och tillbaka, 900 bildpunkter | 4 klapp |
| Kort drag, 50 bildpunkter | inga |
| Darrigt finger, ±6 bildpunkter i 0,6 s | peta, ingen klapp |
| Darrigt finger som vilar i 3 s | inga |

Signalerna är konstgjorda: 100 prov per sekund, brus 0,002 g och 0,1 grader per sekund, en nollpunkt i gyrot på cirka 1,5 grader per sekund, och ett upprätt läge som inte ligger längs någon axel. Riktiga stötar ser annorlunda ut. Proven visar att logiken gör det den ska, inte att trösklarna stämmer.

## Så räknar sinnen

**Pekytan.** Fingret räknas som nere tills pekytan har varit tyst i 0,12 s, så att ett tappat prov inte delar en petning i två. Fingrets läge går att läsa medan det är nere (`finger()`), så att blicken kan följa det och reagera när fingret landar (B16). Läget jämnas ut något, och drag räknas först när fingret har lämnat en cirkel på 15 bildpunkter runt landningen och sedan i steg om minst 6. Det håller ett darrigt finger borta, men kostar cirka 30 bildpunkter i varje vändning när man klappar fram och tillbaka. Första klappen kommer efter 90 bildpunkters drag och sedan en ny för var 220:e, som i skissen. En petning är att fingret lyfter inom 1 s utan att ha flyttat sig mer än 25 bildpunkter och utan att ha gett en klapp.

**Rörelsesensorn.** Två lågpassfilter följer tyngdkraften: ett snabbt (0,08 s) som stötar mäts mot, och ett långsamt (0,3 s) som vinkeln mot upprätt mäts med. Gyrots nollpunkt lärs in när accelerationen är lugn. Upprätt läge sparas första gången kortet stått still i 1 s, eller med tangenten `u`. Innan dess ger rörelsesensorn inga händelser.

- **Knuff:** en skur av rörelse som är högst 0,25 s lång, minst 0,04 g stark och kommer efter minst 0,5 s stillhet. Inte om ett finger rört skärmen inom 0,3 s, eftersom en petning också skakar kortet. Händelsen kommer när skuren är slut, cirka 0,1 s efter stöten.
- **Lyft:** rörelsen håller på i minst 0,4 s, och kortet har vridits minst 4 grader eller fått en stöt på minst 0,15 g. Inte om kortet lutar mer än 40 grader, för då håller det på att välta.
- **Ner:** efter ett lyft, still och upprätt (under 30 grader) i 1 s.
- **Skaka:** minst fyra riktningsbyten inom 1 s, utspridda över minst 0,25 s, med stötar över 0,8 g eller vridning över 250 grader per sekund. Kommer `lyft` först om Lo inte redan var lyft.
- **Vält:** vinkeln från upprätt är över 60 grader i 0,5 s. Märks också när servona rör sig. Medan Lo ligger händer inget annat.
- **Upp:** efter en vält, still och upprätt i 1 s.
- **Servona (B15):** med flaggan satt, och 0,3 s efter, läses inte knuff och lyft. Skakning och vält läses ändå.

Granskningen (fråga 9) säger 45 grader för vält. Uppdraget sa cirka 60, och 60 är satt här. Det avgörs efter inspelningen.

## Avbrottsstiften

Rörelsesensorns två avbrottsstift sitter på I/O-expandern TCA9554: INT2 på EXIO4 och INT1 på EXIO5. Det står i Waveshares schema, där näten heter `Extend_IO4` = `IMU_INT2` och `Extend_IO5` = `IMU_INT1`. Testet läser sensorn över I2C och använder inte stiften.

Waveshares start, `TCA9554PWR_Init(0x00)`, gör alla expanderns stift till utgångar. Det fungerar bara om sensorn håller sina INT-stift högohmiga. Det gör den inte, enligt databladet för QMI8658C (Rev 0.9, januari 2022):

- I CTRL1 (0x02) är bit 4 till 1 reserverade. Det finns ingen bit som slår på eller stänger av INT1 och INT2. Stiften står som utgångar i stifttabellen.
- INT1 går hög i cirka 4 ms efter start (avsnitt 6.1.1).
- INT2 pulsar i sensorns takt, 940 gånger per sekund, när CTRL7 bit 7 (syncSmpl) är 0 (avsnitt 6.1.2). Waveshares start och `src/rorelsesensor.cpp` skriver CTRL7 = 0x43, alltså syncSmpl = 0.
- Varken Waveshares start eller `src/rorelsesensor.cpp` skriver något som stänger av stiften. Waveshares `setState` ändrar bara bit 0 och 6 i CTRL1.

Med alla stift som utgångar skulle expandern och sensorn alltså driva samma ledning, åt olika håll en del av tiden. Därför startar testet expandern med `TCA9554PWR_Init(0x18)`: EXIO4 och EXIO5 (bit 3 och 4) blir ingångar, övriga stift är utgångar som förut.

Den nyare versionen QMI8658A har bitarna INT1_EN och INT2_EN i CTRL1 (bit 3 och 4, 0 = högohmigt), enligt biblioteket SensorLib. Där vore stiften högohmiga med Waveshares start. Vilken version som sitter på kortet syns i startraden: databladet för C anger revision 0x79. Rättelsen behövs inte för A, men skadar inte.

Sedan 2026-12-04 startar också `firmware/lo`, `firmware/ansikte-test`, `firmware/text-test` och `firmware/ljud-test` expandern med `0x18`. De startar inte rörelsesensorn, men INT1 går ändå hög efter start. `firmware/display-test` har kvar `0x00`, eftersom det är provat och godkänt på kortet.

## Resultat

Fylls i efter inspelningen.

| Mätning | Värde |
|---|---|
| Sensorn svarar på adress | |
| Prov per sekund, sena, läsfel | |
| Arbete max per varv (ms) | |
| Brus i stillhet: acceleration (g) och gyro (grader/s) | |
| Gyrots nollpunkt (grader/s) | |
| Knack nära: stöt (g) | |
| Knack långt bort: stöt (g) | |
| Tangentbordet: stöt (g) | |
| Lyft: stöt (g), vridning (grader/s) | |
| Skakning: stöt (g), vridning (grader/s) | |
| Pekytans darr när fingret står still (bildpunkter) | |
