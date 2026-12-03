# Beslut

## B1 Skrivbordsrobot, inte körande (2026-12-01)

Roboten står still på skrivbordet. Det ger inget batteri, inga drivmotorer och ett enklare skal. Ström via USB-C från väggen.

## B2 Kort med inbyggd skärm (2026-12-01)

Ett ESP32-S3-kort med den runda skärmen redan monterad sparar kablage och lödning. Nackdelen är färre lediga pinnar, så det kontrolleras före köp.

## B3 Waveshare ESP32-S3-Touch-LCD-1.28 (2026-12-01, ersatt av B5)

Kortet leder ut sex GPIO på en SH1.0-kontakt. Två behövs för servona, så det räcker. Servona matas från 5 V direkt, inte från kortets 3,3 V-regulator (800 mA).

## B4 Fyra servon, två labbkort och en insatssats (2026-12-01)

Fyrpacket med 9G metallservon kostar ungefär som två lösa och ger reserv. Två ESP32 WROOM-32 köps för att labba med annat och för att testa servona medan skärmkortet är på väg. En sats smältinsatser M2–M6 täcker skalet och framtida utskrifter.

## B5 Byte till Waveshare ESP32-S3-Touch-LCD-1.46 (2026-12-01)

Roboten ska kunna höra och låta. 1.46 har mikrofon, högtalarförstärkare, 8 MB PSRAM och skärm på 412x412. Det kostar ungefär 100 kr mer än 1.28 men ersätter en separat mikrofon. Schemat visar fyra helt lediga GPIO (1, 3, 12, 13) och 5 V på stiftlisten J9, så servona får plats. Nackdelen är att J9 har 1,27 mm delning och kräver särskilda kablar.

## B6 Kamera i version 2 (2026-12-01)

Inget av de runda skärmkorten har pinnar över till en kamera. En kamera blir ett eget kort i huvudet, till exempel XIAO ESP32S3 Sense, som pratar med huvudkortet via UART eller Wi-Fi.

## B7 Utseende: Lo, slank robot (2026-12-01)

Roboten heter Lo. Den ska vara en slank och lugn robot, inte ett gosedjur. Först prövades ett lodjur med öron och tassar, men det valdes bort.

- **Silhuett C (ersatte A samma dag):** runt huvud med tjock ring runt skärmen, två sidopoddar, en krage med en halvring (gaffel) som bär huvudet via poddarna, knubbig sittande kropp med stubbiga armar och ben på fyrkantig sockel. Inspirerad av en 3D-printad robot som inte kan röra på huvudet. Lo ska kunna vrida och luta.
- **Bakhuvudet är rundat och djupt, inte platt.** Skärmen är plan fram, men skalet bakom bågar ut. Valt: rund, nästan ett halvt klot bakom skärmen. Det ger plats åt kablar, högtalare och servon, men flyttar tyngdpunkten bakåt.
- **Rörelse, två servon:** vridservot sitter upprätt i kroppen och vrider kragen. Kragen bär en gaffel (halvring) runt huvudets undersida som slutar i sidopoddarna. Huvudet hänger mellan poddarna, och lutaxeln går genom dem. Lutservot ligger i bakhuvudet, och via en tryckt axel fäster det i gaffelns vänstra pod (se B9). Höger pod har ett lager. Kroppen rymmer bara ett servo, därför sitter det andra i huvudet. (Lutaxelns utförande ersatt av B11.)
- **Lagerring** mellan kropp och krage bär huvudets vikt, så att vridservots axel slipper. Kabelbunten går genom gaffeln med en slack slinga. (Ersatt av B12: servoaxeln bär vikten, ringen tar sidotryck.)
- Ritningar: [utseende-forhandsvisning.html](utseende-forhandsvisning.html), avsnittet Hopbyggnad.
- **Huvudet är större än kroppen:** skivan är 1,6 gånger kroppens bredd (valt 2026-12-01 i skissen).
- **Skalet:** grå PLA, matt, släta ytor. Armar och ben är formade i kroppen och rör sig inte. Rörliga armar tidigast i version 2. Inga öron, tassar eller svans.
- **Delas per del:** ring, poddar, krage, kropp och sockel blir egna delar. Då kan färg läggas till senare utan att något ritas om.
- **Ansikte:** ovala ögon med ögonlock och en liten mun som alltid syns, på skärmen. Statusfärg ligger som en ring i kanten av skärmen, aldrig som enda signal.
- **Byggs i tre lager:** skelett, skal, finish. Skelettet printas först så att mekaniken fungerar före formen.
- **Mått låses efter att kortet mätts** (leverans 3 dec).

Förhandsvisning av ansikten och silhuett: [utseende-forhandsvisning.html](utseende-forhandsvisning.html).

## B8 Mekanik, kablar och ström inför CAD (2026-12-02)

Genomgång av ritningen i [utseende-forhandsvisning.html](utseende-forhandsvisning.html) visade sex saker som löses bättre nu än efter första provutskriften:

- **Avtagbara poddlock och M3-axelskruv utifrån (ersatt av B11):** en hel 3D-printad gaffel i PLA går inte att böja isär för att klämma in huvudet. Poddarna får avtagbara ytterlock (eller delbar gaffel). Sedan B9 skjuts en tryckt axel in utifrån i stället för att hornets centrumskruv dras genom podden. Höger podd får en vanlig M3-skruv som sätts in utifrån genom lager eller glidhål i stället för en fast tapp på huvudet.
- **Vridservot vrids 90 grader i kroppen:** på MG90S sitter axeln förskjuten (ca 6 mm från ena änden, 17 mm från andra) plus kabelutgång på sidan. Långsidan går framåt-bakåt. Rättat i B9: med flänsar räcker inte den smala kroppen, den blir cirka 38 × 38 mm.
- **Kabelväg bredvid axeln:** vridservots axel är massiv, så kabelbunten dras bredvid axeln genom en bågformad slits i kragen. I huvudet leds kabeln ut nära lutaxeln (vid höger podd) och längs gaffelarmen för minsta möjliga böjning. Bunten är en färdig servoförlängningskabel (5 V, GND och vridservots signal), som är mjuk och inte har långa plastkontakter mitt i leden. Lutservot sitter bredvid kortet i huvudet och kopplas direkt till J9 utan att passera någon led. (Lutservots ström ersatt av B13.)
- **Pekskärm och balans (lagerringen ersatt av B12, vikten av B16):** lagerringen mellan krage och kropp får en styrkant (fläns) som tar upp sidobrytning när man trycker på skärmen. Sockeln görs högre (ca 14 till 16 mm) och förlängs något bakåt med extra vikt så roboten inte tippar bakåt. Huvudets lutaxel läggs nära tyngdpunkten (lutservot i bakhuvudet balanserar skärm och glas fram) för att minska surr och glapp från MG90S.
- **Servicelucka för flashning och 5 V-skydd (luckan ersatt av OTA i B9):** bakhuvudet får en liten lucka eller öppning för kortets egen USB-C och åtkomst till BOOT/RESET så firmware kan flashas utan att skruva isär huvudet. Koppla aldrig in datorns USB-C i huvudet samtidigt som väggadaptern matar 5 V i sockeln förrän schemat bekräftat skydd mot bakström (eller fysisk brytare/Schottky-diod sitter på plats). (Ersatt av B13: dator och vägg kopplas aldrig in samtidigt.)
- **Wago 221-klämmor i sockeln:** den beställda 170-håls kopplingsplattan används bara på labbänken. I sockeln byts den mot Wago 221-klämmor tillsammans med elektrolytkondensatorn: lägre bygghöjd, lödfritt och stadigare kontakt för servoströmmen så ESP32:n inte startar om.
- **Lödfritt (2026-12-02):** inget elektroniskt lödas. USB-C-uttaget har skruvplint (uttaget ersatt av B22: fast kabel). 5 V och GND fördelas i Wago 221-klämmor, där även kondensatorn och en eventuell diod kläms. Servokablar kapas, skalas och kläms i Wago. J9 nås med bygelkablar 1,27 till 2,54 mm, och servokontakterna trycks på hanänden. Wago 221 är gjord för ledare från cirka 0,2 mm², och servokablar är tunnare (cirka 26 AWG), så den skalade änden viks dubbelt innan den kläms. Lödkolven används bara för smältinsatserna.
- **Ljud och Wi-Fi i huvudet:** öppningar för mikrofon och högtalare placeras i huvudets skal där komponenterna sitter på 1.46-kortet, inte i de stillastående poddarna. Lämna några millimeter luft mellan lutservots metalldelar och kortets Wi-Fi-antenn, och pausa servorörelser i firmware under läget "Lyssnar".

## B9 Teknisk kontroll med riktiga mått (2026-12-02)

Källor: Waveshares måttritning för versionen med skyddsglas ([docs.waveshare.com](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.46)) och kortets schema ([GitHub](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46/blob/main/hardware/schematic/ESP32-S3-Touch-LCD-1.46-Schematic.pdf)). Waveshare har mätt för hand, så måtten bekräftas med skjutmått när kortet kommit.

**Kortet:**

- Glas Ø 44,77 mm, synlig skärm Ø 36,96 mm, djup 12,3 mm från glasets framsida till komponenterna på baksidan.
- Tre M2-hål. De två nedre sitter 23,54 mm isär. USB-C pekar nedåt. J9 har hanstift.
- Högtalare och mikrofon sitter på baksidan, antennen i överkanten.
- Med ring runt glaset blir huvudet cirka Ø 60 mm och kroppen cirka 37,5 mm bred (1,6 gånger).

**Ström:** J9 stift 1 sitter direkt på samma 5 V som USB-C (nätet USB_5V), utan diod. Sockelns 5 V matar servona direkt och kortet genom en Schottky-diod till J9 stift 1. Dioden kläms i Wago. Då kan datorn sitta i samtidigt utan att två 5 V-källor krockar. (Ersatt av B13: dioden sitter i huvudet och skyddar bara åt ett håll.)

**Ändringar:**

- **Lutservot sitter i mitten bakom kortet.** Ute vid sidoväggen kolliderar det med den runda bakdelen. Servot ligger med långsidan framåt-bakåt (ersatt av B20: långsidan nedåt), och axeln hamnar cirka 20 mm bakom glaset. En tryckt axel på cirka 15 mm går från hornet ut genom huvudets vägg till vänster podd och skruvas fast där. Hornet är enarmat och pekar bakåt, så att det går fritt från kortet. Det ger cirka 5 mm marginal mot bakskalet och behåller den runda formen. (Axelns utförande ersatt av B11.)
- **Kroppen blir cirka 38 × 38 mm.** MG90S är 32,2 mm med flänsar, och axeln sitter cirka 6 mm från ena änden. Servot ligger med långsidan framåt-bakåt, och axeln hamnar 5,5 mm bakom kroppens mitt, rakt under huvudet. Det syns inte framifrån, och kroppen får en liten mage. Det rättar B8.
- **Rumpan står på sockeln.** Kroppens undersida är plan och står direkt på sockelplattan, och benen ligger framför på plattan. Vikten går rakt ner i stället för genom benen som hävarmar. Kroppen printas då också på sin plana undersida.
- **Tippning (kompletterad av B16 och B19):** ett tryck på skärmen sker cirka 9 cm upp. Utan vikt välter roboten redan under 1 N. Cirka 250 g stål i sockeln, sockeln minst 5 cm bakom vridaxeln och gummifötter ger ungefär 2 N. Vikterna är uppskattade.
- **Gaffelns glapp:** huvudets nederkant sjunker cirka 1,5 mm vid 18 graders lutning. Halvringens insida ligger 4 mm från huvudet.
- **Hållkraft:** ett hårt tryck i skärmkanten ger ungefär en femtedel av vad MG90S klarar.

**Förenklingar för utskrift och montering:**

- **Ingen servicelucka.** Första flashningen görs på bänken, sedan uppdateras roboten via Wi-Fi (OTA). Huvudet tas bara isär om något går fel. Det ersätter serviceluckan i B8.
- **Inga stöd:** frontringen printas med framsidan ned, bakskalet med öppningen ned, gaffeln platt, kragen stående, kroppen i ett stycke stående (servot sänks ned ovanifrån), och sockeln upp och ned med lock under. Gaffel och krage blir två delar som skruvas ihop.
- **Få skruvtyper:** M2 överallt och en M3 på bärsidan. (Ersatt av B11: bara M2.)
- **Kortet** skruvas i sina tre M2-hål på piggar i frontringen. Bakskalet hålls med tre M2.
- **Huvudet har inget som sticker ut på sidorna.** Det sätts mellan gaffelarmarna, och den tryckta axeln och M3-skruven skjuts in utifrån. (M3-skruven ersatt av B11.)
- **Wago och kondensator även i huvudet,** eftersom lutservot sitter där. (Ersatt av B13: Wago ja, kondensator nej.)
- **Kabelrännor** i gaffeln och kragen ritas in från början.

**Ordning:** mät servona (2 dec), mät och väg kortet (3 dec), testbit för skrivarens tolerans när Dennis säger till, sedan skelettet i build123d.

## B10 Rörelse: skärmen gör en del av jobbet (2026-12-03)

Underlag för B10 till B18: [granskning-v1.md](granskning-v1.md).

- **Lägga huvudet på sned görs på skärmen,** ±12°. Skärmen är rund, så ett roterat ansikte ser ut som ett lutat huvud. Ingen tredje axel behövs.
- **Blicken leder.** Ögonen rör sig direkt, huvudet startar 150 till 250 ms senare och tar cirka 60 % av vinkeln. Då räcker små och långsamma servorörelser.
- **Omfång:** vrid ±40°. Lut -5° till +18°, där 0° är lodrät skärm. Viloläget är +10°, eftersom Lo står under ögonhöjd. Gränsen uppåt höjs till +25° om CAD visar att det går fritt.
- **Fart:** vrid högst 60° per sekund, lut högst 40°. Inte långsammare än cirka 10° per sekund, eftersom servot då rör sig i synliga steg. Mindre rörelser görs på skärmen.

## B11 Lutaxeln: hålig axel, M2-tapp, inga poddlock (2026-12-03)

Ersätter lutaxelns utförande i B7, B8 och B9. Lutservots plats i mitten av huvudet står kvar.

- **Hålig tryckt axel i vänster podd.** Ett kapat horn pressas in i axelns inre ände. Axeln skjuts in utifrån tills hornet glider på servoaxeln, och centrumskruven dras utifrån genom axeln. I B9 skulle axeln träffa hornet inne i ett stängt huvud, och det går inte att montera.
- **Axeln printas liggande,** så att lagren går längs axeln.
- **Hålet i huvudets vägg är lagret.** Servot ger bara vridkraft.
- **M2-skruv som tapp i höger podd.** Insatsen sitter i podden och skruvens spets går in i ett hål i huvudet. En skruv som sitter i huvudet vrids varje gång huvudet lutar och gängar ur sig. M3-skruven och lagret utgår, och alla skruvar är M2.
- **Poddlocken utgår.** Hålen kan täckas med en plugg.
- **Reserv:** går axeln inte att få glappfri delas huvudets skal i lutaxelns plan.
- Bekräftas när skelettet ritas och i etapp 4.

## B12 Vridleden: servoaxeln bär, ringen styr (2026-12-03)

Ersätter lagerringen i B7 och B8.

- **Vikten vilar på vridservots axel,** cirka 1 N. Två delar kan inte bära samma vikt samtidigt, och vilken som bär skulle annars avgöras av utskriftens tolerans.
- **Ringen blir en styrring** med cirka 0,3 mm spel uppåt och nedåt och 0,2 mm åt sidorna. Den tar bara sidotryck, till exempel ett finger på skärmen. Plast som glider mot plast under last ger ryckiga långsamma rörelser.
- **Inga mekaniska stopp.** Servot kan bara vrida ett halvt varv. Skydden är gränser i mjukvaran (±45°) och en kabelslinga som räcker till ±90°.

## B13 Ström och kablar: ett kopplingsschema (2026-12-03)

Ersätter strömvägen i B8 och B9. Schemat står i [granskning-v1.md](granskning-v1.md), fråga 6. Kontrollerat mot Waveshares schema 2026-12-03.

- **Dioden sitter i huvudet,** mellan huvudets 5 V och J9 stift 1. Då räcker tre ledare genom lederna, och lutservot får 5 V före dioden. (Ersatt av B21: dioden i sockeln, två kablar.)
- **Dator och vägg kopplas aldrig in samtidigt.** USB-C-kontakten och J9 stift 1 sitter på samma ledning. Dioden hindrar datorn från att driva servona, men den hindrar inte väggen från att mata datorns port.
- **J9 stift 2 är batteriledningen.** 5 V där kan skada kortet. Stift 1 bekräftas mot kortet innan något kopplas.
- **En kondensator, i sockeln.** Den i huvudet utgår. Kabeln upp tappar under 0,1 V.
- **Fem Wago 221:** två 5-poliga i sockeln, två 3-poliga och en 2-polig i huvudet. (Ersatt av B21: fyra klämmor, en i huvudet.)
- **Förlängningskabelns orange ledare klipps inte.** Vridservot sätts i kabelns hanände i sockeln, och båda servona behåller sina kontakter. De går att byta utan att klippa. (Gäller kabel A i B21.)
- **Pinnar:** vridservot på GPIO12 (J9 stift 18), lutservot på GPIO13 (J9 stift 20).
- **Diod med ben:** 1N5819 eller 1N5822. SS34 är ytmonterad och går inte att klämma.
- **Dragavlastning** med tryckta klämmor på båda sidor om varje led.
- Kopplingen provas på bordet i etapp 3 innan den byggs in.

## B14 Tyst i vila (2026-12-03)

- **Servona släpps när Lo står still:** ingen puls, inget surr, ingen värme. Gäller om bänkprovet i etapp 1 visar att kugghjulens friktion håller huvudet.
- **Huvudet balanseras med delarnas placering,** inte med motvikter. Wago-klämmorna läggs lågt och bakom lutaxeln. Mer vikt i huvudet gör tippningen värre. (Ändrat av B20 och B21: bara en liten klämma finns kvar i huvudet. Kontakter och kabelöverskott läggs bakom axeln.)
- **Innan pulsen kommer tillbaka** läses huvudets lutning från rörelsesensorn, så att första pulsen hamnar där huvudet står.
- **Vid beröring** kopplas servona in och håller emot.
- Misslyckas bänkprovet hålls servona i stället.

## B15 Rörelsesensorn används (2026-12-03)

Sensorn (QMI8658C) sitter på kortet i huvudet. Den används för knuff, lyft, vält, start utan ryck och för att upptäcka att ett horn har hoppat en kugg. Den reglerar inte servona, och den kan inte mäta vridning. Knuff och lyft läses bara när servona står still, eftersom huvudets egna rörelser annars ser ut som knuffar.

## B16 Pekskärm och tippning (2026-12-03)

Kompletterar tippningen i B9.

- **Lo reagerar på lätt beröring,** när fingret landar. Inga knappar på skärmen som inbjuder till hårda tryck.
- **Stålet läggs i sockelns främre halva,** under benen, och plattan går cirka 6 cm bakom vridaxeln. Roboten tippar runt bakkanten, så vikten gör mest nytta långt fram. Uppskattat tål den då cirka 3 N i stället för 2 N, med samma 250 g. (Sockelns mått och viktfacket: B19.)
- Provas med snöre och muttrar i etapp 4. Målet är minst 250 g.

## B17 Lo v1 och bygget i sex etapper (2026-12-03)

- **v1 har ingen röst, kamera eller rörliga armar.** Skalet får öppningar för mikrofon och högtalare.
- **Färdig** betyder checklistan i [fardig-v1.md](fardig-v1.md).
- **Sex etapper:** kortet och testbiten, ansiktet, ström och servon på bordet, skelett som vrider, lutningen in, skal och en arbetsdag.
- **Lutningen kopplas in i etapp 5.** Lutservot sitter på plats från etapp 4 men är låst med en M2-skruv genom gaffeln (transportlås) och inte inkopplat. Inget byggs om när det kopplas in.

## B18 Firmwarens struktur (2026-12-03)

Planen står i [granskning-v1.md](granskning-v1.md), del 5. Dennis sa ja till den 2026-12-03. Koden skrivs från etapp 2.

- Sju moduler: `servo`, `ansikte`, `rorelse`, `sinnen`, `lagen`, `skydd`, `nat`.
- Mittlägen sparas per servo i mikrosekunder och mäts om när hornen monteras i roboten.
- Start utan ryck, släppta servon i vila, fyra synliga lägen.
- Vakthund, räknare för omstarter, säkert läge utan servon, stopp vid vält.
- OTA med väg tillbaka till den förra versionen.

## B19 Sockeln: 76 × 104 × 16 mm med viktfack (2026-12-03)

Kompletterar B16 och bestämmer sockelns yta, som inte stod någonstans. Underlag: tillägget i [granskning-v1.md](granskning-v1.md).

- **Yttermått 76 × 104 × 16 mm.** Framkanten ligger 40 mm framför vridaxeln och bakkanten 64 mm bakom. Höjden är den övre gränsen i B8.
- **Viktfack fram:** de främre 58 mm av hålrummet, cirka 71 × 58 × 11,5 mm, alltså cirka 45 cm³ när kabelrännan är borträknad. En vägg skiljer det från kopplingsfacket bak.
- **Facket är dimensionerat för det sämsta stålet.** 250 g massivt stål är 32 cm³ och fyller 70 % av facket. Brickor i staplar ger cirka 230 g och lösa muttrar cirka 180 g (uppskattat, vägs i etapp 1).
- **Uppskattad tippgräns:** cirka 3,2 N med 250 g, 3,0 N med 230 g och 2,6 N med 180 g. Kravet i checklistan är 250 g i snöret, alltså 2,45 N.
- **Ryms mindre än cirka 180 g** köps en bit plattjärn. 50 × 10 mm, 65 mm långt, väger cirka 255 g och passar facket.
- **Löst stål packas i en påse** som locket trycker fast, så att det inte skramlar. Inget limmas.
- **Kopplingsfacket bak** är cirka 71 × 39 × 11,5 mm: två 5-poliga och en 2-polig Wago, dioden, kondensatorn (högst Ø 10 mm, liggande) och USB-C-uttaget (ersatt av B22: strömkabeln och dess klämma).
- Måtten bekräftas när Wago-klämmorna är mätta. Tippgränsen provas i etapp 4.

## B20 Lutservot vänds ett kvarts varv (2026-12-03)

Ersätter servots riktning i B9. Platsen i mitten bakom kortet och axeln 20 mm bakom glaset står kvar.

- **Långsidan pekar nedåt,** inte bakåt. Servot vrids ett kvarts varv runt sin egen axel. Den smala sidan (12,1 mm) vänds mot kortet.
- **Servots framsida hamnar 13,95 mm bakom glaset.** Kortet är 12,3 mm djupt, så det blir 1,65 mm luft över hela ytan. Med långsidan bakåt stack den främre flänsen in till 9,0 mm.
- **Ingen fläns kapas och huvudet växer inte.** Huvudet är ett klot runt lutaxeln, så servot går lika fritt mot skalet nedåt som bakåt: cirka 3 mm vid husets hörn.
- **Nedåt och inte uppåt,** eftersom motorn då hamnar längst från antennen i kortets överkant, och servots tyngd hamnar under axeln.
- **Bakhuvudet blir fritt** bakom servot. Där läggs kontakterna och kabelöverskottet.
- **Balansen blir något sämre:** servot ligger inte längre bakom axeln. Uppskattat cirka 240 gram-millimeter framåt i stället för 175. Bänkprovet i etapp 1 ska därför visa minst 90 g i hornets yttersta hål i stället för 60 g (B14).
- **Räcker inte 1,65 mm** flyttas axeln bakåt. Varje millimeter gör huvudet cirka 1,3 mm större i diameter.
- Bekräftas i etapp 1: kortets djup där servot hamnar, var J9 och högtalarkontakten sitter, och var kabeln lämnar servot.

## B21 Två kablar genom lederna, en klämma i huvudet (2026-12-03)

Ersätter delar av B13: diodens plats, antalet ledare genom lederna och klämmorna i huvudet. Regeln om dator och vägg, varningen för J9 stift 2, kondensatorn, pinnarna och diodtypen i B13 gäller som förut. Nytt schema står i tillägget i [granskning-v1.md](granskning-v1.md).

- **Två servoförlängningskablar går genom lederna.** Kabel A matar kortet: 5 V efter dioden, GND och vridservots signal. Kabel B matar lutservot: rå 5 V och GND.
- **Dioden flyttas till sockeln,** mellan S1 och en 2-polig klämma (S3) som matar kabel A. Den skyddar på samma sätt som förut: med bara datorn inkopplad är båda servona strömlösa.
- **Huvudet har en enda klämma,** en 2-polig för lutservots signal. Tre klämmor (B13) gick inte in med plats för ledarna. Lutservot sitter i en riktig kontakt i kabel B.
- **Sockeln har tre klämmor:** två 5-poliga (S1 och S2, alla poler används) och en 2-polig (S3). Totalt fyra i stället för fem.
- **Lutservots ström delar inte längre kabel med kortet.** Kortets matning sjunker mindre när lutservot startar.
- **Kostnaden:** fem ledare i stället för tre genom lederna. Kablarna ligger platt mot varandra i samma slits (8 × 3,5 mm räcker). Styvheten provas i etapp 4 och 5.
- **Reserv om två kablar blir för styvt:** en kabel som i B13, lutservots GND till J9 stift 4, och en 3-polig och en 2-polig klämma i huvudet.
- **Inköp:** tre förlängningskablar i stället för två, så att en finns i reserv.

## B22 Fast strömkabel i stället för USB-C-uttag (2026-12-03)

Dennis valde det 2026-12-03. Ersätter USB-C-uttaget med skruvplint i B8 och B19.

- **En avklippt USB-A-kabel går in bak i sockeln** och kläms direkt i S1 (5 V) och S2 (GND). Uttaget köps inte.
- **Laddaren måste ha USB-A-port.** En avklippt USB-C-kabel i en USB-C-laddare ger ingen ström, eftersom laddaren väntar på ett motstånd som satt på uttaget.
- **Polariteten mäts med multimeter innan något kläms:** 5 V mellan ledarna, och den som är plus går till S1. Röd och svart är vanligt men inte garanterat. Felvänd matning kan förstöra servon, kort och kondensator.
- **Dataledarna och skärmflätan används inte.** De klipps olika långa och tejpas, så att de inte kan nå varandra eller klämmorna.
- **Dragavlastning:** en tryckt klämma med M2-skruv innanför bakväggen. Ett ryck i kabeln ska inte nå Wago-klämmorna.
- **Kabeln är högst 1 m och tjock,** som förut.
- **Byte:** locket av, klämman loss, ny kabel i S1 och S2.
- Det ger färre delar och en kontakt mindre som kan glappa. Kabeln sitter i gengäld alltid fast i roboten.
- Beställningen blir fyra rader.

## Öppna beslut

- Bekräfta stift 1 på J9 mot märkningen på kortet, helst med multimeter. Stift 2 bredvid är batteriledningen (B13).
- Mät servona med skjutmått: kropp, flänsar, var axeln sitter och hornen (2 dec).
- Kontrollera om högtalaren följer med i paketet och mät exakt placering av mikrofon, högtalare och Wi-Fi-antenn på kortet.
- Bekräfta Waveshares mått med skjutmått (glas 44,77 mm, djup 12,3 mm, hålbilden) och att lutservot ryms i mitten bakom kortet med luft till antennen.
- Väg kortet och en provprintad skalhalva för att bekräfta att MG90S klarar huvudets vikt och att tyngdpunkten hamnar nära lutaxeln.
- Lås kroppens mått (cirka 38 × 38 mm) och poddarnas storlek (för den håliga axeln och M2-tappen, B11) när servon och kort är uppmätta.
- Prova testbiten (`hardware/skal/testbit_v2.stl`): servofack, M2-hål, insatshål och glasets fördjupning. Välj håldiametrar efter resultatet.
- Servoskruvarna får gå direkt i plasten: hålen sitter 27,0 mm isär och en insats får inte plats mellan hålet och facket (mindre än 0,5 mm vägg). Bekräftat 2026-12-03: servots medföljande spetsiga skruvar passar perfekt i 1,7 mm.
- Kabelskåran i testbit v1 överlappade höger servoskruvhål och är borttagen i v2. Ny skåra ritas när kabeluttaget är mätt.
- Väg den hopsatta roboten och prova tippning med snöre och muttrar (B16).
- Bänkprov: vad håller hornet utan puls? Avgör om servona släpps i vila (B14).
- Mät servots centrumskruv och hornets hål. Avgör hålet i den håliga axeln (B11).
- Kontrollera i CAD att lutningen kan gå till +25° (B10).
- Väg stålet som finns hemma och se hur mycket som ryms i viktfacket, 70 × 55 mm och högst 11 mm högt. Under cirka 180 g köps plattjärn (B19).
- Mät kortets baksida där lutservot hamnar, och var J9, högtalarkontakten och antennen sitter. Avgör om 1,65 mm luft räcker (B20).
- Mät var kabeln lämnar servohuset. Avgör kabelskåran och hur servot fästs med långsidan nedåt (B20). Mätt 2026-12-03: kortsidan närmast axeln, 2 mm över botten. Skåran och infästningen ritas härnäst.
- Prova i etapp 3 att kopplingen i B21 håller, och i etapp 4 och 5 att två kablar genom lederna är mjuka nog. Annars gäller reserven i B21.
- Bekräfta sockelns mått när Wago-klämmorna är mätta (B19).
- Mät strömkabelns ytterdiameter och polaritet. Avgör hålet i bakväggen och klämman (B22).

## Förslag

### F1 Röst via pve2 och Ollama (2026-12-01)

Roboten lyssnar med mikrofonen på 1.46-kortet och skickar ljudet över Wi-Fi till pve2. Där blir tal till text med KB-Whisper, Ollama skriver svaret och Piper gör om det till tal. Svaret spelas i robotens högtalare medan munnen rör sig på skärmen.

Två vägar:

- Home Assistant Assist med roboten som röstsatellit. Minst eget bygge och kan styra huset. Osäkert om ESPHome kan driva 1.46-kortets skärm.
- Egen firmware och en liten tjänst på pve2. Full kontroll över ansikte och rörelser, men mer att bygga.

Tas efter att ansiktet och servona fungerar.

### F2 Nå pve2 från kontoret via Tailscale Funnel (2026-12-01)

ESP32 kan inte köra Tailscale själv. Hemma behövs det inte. På kontoret kan röst-tjänsten på pve2 nås via Tailscale Funnel på en publik HTTPS-adress. Tjänsten måste då kräva en nyckel, som ligger i den gitignorerade filen på roboten och i Bitwarden.

Blir aktuellt när roboten ska följa med till kontoret, kanske i en senare version med ankkropp och ben.
