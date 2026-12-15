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

- **Silhuett C (ersatte A samma dag):** runt huvud med tjock ring runt skärmen, två sidopoddar, en krage med en halvring (gaffel) som bär huvudet via poddarna, knubbig sittande kropp med stubbiga armar och ben på fyrkantig sockel. Inspirerad av en 3D-printad robot som inte kan röra på huvudet. Lo ska kunna vrida och luta. (Armar, ben och den tjocka ringen ersatta av B23. Sockeln ersatt av B25.)
- **Bakhuvudet är rundat och djupt, inte platt.** Skärmen är plan fram, men skalet bakom bågar ut. Valt: rund, nästan ett halvt klot bakom skärmen. Det ger plats åt kablar, högtalare och servon, men flyttar tyngdpunkten bakåt.
- **Rörelse, två servon:** vridservot sitter upprätt i kroppen och vrider kragen. Kragen bär en gaffel (halvring) runt huvudets undersida som slutar i sidopoddarna. Huvudet hänger mellan poddarna, och lutaxeln går genom dem. Lutservot ligger i bakhuvudet, och via en tryckt axel fäster det i gaffelns vänstra pod (se B9). Höger pod har ett lager. Kroppen rymmer bara ett servo, därför sitter det andra i huvudet. (Lutaxelns utförande ersatt av B11.)
- **Lagerring** mellan kropp och krage bär huvudets vikt, så att vridservots axel slipper. Kabelbunten går genom gaffeln med en slack slinga. (Ersatt av B12: servoaxeln bär vikten, ringen tar sidotryck.)
- Ritningar: [utseende-forhandsvisning.html](utseende-forhandsvisning.html), avsnittet Hopbyggnad.
- **Huvudet är större än kroppen:** skivan är 1,6 gånger kroppens bredd (valt 2026-12-01 i skissen).
- **Skalet:** grå PLA, matt, släta ytor. Armar och ben är formade i kroppen och rör sig inte. Rörliga armar tidigast i version 2. Inga öron, tassar eller svans. (Ersatt av B23 och B24: slutfärg ur DR10, lagerlinjerna får synas, armar och ben utgår och öron är tillåtna igen. Matt står kvar.)
- **Delas per del:** ring, poddar, krage, kropp och sockel blir egna delar. Då kan färg läggas till senare utan att något ritas om. (Färgen per del är vald i B24. Poddarna: B28.)
- **Ansikte:** ovala ögon med ögonlock och en liten mun som alltid syns, på skärmen. Statusfärg ligger som en ring i kanten av skärmen, aldrig som enda signal. (Munnen ändrad av B30: den syns bara när Lo pratar.)
- **Byggs i tre lager:** skelett, skal, finish. Skelettet printas först så att mekaniken fungerar före formen. (Ändrat av B24: delarna printas i slutform och slutfärg från början.)
- **Mått låses efter att kortet mätts** (leverans 3 dec).

Förhandsvisning av ansikten och silhuett: [utseende-forhandsvisning.html](utseende-forhandsvisning.html).

## B8 Mekanik, kablar och ström inför CAD (2026-12-02)

Genomgång av ritningen i [utseende-forhandsvisning.html](utseende-forhandsvisning.html) visade sex saker som löses bättre nu än efter första provutskriften:

- **Avtagbara poddlock och M3-axelskruv utifrån (ersatt av B11):** en hel 3D-printad gaffel i PLA går inte att böja isär för att klämma in huvudet. Poddarna får avtagbara ytterlock (eller delbar gaffel). Sedan B9 skjuts en tryckt axel in utifrån i stället för att hornets centrumskruv dras genom podden. Höger podd får en vanlig M3-skruv som sätts in utifrån genom lager eller glidhål i stället för en fast tapp på huvudet.
- **Vridservot vrids 90 grader i kroppen:** på MG90S sitter axeln förskjuten (ca 6 mm från ena änden, 17 mm från andra) plus kabelutgång på sidan. Långsidan går framåt-bakåt. Rättat i B9: med flänsar räcker inte den smala kroppen, den blir cirka 38 × 38 mm.
- **Kabelväg bredvid axeln:** vridservots axel är massiv, så kabelbunten dras bredvid axeln genom en bågformad slits i kragen. I huvudet leds kabeln ut nära lutaxeln (vid höger podd) och längs gaffelarmen för minsta möjliga böjning. Bunten är en färdig servoförlängningskabel (5 V, GND och vridservots signal), som är mjuk och inte har långa plastkontakter mitt i leden. Lutservot sitter bredvid kortet i huvudet och kopplas direkt till J9 utan att passera någon led. (Lutservots ström ersatt av B13.)
- **Pekskärm och balans (lagerringen ersatt av B12, vikten av B16):** lagerringen mellan krage och kropp får en styrkant (fläns) som tar upp sidobrytning när man trycker på skärmen. Sockeln görs högre (ca 14 till 16 mm) och förlängs något bakåt med extra vikt så roboten inte tippar bakåt. Huvudets lutaxel läggs nära tyngdpunkten (lutservot i bakhuvudet balanserar skärm och glas fram) för att minska surr och glapp från MG90S. (Sockelns höjd ersatt av B25: 9 mm.)
- **Servicelucka för flashning och 5 V-skydd (luckan ersatt av OTA i B9):** bakhuvudet får en liten lucka eller öppning för kortets egen USB-C och åtkomst till BOOT/RESET så firmware kan flashas utan att skruva isär huvudet. Koppla aldrig in datorns USB-C i huvudet samtidigt som väggadaptern matar 5 V i sockeln förrän schemat bekräftat skydd mot bakström (eller fysisk brytare/Schottky-diod sitter på plats). (Ersatt av B13: dator och vägg kopplas aldrig in samtidigt.)
- **Wago 221-klämmor i sockeln:** den beställda 170-håls kopplingsplattan används bara på labbänken. I sockeln byts den mot Wago 221-klämmor tillsammans med elektrolytkondensatorn: lägre bygghöjd, lödfritt och stadigare kontakt för servoströmmen så ESP32:n inte startar om. (Ersatt av B26: lödda skarvar i kroppen.)
- **Lödfritt (2026-12-02):** inget elektroniskt lödas. USB-C-uttaget har skruvplint (uttaget ersatt av B22: fast kabel). 5 V och GND fördelas i Wago 221-klämmor, där även kondensatorn och en eventuell diod kläms. Servokablar kapas, skalas och kläms i Wago. J9 nås med bygelkablar 1,27 till 2,54 mm, och servokontakterna trycks på hanänden. Wago 221 är gjord för ledare från cirka 0,2 mm², och servokablar är tunnare (cirka 26 AWG), så den skalade änden viks dubbelt innan den kläms. Lödkolven används bara för smältinsatserna. (Ersatt av B26: skarvarna löds.)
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
- **Kroppen blir cirka 38 × 38 mm.** MG90S är 32,2 mm med flänsar, och axeln sitter cirka 6 mm från ena änden. Servot ligger med långsidan framåt-bakåt, och axeln hamnar 5,5 mm bakom kroppens mitt, rakt under huvudet. Det syns inte framifrån, och kroppen får en liten mage. Det rättar B8. (Formen ersatt av B23: 38 × 43,5 mm med rak mage och rund rygg.)
- **Rumpan står på sockeln.** Kroppens undersida är plan och står direkt på sockelplattan, och benen ligger framför på plattan. Vikten går rakt ner i stället för genom benen som hävarmar. Kroppen printas då också på sin plana undersida. (Benen utgår, B23.)
- **Tippning (kompletterad av B16 och B19, måtten ersatta av B25):** ett tryck på skärmen sker cirka 9 cm upp. Utan vikt välter roboten redan under 1 N. Cirka 250 g stål i sockeln, sockeln minst 5 cm bakom vridaxeln och gummifötter ger ungefär 2 N. Vikterna är uppskattade.
- **Gaffelns glapp:** huvudets nederkant sjunker cirka 1,5 mm vid 18 graders lutning. Halvringens insida ligger 4 mm från huvudet.
- **Hållkraft:** ett hårt tryck i skärmkanten ger ungefär en femtedel av vad MG90S klarar.

**Förenklingar för utskrift och montering:**

- **Ingen servicelucka.** Första flashningen görs på bänken, sedan uppdateras roboten via Wi-Fi (OTA). Huvudet tas bara isär om något går fel. Det ersätter serviceluckan i B8.
- **Inga stöd:** frontringen printas med framsidan ned, bakskalet med öppningen ned, gaffeln platt, kragen stående, kroppen i ett stycke stående (servot sänks ned ovanifrån), och sockeln upp och ned med lock under. Gaffel och krage blir två delar som skruvas ihop. (Poddarna blir också egna delar, B28.)
- **Få skruvtyper:** M2 överallt och en M3 på bärsidan. (Ersatt av B11: bara M2.)
- **Kortet** skruvas i sina tre M2-hål på piggar i frontringen. Bakskalet hålls med tre M2. (Kortets fäste ersatt av B29: kortet skruvas bakifrån.)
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
- **Poddlocken utgår.** Hålen kan täckas med en plugg. (Pluggen är ett infällt lock, B28.)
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
- **En kondensator, i sockeln.** Den i huvudet utgår. Kabeln upp tappar under 0,1 V. (Platsen ersatt av B26: i kroppen.)
- **Fem Wago 221:** två 5-poliga i sockeln, två 3-poliga och en 2-polig i huvudet. (Ersatt av B21: fyra klämmor, en i huvudet.) (Klämmorna ersatta av B26.)
- **Förlängningskabelns orange ledare klipps inte.** Vridservot sätts i kabelns hanände i sockeln, och båda servona behåller sina kontakter. De går att byta utan att klippa. (Gäller kabel A i B21.)
- **Pinnar:** vridservot på GPIO12 (J9 stift 18), lutservot på GPIO13 (J9 stift 20).
- **Diod med ben:** 1N5819 eller 1N5822. SS34 är ytmonterad och går inte att klämma.
- **Dragavlastning** med tryckta klämmor på båda sidor om varje led.
- Kopplingen provas på bordet i etapp 3 innan den byggs in.

## B14 Tyst i vila (2026-12-03)

- **Servona släpps när Lo står still:** ingen puls, inget surr, ingen värme. Gäller om bänkprovet i etapp 1 visar att kugghjulens friktion håller huvudet.
- **Huvudet balanseras med delarnas placering,** inte med motvikter. Wago-klämmorna läggs lågt och bakom lutaxeln. Mer vikt i huvudet gör tippningen värre. (Ändrat av B20 och B21: bara en liten klämma finns kvar i huvudet. Kontakter och kabelöverskott läggs bakom axeln.) (B26: klämman är en lödd skarv. B29: högtalaren läggs också bakom axeln.)
- **Innan pulsen kommer tillbaka** läses huvudets lutning från rörelsesensorn, så att första pulsen hamnar där huvudet står.
- **Vid beröring** kopplas servona in och håller emot.
- Misslyckas bänkprovet hålls servona i stället.

## B15 Rörelsesensorn används (2026-12-03)

Sensorn (QMI8658C) sitter på kortet i huvudet. Den används för knuff, lyft, vält, start utan ryck och för att upptäcka att ett horn har hoppat en kugg. Den reglerar inte servona, och den kan inte mäta vridning. Knuff och lyft läses bara när servona står still, eftersom huvudets egna rörelser annars ser ut som knuffar.

## B16 Pekskärm och tippning (2026-12-03)

Kompletterar tippningen i B9.

- **Lo reagerar på lätt beröring,** när fingret landar. Inga knappar på skärmen som inbjuder till hårda tryck.
- **Stålet läggs i sockelns främre halva,** under benen, och plattan går cirka 6 cm bakom vridaxeln. Roboten tippar runt bakkanten, så vikten gör mest nytta långt fram. Uppskattat tål den då cirka 3 N i stället för 2 N, med samma 250 g. (Sockelns mått och viktfacket: B19.) (Ersatt av B25: tre stålbitar i en tunn platta som går 64 mm bakom vridaxeln.)
- Provas med snöre och muttrar i etapp 4. Målet är minst 250 g.

## B17 Lo v1 och bygget i sex etapper (2026-12-03)

- **v1 har ingen röst, kamera eller rörliga armar.** Skalet får öppningar för mikrofon och högtalare.
- **Färdig** betyder checklistan i [fardig-v1.md](fardig-v1.md).
- **Sex etapper:** kortet och testbiten, ansiktet, ström och servon på bordet, skelett som vrider, lutningen in, skal och en arbetsdag. (B24: delarna printas i slutform och slutfärg redan i etapp 4.)
- **Lutningen kopplas in i etapp 5.** Lutservot sitter på plats från etapp 4 men är låst med en M2-skruv genom gaffeln (transportlås) och inte inkopplat. Inget byggs om när det kopplas in. (Låsets knopp: B23.)

## B18 Firmwarens struktur (2026-12-03)

Planen står i [granskning-v1.md](granskning-v1.md), del 5. Dennis sa ja till den 2026-12-03. Koden skrivs från etapp 2.

- Sju moduler: `servo`, `ansikte`, `rorelse`, `sinnen`, `lagen`, `skydd`, `nat`. (B31: `ansikte` ritar med egen kod, inte LVGL.)
- Mittlägen sparas per servo i mikrosekunder och mäts om när hornen monteras i roboten.
- Start utan ryck, släppta servon i vila, fyra synliga lägen.
- Vakthund, räknare för omstarter, säkert läge utan servon, stopp vid vält.
- OTA med väg tillbaka till den förra versionen.

## B19 Sockeln: 76 × 104 × 16 mm med viktfack (2026-12-03, ersatt av B25 och B26)

Ersatt samma dag: mått, vikt och tippgräns av B25, kopplingsfacket av B26. Texten står kvar som den skrevs.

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
- **Bakhuvudet blir fritt** bakom servot. Där läggs kontakterna och kabelöverskottet. (B29: även högtalaren.)
- **Balansen blir något sämre:** servot ligger inte längre bakom axeln. Uppskattat cirka 240 gram-millimeter framåt i stället för 175. Bänkprovet i etapp 1 ska därför visa minst 90 g i hornets yttersta hål i stället för 60 g (B14).
- **Räcker inte 1,65 mm** flyttas axeln bakåt. Varje millimeter gör huvudet cirka 1,3 mm större i diameter.
- Bekräftas i etapp 1: kortets djup där servot hamnar, var J9 och högtalarkontakten sitter, och var kabeln lämnar servot. (Mätt 2026-12-03: högsta punkten bakom mitten är 11 mm, så luften blir cirka 2,9 mm. J9 och högtalaren: se B29.)

## B21 Två kablar genom lederna, en klämma i huvudet (2026-12-03)

Ersätter delar av B13: diodens plats, antalet ledare genom lederna och klämmorna i huvudet. Regeln om dator och vägg, varningen för J9 stift 2, kondensatorn, pinnarna och diodtypen i B13 gäller som förut. Nytt schema står i tillägget i [granskning-v1.md](granskning-v1.md).

- **Två servoförlängningskablar går genom lederna.** Kabel A matar kortet: 5 V efter dioden, GND och vridservots signal. Kabel B matar lutservot: rå 5 V och GND.
- **Dioden flyttas till sockeln,** mellan S1 och en 2-polig klämma (S3) som matar kabel A. Den skyddar på samma sätt som förut: med bara datorn inkopplad är båda servona strömlösa. (Platsen ersatt av B26: i kroppen, lödd.)
- **Huvudet har en enda klämma,** en 2-polig för lutservots signal. Tre klämmor (B13) gick inte in med plats för ledarna. Lutservot sitter i en riktig kontakt i kabel B. (Klämman ersatt av B26: lödd skarv.)
- **Sockeln har tre klämmor:** två 5-poliga (S1 och S2, alla poler används) och en 2-polig (S3). Totalt fyra i stället för fem. (Ersatt av B26: tre lödda skarvar i kroppen.)
- **Lutservots ström delar inte längre kabel med kortet.** Kortets matning sjunker mindre när lutservot startar.
- **Kostnaden:** fem ledare i stället för tre genom lederna. Kablarna ligger platt mot varandra i samma slits (8 × 3,5 mm räcker). Styvheten provas i etapp 4 och 5.
- **Reserv om två kablar blir för styvt:** en kabel som i B13, lutservots GND till J9 stift 4, och en 3-polig och en 2-polig klämma i huvudet.
- **Inköp:** tre förlängningskablar i stället för två, så att en finns i reserv.

## B22 Fast strömkabel i stället för USB-C-uttag (2026-12-03)

Dennis valde det 2026-12-03. Ersätter USB-C-uttaget med skruvplint i B8 och B19.

- **En avklippt USB-A-kabel går in bak i sockeln** och kläms direkt i S1 (5 V) och S2 (GND). Uttaget köps inte. (Ersatt av B26 och B27: kabeln går in på Los högra sida och löds.)
- **Laddaren måste ha USB-A-port.** En avklippt USB-C-kabel i en USB-C-laddare ger ingen ström, eftersom laddaren väntar på ett motstånd som satt på uttaget.
- **Polariteten mäts med multimeter innan något kläms:** 5 V mellan ledarna, och den som är plus går till S1. Röd och svart är vanligt men inte garanterat. Felvänd matning kan förstöra servon, kort och kondensator.
- **Dataledarna och skärmflätan används inte.** De klipps olika långa och tejpas, så att de inte kan nå varandra eller klämmorna.
- **Dragavlastning:** en tryckt klämma med M2-skruv innanför bakväggen. Ett ryck i kabeln ska inte nå Wago-klämmorna. (Ersatt av B27.)
- **Kabeln är högst 1 m och tjock,** som förut.
- **Byte:** locket av, klämman loss, ny kabel i S1 och S2. (Ersatt av B26: bytet kräver lödkolv.)
- Det ger färre delar och en kontakt mindre som kan glappa. Kabeln sitter i gengäld alltid fast i roboten.
- Beställningen blir fyra rader. (Ändrat av B24 till B26, se [bom.md](bom.md).)

## B23 Formen: riktning A, Bygel (2026-12-03)

Dennis valde riktningen 2026-12-03, bland tre. Ersätter silhuettens detaljer och skalets utförande i B7. Skisser: [formskisser.html](formskisser.html). Varje del beskrivs i [formgivning.md](formgivning.md).

- **Idén:** ett ljust klot i en mörk bygel. Det som rör sig är mörkt, det som bärs och det som står still är ljust. Kanterna är fasade, eftersom skrivaren gör en fas ren och en rundning till trappsteg.
- **Armar och ben utgår.** Bygeln är det som håller huvudet. Kroppen blir 38 mm bred, 43,5 mm djup och 28 mm hög, med rak mage och rund rygg kring vridaxeln. (Kroppens form ersatt av B36: ett ägg.)
- **Huvudet är ett klot,** Ø 62 mm, runt lutaxeln. Fram sitter en plan ring, Ø 50 och 3,5 mm bred, med en läpp på 0,8 mm över glasets kant. Öppningen är Ø 43, så 3 mm av glasets svarta kant syns som kanten på en urtavla.
- **Bygeln är ett plant band,** 6 × 12 mm, och poddarna är runda nav (B28).
- **Öron är tillåtna igen** (Dennis 2026-12-03). De förbjöds för att Lo inte skulle bli ett lodjur. Poddarna förblir ändå runda nav.
- **Skruvarna visas:** tre M2 i en triangel på bakhuvudet. Framifrån syns ingen. (Ersatt av B38: tre M2 från sidan, strax bakom skarven.)
- **Baksidan har ett nackgaller,** Ø 22 med 19 hål, där utskriften annars blir som grövst.
- **Signalfärgen** sitter bara på transportlåsets knopp (B17), Ø 5 mm.
- **Lagerlinjerna får synas** och ska följa formen. "Släta ytor" i B7 gäller inte längre. Inget efterarbete krävs.
- **Inget namn syns** på Lo.
- **Höjd 125,5 mm,** bredd cirka 90 mm över poddarna. (Ändras av B36.)
- **Valt bort:** riktning B (Sten) och C (Visir), glas i liv, mörk palett, höga poddar och riktiga öron. Skälen står i [formgivning.md](formgivning.md), avsnittet Prövat och valt bort.
- Inget är ritat i build123d eller printat.

## B24 Färg: DR10 i slutfärg från början (2026-12-03)

Ersätter "grå PLA" i B7. Matt PLA står kvar.

- **Ingen grå prototyp.** Mellangrått valdes för att det fanns hemma och för att en prototyp skulle byggas först. Dennis går direkt på färdig produkt.
- **Palett DR10,** samma som statusringen på skärmen och väggpanelen.
- **Ljus grågrön `#D3D8D2`:** frontring, bakskal, kropp, platta och lock. Ljust visar damm och fingrar minst.
- **Brun `#5B4A3B`:** krage, bygel, poddar, poddlock, hålig axel och nackgaller. Det bruna är det som rör sig.
- **Röd `#E6423A`:** bara transportlåsets knopp.
- **Filament:** två spolar matt PLA och en rest rött. Kandidaterna står i [formgivning.md](formgivning.md). Tonerna jämförs mot färgprov innan köp. Är brunt för varmt mot det svarta glaset är svart reserven.
- **Följd för bygget:** delarna i etapp 4 och 5 printas i slutform och slutfärg. En del som ritas om printas om i samma färg. Etapp 4 till 6 i granskningen bygger på skelett först och skal sist, och skrivs om när delarna ritas. (Omskrivna 2026-12-04.)

## B25 Plattan: 76 × 120 × 9 mm med plattjärn (2026-12-03, formen och måtten ersatta av B36)

Ersätter sockelns mått, viktfacket och tippgränsen i B19 och stålets placering i B16. Kravet på 250 g i snöret står kvar.

- **Yttermått 76 × 120 × 9 mm,** hörnradie 8 mm. Framkanten ligger 56 mm framför vridaxeln och bakkanten 64 mm bakom. Lo sitter 4 mm framför plattans mitt.
- **Tunn i stället för hög.** Sockeln i B19 var den del som mest liknade en låda. Massivt stål gör att 9 mm räcker: 1,4 mm ovansida, 6 mm stål, 0,2 mm spel och 1,4 mm lock.
- **Vikten är tre bitar plattjärn 30 × 6 mm, 68 mm långa,** tvärs över plattan. Det blir cirka 290 g. Måttet finns som stång på 1 m i byggvaruhus. Stålet som finns hemma används inte.
- **Två springor mellan bitarna:** 5 mm fram för skruvarna som håller kroppen, och 18 mm under och bakom kroppens rygg för strömkabeln (B27).
- **Fötterna sitter 3 mm innanför kanten.** Lo tippar runt fötterna, inte runt plattans kant.
- **Uppskattad tippgräns,** med snöret i skärmhöjd (9,5 cm över bordet) som tipprovet görs: cirka 2,7 N bakåt, 2,5 N med huvudet vridet 40°, 2,5 N framåt och 1,6 N rakt åt sidan. Kravet är 2,45 N bakåt. Räknat med kortets vägda 14 g.
- **Sockeln i B19 ger cirka 2,7 N** räknat på samma sätt. B16 och B19 räknade med trycket 9 cm upp och runt sockelns kant, och fick därför 3,2 N.
- **Med vridet huvud finns ingen marginal.** Där är det plattans bredd som begränsar, inte längden.
- **Lo i mitten på 76 × 112 mm** valdes först. Den ger cirka 2,4 N, under kravet, så Dennis valde 8 mm till bakåt. Valet gjordes innan kortet var vägt, på siffror som var 0,1 N högre.
- **Reserv om tipprovet inte håller:** en längre platta med samma stålbitar. Varje millimeter bakåt ger cirka 0,05 N. Mot vridet huvud hjälper en bredare platta.
- **Locket** är hela undersidan, indraget 1,5 mm och skruvat med M2. Plattan ser då ut att sväva 2 mm över bordet.
- Stålets verkliga mått mäts innan fickorna ritas. Tippgränsen provas i etapp 4.

## B26 Lödda skarvar i kroppen, inga Wago-klämmor (2026-12-03)

Dennis valde det 2026-12-03. Ersätter det lödfria i B8, klämmorna i B13 och B21 och kopplingsfacket i B19. Kopplingsschemat i tillägget i [granskning-v1.md](granskning-v1.md) gäller som förut: S1, S2, S3 och H1 är samma knutpunkter, men lödda.

- **Skarvarna löds och täcks med krympslang.** Wago-klämmorna köps inte. Det är klämmorna som krävde ett kopplingsfack, och utan dem kan plattan vara tunn (B25).
- **Skarvar, diod och kondensator ligger i kroppen,** i facken bredvid och bakom vridservot. Det är inte ritat.
- **Reserv om kroppen blir för trång:** skarvarna, dioden och vridservots kontakt läggs i plattans bakre springa, som är 18 mm bred och 6 mm hög. Kondensatorn måste stå i kroppen.
- **Servonas egna kablar klipps inte.** Skarvarna görs på förlängningskablarna, strömkabeln och bygelkabeln. Båda servona sitter kvar i sina kontakter och går att byta som förut.
- **H1 i huvudet** blir också en lödd skarv, mellan kabel B:s orange ledare och bygelkabeln från J9 stift 20.
- **Polariteten mäts innan något löds** (B22).
- **Förslag:** kopplingen provas på kopplingsplattan i etapp 3, och lödningen görs när kablarnas längder är kända.
- **Det kostar:** en lödd skarv går inte att öppna. Strömkabeln byts med lödkolv.
- **Inköp:** krympslang, och lödtenn om det saknas. Lödkolven finns.

## B27 Strömkabeln går ut på Los högra sida (2026-12-03)

Dennis ville ha kabeln på sidan och lät mig välja sida. Ersätter "bak i sockeln" och dragavlastningen i B22. Kabeltyp, laddare och polaritetsmätning i B22 gäller som förut.

- **Kabeln lämnar plattans högra sida,** sett från Lo, 20 mm bakom vridaxeln. Mitt bak på en sittande figur ser kabeln ut som en svans.
- **Höger sida** är samma sida som servokablarnas slinga vid bygeln. Alla kablar hamnar på en sida, och baksidan blir ren.
- **Kabeln ligger i plattans bakre springa** och går upp i kroppen genom ett hål i plattans ovansida.
- **Skåran i sidan är öppen nedåt** och stängs av locket, så att inget träs genom ett hål.
- **Dragavlastning:** kabeln kläms i en S-kurva mellan tappar, eller mellan ribbor som locket trycker ihop. Vilket avgörs när kabelns diameter är mätt. Ett ryck ska inte nå skarvarna.
- Vänds lutservot efter mätningen av J9 (B29) byter också strömkabeln sida.

## B28 Poddarna är egna delar (2026-12-03)

Dennis sa ja 2026-12-03. Kompletterar B9 och B11. Lutaxelns funktion i B11 står kvar.

- **Två runda nav, Ø 20 × 10 mm,** som skruvas på bygelns ändar. Runda nav går inte att printa i ett stycke med en liggande bygel utan stöd.
- **Poddarna printas stående,** med utsidan mot bädden.
- **Ett infällt lock, Ø 13 mm,** på varje podd är pluggen i B11. Bakom det sitter centrumskruven på vänster sida och tappen på höger. (Ändrat av B35: Ø 15 mm.)
- **Fogen mot bygeln** ska ta lutservots vridkraft med formen: bygelns ände går in i ett spår i podden, och en M2 håller ihop. Den ritas i skelettet.
- **Det kostar** två delar och två M2 till.
- Formen är lika på båda sidor, så poddarna kan byta roll om lutservot vänds (B29).

## B29 Huvudets skal efter mätningen av kortet (2026-12-03)

Följer av mätningen i [matt.md](matt.md). Ersätter kortets fäste i B9.

- **Kortet skruvas bakifrån i sina tre distanser,** 10,9 mm bakom glasets framsida. Det som kortet skruvas i ritas i skelettet. Mellan distanserna och lutservots framsida finns cirka 3 mm. (Ritat 2026-12-06: armar ur bakskalets vägg. Den nedre distansen på Los vänstra sida ligger framför servot och skruvas inte. Där bär armens platta kortet, med en bit enkelhäftande skumtejp, och läppen hindrar kortet från att gå framåt. Dennis sa ja.) (Ersatt av B38: inget skruvas, kortet kläms på skumtejp på alla tre armarna.)
- **Frontringen är en täckring** och bär inte kortet. Den är 8,8 mm djup. Skarven mot bakskalet ligger 8 mm bakom glasets framsida och 12 mm framför lutaxeln.
- **Glasets ficka** har 0,15 mm spel per sida, som i testbiten.
- **Bakskalet hålls med tre M2** på en cirkel Ø 47 mm (B9). Vad de skruvas i avgörs i skelettet. Satsens längsta skruv är 20 mm. (Ritat 2026-12-06 i `hardware/skal/huvud.py`: tre M2x8 från bakhuvudet i pelare på frontringen, på en cirkel Ø 45,6.) (Ersatt av B38: tre M2x6 från sidan i klackar på ringen.)
- **Mikrofonhålet,** Ø 2 mm, sitter på klotets undersida på Los högra sida, där mikrofonen sitter på kortet. Ringen får ingen öppning. Hör Lo dåligt flyttas hålet fram mot skarven.
- **Förslag: högtalaren flyttas till nackgallret,** bakom lutaxeln. Där den ligger nu är den i vägen för lutservot, och bakom axeln hjälper den balansen (B14). Det förutsätter att sladden räcker.
- **Antennen sitter överst på kortet.** Skruvar och annat stål hålls borta från den.
- **J9 sitter på samma sida som lutservots kropp.** Med bygelkablar når J9 cirka 22 mm bakom glaset, och servot ligger mellan 14 och 26 mm. Krockar de vänds servot, och då byter poddar och kablar sida. Avgörs i skelettet (B20).
- **Kortet väger 14 g med glas,** mot antagna 25 g i B20. Huvudet blir mindre framtungt: cirka 80 gram-millimeter i stället för 240. Frontringen lägger cirka 20 till.
- **Inte mätt:** J9:s avstånd från kortets mitt, hålbildens läge mot glasets mitt, högtalarens mått och sladdlängd, och mikrofonens exakta läge. (J9, hålbilden och mikrofonen lästa ur Waveshares STEP-modell 2026-12-06, se [matt.md](matt.md).)

## B30 Ansiktet: ögonen bär uttrycket, munnen bara när Lo pratar (2026-12-04)

Ändrar ansiktet i B7. Dennis såg displaytestets ansikte på skärmen och tyckte att det kändes som en leksak.

- **Munnen syns bara när Lo pratar.** En mun som alltid ler låser ansiktet i ett enda uttryck, och det ger mycket av leksakskänslan.
- **Ögonen bär uttrycket** och ska vara inlevelsefulla: ögonlock uppifrån och nerifrån, ögats form, blickens hopp och ojämna blinkningar. Statusringen i kanten står kvar (B7), och blicken går fortfarande före huvudet (B10).
- **Förslag i skissen, inte beslutat:** inga pupiller, en enda färg (skalets ljusa grågröna), tårar, svettdroppar och elva uttryck. Se [ansikte-skiss.html](ansikte-skiss.html). (Tårar och svett: B32.)
- **Kortet bör orka, men det är inte mätt.** En hel bild är 339 kB och tar som bäst cirka 17 ms att skicka (40 MHz på fyra ledare, ur displaytestets inställningar). Ögonen rör en fjärdedel till knappt hälften av raderna, alltså cirka 4 till 8 ms. En tår eller svettdroppe lägger till ett tjugotal rader.
- **Inte ändrat:** [utseende-forhandsvisning.html](utseende-forhandsvisning.html) visar fortfarande ansiktet i B7. (Ändrat 2026-12-04: ansiktena där följer B30.)

## B31 Ansiktet ritas med egen kod, inte LVGL (2026-12-04)

Ändrar B18 och mjukvaran i README. Dennis valde det 2026-12-04: egen ritning är roligare.

- **Ansiktet ritas rad för rad med egen kod,** på samma sätt som i animeringstestet `firmware/ansikte-test`. LVGL utgår.
- **Ritkoden finns redan** (`ansikte.cpp`). Den sparar ingen hel bild, ritar bara de rader som ändrats och går att provköra på en dator.
- **Inte mätt.** Bildtakten är fortfarande inte mätt på kortet. Håller kortet inte 30 bilder per sekund förenklas ritningen först, till exempel med färre delrader i kantutjämningen.
- **Text behöver en egen lösning.** Säkert läge visar en kort text, och räknarna visas på en dold skärm (B18). Utan LVGL finns inget typsnitt. Står som öppet beslut.

## B32 Tårar och svett (2026-12-04)

Avgör en del av det öppna beslutet i B30. Dennis sa ja till förslaget 2026-12-04.

- **Tårar kommer bara efter vält eller hårdhänt hantering.**
- **Svett kommer vid lyft och skakning.**
- **Inte beslutat:** vad som räknas som hårdhänt. Beteendeskissen räknar skakning och flera knuffar tätt efter varandra (F3).
- Vilka av de elva uttrycken v1 får är fortfarande öppet.

## B33 Skydd och nät: tre regler (2026-12-05)

Kompletterar B18 och granskningens del 5. Avgjort när `firmware/skydd-test` skrevs. Inget är provat på kortet.

- **En ny version som inte har fått upp Wi-Fi på tre minuter backar själv** till den förra versionen. Dennis sa ja 2026-12-05.
- **En omstart från programmet räknas som vanlig bara när programmet har anmält den i förväg,** till exempel efter en uppdatering. En oanmäld omstart räknas som onormal, tillsammans med strömfall, vakthund, krasch och okänd orsak. Annars kan en felväg i koden som slutar i en omstart gå runt utan att säkert läge slår till. Dennis lät AI:n bestämma 2026-12-05.
- **Varje firmwareprojekt har en egen `hemligt.ini`,** med mallen `hemligt-mall.ini` bredvid. Git ignorerar filen i alla mappar.
- **Rollback är påslaget** i de färdigbyggda biblioteken för Arduino-ESP32 3.1.1, och `default_16MB.csv` har två platser för program. Belagt i källorna 2026-12-05, se `firmware/skydd-test/README.md`.

## B34 Hornet kapas 4,5 mm från mitten (2026-12-06)

Avgör en del av det öppna beslutet om den håliga axeln (B11, B28). Dennis sa ja 2026-12-06.

- **Hornet kapas 4,5 mm från mitten,** inte 5 mm som i testbit v3. Ett kortare horn ger en smalare axel.
- **Hornets ficka får spel 0,** som vann i testbit v3 ([matt.md](matt.md), Testbiten).
- **Axeln blir cirka Ø 13,4 mm,** räknat på samma sätt som i `testbit_v3.py`: 1,2 mm gods runt fickan och en plan yta på 1 mm undertill. Med spel 0,2 hade den blivit Ø 13,8.
- **Podden behåller Ø 20 mm** och får cirka 3,3 mm gods runt axeln, mot 2,6 mm förut.
- **Locket på Ø 13 mm räcker fortfarande inte** för att täcka hålet som axeln skjuts in genom. Står kvar som öppet beslut. (Avgjort i B35: locket blir Ø 15.)
- **Antaget, inte mätt:** hornets nav Ø 7,0 och hur armen smalnar. Axelns mått kontrolleras när den ritas.

## B35 Poddlocket blir Ø 15 mm (2026-12-06)

Följer av B34. Dennis sa ja 2026-12-06. Ändrar lockets mått i B28.

- **Locket på varje podd blir Ø 15 mm** i stället för Ø 13. Det täcker hålet som den håliga axeln (cirka Ø 13,4) skjuts in genom.
- **Podden står kvar på Ø 20 mm.** Kanten runt locket blir 2,5 mm.
- **Presspassningen behåller spelet 0,06 mm per sida** från testbit v3. Den provades vid Ø 13, inte vid Ø 15.
- **Bron över lockets ficka blir 15 mm** i stället för 13. Den var plan vid 13 mm i testbit v3. 15 mm är inte provat.

## B36 Kroppen blir ett ägg (2026-12-06)

Dennis och barnen valde ägget 2026-12-06, efter skissen Ägg med bygel i [formskisser.html](formskisser.html). Ersätter kroppens form i B23 och plattans form och mått i B25. Allt ovanför kroppen står kvar.

- **Kroppen är ett ägg** under kragen och bygeln. Nedtill går kurvan över i en 45-graders kon och en plan botten, så att kroppen printas stående utan stöd. Upptill är ägget plant där kragen står.
- **Står kvar:** huvudet, kragen, bygeln och poddarna (B23, B28, B29, B34, B35), färgerna (B24) och att lagerlinjerna får synas. Huvudet som ritas nu påverkas inte.
- **Plattan blir rund** och ljus, med lock och fötter som förut.
- **Inte låst:** äggets mått. Första skissen visade Ø 54 × 50 mm, smalare än huvudet. Dennis bad samma dag om ett ägg lika brett som bygelns ytterkant i samma höjd: Ø 82 × 50, med plan botten Ø 53 och plan topp Ø 34 under kragen. Lo blir fortfarande cirka 145 mm hög.
- **Tippningen räcker inte med skissens platta.** (Avgjort i B37: Ø 130 med gummilist.) Grovt räknat som i B25, med fötterna 6 mm innanför kanten och snöret i skärmhöjd (cirka 11,5 cm): en platta på Ø 104 kräver cirka 480 g stål för kravet 2,45 N bakåt, och Ø 130 cirka 330 g. Varje centimeter lägre lutaxel sänker behovet med cirka 9 %. Räknas om när äggets mått är valda.
- **Vikten** blir plattjärn eller en rund stålbricka, i plattan eller i äggets botten. Plattjärnet sågas inte till 68 mm förrän plattan är ritad.
- **Powerbankens celler används inte,** varken som vikt eller ström. Litiumceller väger en tredjedel av stål för samma volym, och cellerna i en powerbank som inte fungerar är i okänt skick. Batteri kan bli aktuellt i en senare version, med en ny cell med skydd.
- **Plats för mer:** ägget rymmer vridservot, skarvarna, dioden och kondensatorn (B26), och kanske servon till armar i en senare version.

## B37 Rund platta Ø 130 mm med gummilist (2026-12-06)

Dennis valde det 2026-12-06. Kompletterar B36 och ersätter fötterna och stålets mått i B25. Kravet på 250 g i snöret står kvar.

- **Plattan är rund, Ø 130 × 9 mm,** med ägget i mitten. Uppbyggnaden är som i B25: 1,4 mm ovansida, 6 mm stål, 0,2 mm spel och 1,4 mm lock.
- **En självhäftande gummilist runt hela kanten** i stället för fyra fötter. Lo tippar då runt kanten. Med sex fötter tippar Lo runt linjen mellan två fötter, som ligger 13 % närmare mitten.
- **Vikten är tre bitar plattjärn 30 × 6 × 85 mm,** sida vid sida under ägget, cirka 360 g. Samma stång som i B25, en meter räcker.
- **Uppskattad tippgräns:** cirka 2,9 N bakåt, 17 % över kravet 2,45 N. Lika mycket med huvudet vridet, eftersom plattan är rund. Räknat med snöret 11,7 cm över bordet, gummilisten 4 mm innanför kanten och cirka 145 g för allt utom plattan och stålet. Bara kortet och servona är vägda.
- **Lo blir cirka 147 mm hög.** Lutaxeln hamnar 114 mm över plattans undersida.
- **Utan platta går det inte.** Även med ägget avskuret där konen börjar blir foten Ø 72, och då krävs över 1 kg.
- **Inte valt:** gummilistens mått och sort, var strömkabeln går ut och dragavlastningen (B27), och hur ägget skruvas i plattan.
- Tippgränsen provas i etapp 4.

## B38 Ringen skruvas från sidan och kortet kläms (2026-12-12)

Dennis valde det 2026-12-12, efter att frontringens pelare gått av två gånger när skärmen sattes i, och efter bilder på roboten Joy (chotdiy), där en platta bakom skärmen klämmer kortet och skruvarna sitter i kanten. Ersätter pelarna och skruvarna från bakhuvudet (ritade 2026-12-06), och skruvarna i kortets distanser.

- **Varför:** pelarna var Ø 4,2 och 27 mm långa och printades stående, så lagren låg tvärs över dem. De gick bara tiondelar förbi kortets kant. Att skruva kortet genom nackhålet, snett med mejsel, var pilligt. Dennis: "bättre praktisk och färdig än stora ambitioner men bara på Github".
- **Ringen får tre korta klackar** som går in i bakskalet, 6 mm breda, 4,4 mm tjocka och 6 mm långa. En M2x6 går från sidan genom bakskalets vägg och gängar i varje klack. Skruvhuvudet ligger i en rund försänkning. Inget syns rakt framifrån.
- **Vinklarna** är rakt upp och 20 grader under vågrätt på båda sidor. Det är de enda lediga platserna: nedtill sitter armarna, servots fästen och kortets USB-C, och rakt åt sidan sitter poddarna.
- **Kortet skruvas inte.** Skumtejp på alla tre armarna, och kortet kläms mellan ringens läpp och tejpen när ringen är på plats.
- **Inte valt:** skruvar framifrån. De gick att rita, men glaset tar nästan hela ringens bredd, så varje försänkning blev ett spår ned i klotet.
- **Inte valt nu:** Joys upplägg, där lutservot sitter på ett fäste på vridservot och skalet hänger på servots horn, med en öppning i nacken för halsen. Det är lättare att montera men ändrar bygeln och formen.
- Sätena som började i luften försvinner med pelarna. Provas med nästa utskrift.

## B39 Trippeltryck släcker Lo (2026-12-14)

B39, B40 och B41 skrevs 2026-12-14 på en kopia av repot som låg 24 commits efter, och hette då B34, B35 och B36. Numren byttes 2026-12-15 när ändringarna lades ovanpå B34 till B38.

Dennis krav 2026-12-14: tre tryck på skärmen ska göra den svart, och Lo ska då inte låta och inte lysa. Skrivet i `firmware/lo` samma dag, i modulen `slackt`. Provat på datorn. Inte kompilerat med PlatformIO efter ändringen och inte provat på kortet.

- **Tre snabba tryck släcker Lo:** bakgrundsljuset av och ingen puls till servona. Servona är det enda i Lo som låter i dag. Kommer läten (F4) eller röst (F1) ska de vara tysta medan Lo är släckt.
- **Tre snabba tryck till tänder Lo.** Inget annat gör det: inte ett enstaka tryck, inte ett drag, inte ett knack i bordet och inte ett lyft. AI:ns val.
- **Resten går som vanligt medan Lo är släckt:** Wi-Fi, uppdatering via nätet, skyddet, vakthunden, sensorn och beteendet. Lo går därför att uppdatera släckt. AI:ns val.
- **Efter en omstart är Lo tänd.** Läget sparas inte. AI:ns val, se Öppna beslut.
- **Trycken räknas på pekytans råa prov, före `sinnen`,** som slår ihop tre snabba tryck till en beröring. Gränserna är gissade: högst 0,3 s per tryck, högst 0,4 s mellan två landningar, högst 60 bildpunkters rörelse och en sekunds spärr efter ett byte.

## B40 Bud utifrån över Wi-Fi (2026-12-14)

Dennis fråga 2026-12-14 var vad som kan få Lo att sticka ut bland skrivbordsrobotar. AI:n pekade på fem luckor, och Dennis valde de två första och bad AI:n titta på den tredje: att Lo inte vet något om din dag (B40), att Lo inte minns något längre än minuter (B41), och att Lo gör för lite när ingen rör den (scenerna i B41). Skrivet i `firmware/lo` samma dag. Provat på datorn. Inte kompilerat med PlatformIO och inte provat på kortet.

- **Lo tar emot korta bud över Wi-Fi.** Ett bud är ett UDP-datagram till port 4210 med en rad text, `lo1 <ord>` eller `lo1 <ord> <nummer>`. Sju ord: `fraga` (någon väntar på dig), `svar`, `klart`, `bra`, `illa`, `slack` och `tand`. AI:ns val av form och ord.
- **Lo vet inte vad som hände, bara vad det betyder.** Avsändaren översätter sin värld till de sju orden. Lo behöver därför inte ändras när en ny avsändare kommer till. AI:ns val.
- **Buden blir händelser i beteendet,** bredvid klapp, petning och de andra. Modellen i beteendeskissen (F3) har fått fem nya händelser och ett läge, väntar, där Lo ser på dig då och då och inte somnar. Väntan slutar av `svar`, en klapp, en petning eller efter tio minuter.
- **`slack` och `tand` släcker och tänder Lo som trippeltrycket (B39),** men den som har släckt själv bestämmer: ett bud tänder aldrig en Lo som är släckt för hand. AI:ns val.
- **Buden är inte skyddade.** Vem som helst på samma nät kan skicka dem. Ett bud kan bara ändra Los min och släcka skärmen. En spärr håller antalet nere: åtta i följd, sedan ett var fjärde sekund. AI:ns val, se Öppna beslut.
- **UDP utan svar,** så att avsändaren aldrig väntar på Lo. Varje bud skickas två gånger med samma nummer, och Lo räknar det en gång. AI:ns val.
- **`verktyg/bud.py` skickar buden från datorn.** Det är tyst, tar högst två sekunder och slutar alltid med 0, så att det kan köras som hook i Claude Code: `fraga` när Claude väntar på ett godkännande, `svar` och `klart` när turen är slut. Stegen står i `firmware/lo/README.md`.

## B41 Dygn och minne (2026-12-14)

Samma dag och samma läge som B40: provat på datorn, inte kompilerat med PlatformIO och inte provat på kortet. Alla tal är gissade.

- **Lo har en dygnsrytm.** Klockan hämtas från nätet med SNTP. Mellan 23.00 och 06.30 är det natt: piggheten sjunker fyra gånger fortare, så att en Lo som väcks somnar om inom en halv minut. Utan klocka är det alltid dag.
- **En sovande Lo vaknar till av sig själv på dagen,** i medel var 30:e minut, en gång i timmen på kvällen och aldrig på natten. Efter 84 s somnar den om. Förut sov Lo tills någon rörde vid den. På natten rör sig huvudet alltså bara om någon rör vid Lo, i linje med B14. AI:ns val av tider.
- **När Lo vaknar till spelas en liten scen:** Lo ser sig om, eller ser på dig och kisar. Dagens första väckning är längre. Det är svaret på den tredje luckan, med det ansiktet redan kan. En gäspning eller dröm kräver ny ritkod och är inte gjord.
- **Lo minns hur den har blivit behandlad.** Ett värde, tryggheten, från -1 till 1. Den växer av klappar (högst en räknas per fem minuter), sjunker av skakningar, vält, hårdhänta knuffar och tjat, och glider mot noll på ett par månader. Åtta klappar om dagen ger ungefär 0,5 efter en månad. AI:ns val av takt.
- **Tryggheten ändrar hur Lo svarar:** en trygg Lo blir gladare av en klapp, tål fler petningar, lugnar sig fortare och svettas inte av ett lyft. En skygg Lo tvärtom, och den ser inte på dig när den vaknar till utan spanar åt sidorna.
- **Bara det Lo känner genom sinnen räknas i minnet.** Tangenter och bud gör det inte. AI:ns val.
- **Minnet sparas i kortets NVS-minne,** en post på 16 byte med kontrollsumma, högst en skrivning per tio minuter. Det överlever omstarter och uppdateringar via nätet.
- **Modellen räknar som förut med natt 0 och trygghet 0.** Tilläggen är gjorda lika i beteendeskissen och i `firmware/lo`, och jämförs steg för steg (105 601 steg i 23 förlopp, med rättningen från 2026-12-05 av vält mitt i ett lyft).
- **I säkert läge står buden, klockan och minnet av** (tillagt 2026-12-15). Inget uttag öppnas, klockan hämtas inte och minnet varken läses eller sparas. Skälet är att kortets USB-port sitter dold bakom ringen sedan huvudet sattes ihop: inget i den nya koden, och ingen sparad post, ska kunna hindra en uppdatering via nätet. AI:ns val.

## Öppna beslut

- Bekräfta stift 1 på J9 mot märkningen på kortet, helst med multimeter. Stift 2 bredvid är batteriledningen (B13). (Märkningen stämmer på foto 2026-12-03. Mätt 2026-12-13 med USB från datorn: 5,16 V mellan 5V och G längst till höger i övre raden, och cirka 46 mV på BAT. Stift 1 är bekräftat.)
- Kontrollera om högtalaren följer med i paketet och mät exakt placering av mikrofon, högtalare och Wi-Fi-antenn på kortet. (Högtalaren följde med. Lägena är lästa ur foto och inte mätta, se B29.)
- Bekräfta Waveshares mått med skjutmått (glas 44,77 mm, djup 12,3 mm, hålbilden) och att lutservot ryms i mitten bakom kortet med luft till antennen. (Glas, djup och de nedre hålen stämmer 2026-12-03, och lutservot får cirka 2,9 mm luft. Antennens läge är bara läst ur foto, och hålbildens läge mot glasets mitt är inte mätt.) (Hålbilden läst ur Waveshares STEP-modell 2026-12-06, se [matt.md](matt.md).)
- Väg kortet och en provprintad skalhalva för att bekräfta att MG90S klarar huvudets vikt och att tyngdpunkten hamnar nära lutaxeln. (Kortet vägt 2026-12-03: 14 g. Skalet är inte printat.)
- Lås kroppens mått (cirka 38 × 38 mm) och poddarnas storlek (för den håliga axeln och M2-tappen, B11) när servon och kort är uppmätta. (Formen: B23 och B28.)
- Prova testbiten (`hardware/skal/testbit_v2.stl`): servofack, M2-hål, insatshål och glasets fördjupning. Välj håldiametrar efter resultatet. (Provat 2026-12-03: servofack, M2-hål och glaset. Insatshålen är inte provade.)
- Kabelskåran i testbit v1 överlappade höger servoskruvhål och är borttagen i v2. Ny skåra ritas när kabeluttaget är mätt.
- Väg den hopsatta roboten och prova tippning med snöre och muttrar (B16).
- Bänkprov: vad håller hornet utan puls? Avgör om servona släpps i vila (B14).
- Mät servots centrumskruv och hornets hål. Avgör hålet i den håliga axeln (B11). (Mätt 2026-12-03: skruvhuvudet Ø 4,0 mm, hornets hål 3,5 och 14,0 mm från mitten. Hålet i axeln är inte avgjort. Tre hål provas i testbit v3, ritad 2026-12-04 och inte printad.)
- Kontrollera i CAD att lutningen kan gå till +25° (B10).
- Mät var kabeln lämnar servohuset. Avgör kabelskåran och hur servot fästs med långsidan nedåt (B20). Mätt 2026-12-03: kortsidan närmast axeln, 2 mm över botten. Skåran och infästningen ritas härnäst.
- Prova i etapp 3 att kopplingen i B21 håller, och i etapp 4 och 5 att två kablar genom lederna är mjuka nog. Annars gäller reserven i B21.
- Mät strömkabelns ytterdiameter och polaritet. Avgör hålet i bakväggen och klämman (B22). (Ändrat av B27: avgör skåran i plattans sida och dragavlastningen.)
- Köp plattjärn 30 × 6 mm, 1 m. Mät stångens verkliga bredd och tjocklek innan fickorna i plattan ritas (B25).
- Mät gummifötterna. Avgör försänkningarna och skuggfogen under plattan (B25).
- Rita in skarvar, diod, kondensator och vridservots kabel i kroppen. Mät kondensatorn. Ryms de inte gäller reserven i B26.
- Rita fogen mellan podd och bygel så att formen tar lutservots vridkraft (B28).
- Mät J9:s avstånd från kortets mitt och hålbildens läge mot glasets mitt. Avgör om bygelkablarna går fria från lutservot och var kortets bärare får plats (B20, B29). (Båda lästa ur Waveshares STEP-modell 2026-12-06, se [matt.md](matt.md) och `hardware/skarmkort/`. Kvar: avgörs när huvudet ritas.)
- Mät högtalaren och dess sladd. Avgör nackgallrets diameter och om högtalaren når dit (B29).
- Prova mikrofonhålet när kortet sitter i skalet med `firmware/mikrofon-test` (B29). Testet sparar nivån med kortet löst och visar skillnaden i dB. Förslag på gränser: under 3 dB behålls hålet, vid minst 6 dB lägre flyttas eller förstoras det före sista utskriften. Mikrofonen används inte i v1. Testet är skrivet och kompilerat 2026-12-05, inte provat på kortet.
- Välj filament mot färgprov: ljus grågrön och brun (B24).
- Prova presspassningen för poddlock och nackgaller i en testbit, tillsammans med insatshålen (B23, B28). (Ritad i testbit v3 2026-12-04, inte printad.)
- Kontrollera om M2-satsens skruvar är svarta eller blanka. Avgör hur mycket de tre skruvarna bak syns (B23).
- Bestäm var transportlåsets hål i huvudet sitter (B17, B23).
- Mät bildtakten på kortet med `firmware/ansikte-test` före etapp 2 (B30). Testet är kompilerat 2026-12-04 men inte provat på kortet. Resultatet fylls i tabellen i mappens `README.md`.
- Prova `firmware/lo` på kortet: bildtakt, petning och klapp på pekytan och tangenterna. Avgör om F3 blir beslut och om `beteende` blir en modul i B18. (Sedan 2026-12-05 får programmet händelserna från `sinnen`, så lyft, skakning, knack och vält provas också. Stegen står i mappens README. Avgör om läsningen av sensorn mellan banden räcker eller om sensorns kö behövs, och om lagningen av halvlästa värden behövs: räknaren `lagade` när Lo står still.) (Provat 2026-12-05: bildtakten håller 30 bilder per sekund, alla händelser kommer från sinnena, läsningen mellan banden räcker och lagningen behövs. Ett fel med oron efter vält mitt i ett lyft är rättat och provat på kortet, se build-loggen. F3 och `beteende` i B18 är inte avgjorda.)
- Spela in sensortestet `firmware/sensor-test` och sätt trösklarna i `sinnen` efter mätningen (B15, B16). Avgör om Lo räknas som vält vid 45 eller 60 grader: granskningen (fråga 9) säger 45, sensortestet använder 60. Gör om inspelningen när Lo är hopsatt.
- Välj vilka uttryck v1 får, och när tårar och svett används (B30). (När tårar och svett används: B32. Vilka uttryck v1 får är kvar.)
- Pröva beteendeskissen `docs/beteende-skiss.html`. Avgör om F3 blir beslut, vad som räknas som hårdhänt (B32) och om modellen blir en egen modul i B18.
- Välj typsnitt för text utan LVGL bland Inter, Nunito och Atkinson Hyperlegible Next (B31). Förslaget finns i `firmware/text-test`: egen textritning rad för rad, OFL-typsnitt med 16 nivåer, cirka 52 kB flash per typsnitt. Provat på datorn, inte på kortet.
- Lyssna på lätena i [laten-skiss.html](laten-skiss.html) och på kortet med `firmware/ljud-test`. Avgör om Lo ska ha läten, vilka, klangfärg och styrka (F4).
- Titta på kortet hur blinkningarna ser ut kring ett hopp. Sedan 2026-12-05 skjuts en blinkning som skulle ha börjat under hoppet upp till första bilden efter det, i skissen och i `firmware/lo`, så att ingen halv blinkning syns efteråt. Provat på datorn, inte på kortet. Avgör om en blinkning direkt efter hoppet ser rätt ut, eller om den ska vänta lite till.
- När säkert läge flyttas från texttestet till `firmware/lo` ska statusringens färg bli ett val i ansiktet. Rad två i säkert läge rymmer bara cirka 240 punkter, så texterna måste vara korta. (Gjort 2026-12-05, inte provat på kortet: modulen `status` i `firmware/lo` ritar ringen och två rader text ovanpå ansiktet, och `main.cpp` väljer färgen med `status::satt`. Det ligger i en egen modul och inte i `ansikte`, som ändrades samtidigt. Ringen kan flyttas in i ansiktet senare. Fyra val utöver av: gul säkert läge, grön ny version som väntar på intyg, ljus grågrön uppdatering tas emot, röd backar, alla ur DR10. Räknat på typsnittets hela höjd rymmer rad två 216 till 227 punkter, och de längsta texterna är 205 till 218. Provet kontrollerar alla tre typsnitten. Kvar: titta på kortet att texten går fri från ögonen och går att läsa, också när ansiktet lutas. (Provat 2026-12-05 i säkert läge: gul ring jämn runt kanten, texten går att läsa men står mycket nära ögonen. Om den krockar när Lo tittar nedåt eller ansiktet lutas är inte bedömt.))
- Prova testbit v3 (`hardware/skal/testbit_v3.stl`): lock, insats och tapp i provpodden, den håliga axeln och lagret, nackgallret och kablarnas mått. Provanvisning i `hardware/skal/README.md`. (Provat 2026-12-05, svaren i [matt.md](matt.md), Testbiten.)
- Den håliga axeln blir cirka Ø 14,8 mm med hornet kapat 5 mm från mitten. Det är större än poddlocket (Ø 13), och podden (Ø 20) får 2,6 mm gods runt axeln (B11, B28). Avgör om podden växer, locket blir större eller hornet kapas kortare: 4,5 mm ger cirka Ø 13,8. (Hornet kapas 4,5 mm från mitten, B34. Axeln blir cirka Ø 13,4 och podden får 3,3 mm gods. Kvar: locket på Ø 13 är fortfarande mindre än axeln. Förslag: locket växer till Ø 15 och podden står kvar på Ø 20.) (Avgjort 2026-12-06 i B35: locket blir Ø 15.)
- Bestäm var nackgallrets presspassning sitter. Testbit v3 provar den vid Ø 22 (B29).
- Prova `firmware/skydd-test` på kortet: säkert läge, uppdatering via Wi-Fi tre gånger, de två versionerna som är trasiga med flit och att `hemligt.ini` inte syns i git (B33). Kontrollera vilken orsak kortet anger efter flashning via USB. Flytta sedan `skydd`, `intyg` och `nat` in i `firmware/lo`. (Flyttade 2026-12-05 innan provet, så att Lo får skyddet och nätet direkt: `firmware/lo` är modulernas hem, kopiorna i skyddstestet har samma kod, och proven går igenom i båda mapparna. Lo har samma fyra miljöer för uppladdning och en egen `hemligt.ini`. Lo med skyddet är kompilerat med PlatformIO, inte provat på kortet. Provet med skyddstestet först står kvar, och sedan samma sak med Lo, se `firmware/lo/README.md`.) (Provat på Lo 2026-12-05, utan skyddstestet först: säkert läge efter tre krascher, vakthunden och vägen ut med `n` och `s` fungerar. Efter flashning via USB anger kortet `ström på` eller `omstart via USB`. Kvar: Wi-Fi, uppdatering via nätet, de trasiga versionerna och `hemligt.ini`.) (Provat natten till 2026-12-06: Wi-Fi, uppdatering via nätet, intyg och väg tillbaka med `ota-trasig-krasch` fungerar. `hemligt.ini` syns inte i git. Kvar: `ota-trasig-utan-nat`, och att uppladdningen från Windows krockar med Tailscale.)
- Prova `firmware/rorelse-test` på servobänken: mjuk rörelse, nytt mål mitt i en rörelse, om 10° per sekund syns som steg, och ryck när pulsen kommer tillbaka. Avgör accelerationen och lägsta farten (B10). (Sedan 2026-12-05 är `firmware/lo` hemmet för `servo` och `rorelse`. Kopiorna i rörelsetestet har samma kod, så bänkprovet gäller också Lo.)
- Pröva huvudets hållning per uttryck och vilan på 6 s mellan rörelser i beteendeskissen. Avgör också om Skeptisk ska vända bort huvudet. Startvärdena står i `firmware/rorelse-test/README.md`.
- `ansikte` i `firmware/lo` har sedan 2026-12-05 en lutning av hela ansiktet och en förskjutning av blicken utifrån (`lutning` och `blickForskjutning`, B10), så att `rorelse` kan flyttas dit. Provat på datorn, inte på kortet. Titta på kortet att lutningen ser ut som ett lutat huvud och att ritningen hinner med: med 12 graders lutning ritas cirka 30 % fler rader per bild. (Sedan 2026-12-05 är `rorelse` flyttad dit och ger lutningen och förskjutningen varje bild, genom modulen `huvud`. Provat på datorn och kompilerat med PlatformIO, inte provat på kortet.)
- Prova huvudet i `firmware/lo`: först utan servon med tangenterna, sedan med servona på bordet i etapp 3. Stegen står i mappens README under Huvudet och servona. Titta efter ryck när strömmen kommer och när pulsen tas tillbaka, om rörelsen är jämn när pulsen ändras 30 gånger per sekund, att servona inte startar i säkert läge och att de stannar när kortet läggs på sidan. Kvar att skriva: lutningen från rörelsesensorn före första pulsen (B14), när sensorns axlar i huvudet är kända i etapp 5, mittlägen som mäts om och sparas (B18) och blockerat huvud (granskningen del 5). Kopplingen är skriven och provad på datorn 2026-12-05 och kompilerad med PlatformIO samma dag, inte provad på kortet.
- Välj äggets mått (B36). Skissen är Ø 82 × 50 sedan 2026-12-06, lika bred som bygelns ytterkant. Tippningen är räknad med den (B37).
- Välj den runda plattans diameter och var vikten ligger: i plattan eller i äggets botten, plattjärn eller rund stålbricka (B36). (Avgjort 2026-12-06 i B37: Ø 130, gummilist och tre bitar plattjärn 30 × 6 × 85 i plattan.)
- Välj gummilist: bredd, höjd och sort. Mät den innan spåret eller ytan i locket ritas (B37).
- Prova släckt läge på kortet (B39): tio trippeltryck i naturlig takt, att Lo inte slocknar av petningar, drag eller ett långt tryck, och att skärmen är helt svart. Sätt gränserna i `slackt::Installningar` efter provet. Tappar pekytan enstaka prov medan fingret ligger kvar höjs `glappMin` från 0,05 till 0,09, annars kan ett långt tryck räknas som tre. Stegen står i `firmware/lo/README.md` under Släckt läge. Skrivet och provat på datorn 2026-12-14. Kompilerat med PlatformIO 2026-12-15. Inte provat på kortet.
- Avgör om Lo ska vara släckt också efter en omstart (B39). I dag tänds Lo av varje omstart, också efter en uppdatering via nätet och om vakthunden startar om kortet på natten. Att spara läget kräver minne som överlever omstarten. Espressifs dokumentation säger att `__NOINIT_ATTR` behåller värdet efter en omstart från programmet, och säger inget om krasch, vakthund eller strömfall (läst 2026-12-14). Sparat i NVS håller läget alltid, men då är Lo släckt också efter att strömmen dragits ur.
- Avgör om Lo ska vakna när den tänds (B39). Beteendet går medan Lo är släckt, så efter cirka tre minuter sover Lo när den tänds, tills något händer.
- Lyssna efter sus i högtalaren och titta efter lampor på kortet medan Lo är släckt (B39, F4). Programmet styr varken förstärkaren eller lampor som kortet tänder själv.
- Prova livet på kortet (B40, B41): buden med `verktyg/bud.py`, släck och tänd med bud, klockan, en väckning på dagen, morgonen, och att tryggheten finns kvar efter en omstart. Stegen står i `firmware/lo/README.md` under Prova livet. (Kompilerad med PlatformIO 2026-12-15, miljön `ota`, utan fel. Inte provad på kortet.)
- Avgör om buden ska skyddas (B40). I dag kan vem som helst på samma nät ändra Los min och släcka skärmen. En delad hemlighet i `hemligt.ini` skulle stänga det, till priset av att varje avsändare behöver den.
- Avgör hur ofta Lo ska vakna till av sig själv, och när natten börjar och slutar (B41). I dag var 30:e minut på dagen och en gång i timmen på kvällen, natt 23.00 till 06.30. Varje väckning rör huvudet en stund. Lyssna om servona stör (B14).
- Avgör takten i minnet (B41): hur fort tryggheten växer och sjunker, och hur mycket den ändrar svaren. Det går bara att känna efter några veckor med Lo på bordet. Tangenterna `+` och `-` flyttar tryggheten för att pröva.
- Titta på scenerna på kortet (B41): ser sig om, ser på dig, spanar och morgon. Måtten är gissade. Avgör om Lo ska få fler egna stunder, till exempel en gäspning, som kräver ny ritkod i ansiktet.
- Klockan (B41): Lo frågar `pool.ntp.org` och `time.cloudflare.com` om tiden, cirka en gång i timmen. Det är den enda trafik Lo själv startar ut från nätet. Avgör om det är i sin ordning, eller om routern ska vara tidsserver. Tidszonen står i koden som svensk tid. Kortets egen klockkrets läses inte: avgör om den ska läsas, så att klockan finns direkt efter en omstart och utan nät.
- Prova hookarna i Claude Code (B40). Formatet är läst i dokumentationen, inte kört. En lucka: inget händer i Claude Code när ett godkännande ges, så Lo väntar kvar tills turen är slut. Avgör om `klart` också ska avsluta väntan i modellen, och om fler program ska skicka bud, till exempel kalendern med `slack` under möten.
- Halvlästa sensorvärden ger en knuff av sig själv ungefär en gång per tio timmar i den konstgjorda världens värsta läge, trots lagningen i `sensorlasning` (mätt 2026-12-14, `firmware/lo/README.md` under Halvlästa värden). Felet är äldre än B40 och B41 och inte rättat. På kortet lagades 1 till 5 värden per sekund när Lo stod still (provat 2026-12-05), ungefär som i modellens värsta läge (3,8 per sekund), så felet kan finnas på kortet också. Se i loggen om Lo får en knuff medan den står orörd. Avgör sedan om lagningen ska göras om eller om sensorns låsning (syncSmpl) ska användas.

## Avklarade punkter ur Öppna beslut

Flyttade hit 2026-12-04. Punkten står som den stod i listan, följd av när och hur den avgjordes. Underlaget är [build-log.md](build-log.md) och [matt.md](matt.md).

- Mät servona med skjutmått: kropp, flänsar, var axeln sitter och hornen (2 dec). Avklarad 2026-12-02: servo V mätt med skjutmått, värdena står i [matt.md](matt.md).
- Servoskruvarna får gå direkt i plasten: hålen sitter 27,0 mm isär och en insats får inte plats mellan hålet och facket (mindre än 0,5 mm vägg). Bekräftat 2026-12-03: servots medföljande spetsiga skruvar passar perfekt i 1,7 mm. Avklarad 2026-12-03: provat i testbit v2 ([matt.md](matt.md), Testbiten).
- Väg stålet som finns hemma och se hur mycket som ryms i viktfacket, 70 × 55 mm och högst 11 mm högt. Under cirka 180 g köps plattjärn (B19). (Utgår, B25: plattjärn köps.) Utgick 2026-12-03 genom B25: plattjärn 30 × 6 mm köps, och viktfacket finns inte längre.
- Mät kortets baksida där lutservot hamnar, och var J9, högtalarkontakten och antennen sitter. Avgör om 1,65 mm luft räcker (B20). Avklarad 2026-12-03: högsta punkten bakom mitten är 11 mm, så luften blir cirka 2,9 mm och axeln flyttas inte (B20, [matt.md](matt.md)). J9:s djup är mätt (12,1 mm). Lägena för J9, högtalaren och antennen är lästa ur foto, och det som inte är mätt står kvar som egna öppna punkter (J9:s avstånd från mitten, högtalaren, mikrofonen).
- Bekräfta sockelns mått när Wago-klämmorna är mätta (B19). (Utgår, B25 och B26.) Utgick 2026-12-03 genom B25 och B26: sockeln ersattes av plattan och klämmorna av lödda skarvar.
- Skriv om etapp 4 till 6 i granskningen: delarna printas i slutform och slutfärg från början (B24). Avklarad 2026-12-04: etapp 4 till 6 i [granskning-v1.md](granskning-v1.md) är omskrivna efter B24, och meningen om skelettet i början av del 4 har fått en parentes.
- Uppdatera sprängskissen efter B23 till B29. Den visar fortfarande sockeln i B19 och Wago-klämmorna. Avklarad 2026-12-04: [sprangskiss.html](sprangskiss.html) visar platta, kropp, krage, bygel, poddar och klot efter B23 till B29, med lödda skarvar och färgerna i B24. Mått som är antagna står på sidan.
- Uppdatera ansiktena i `utseende-forhandsvisning.html` efter B30. Avklarad 2026-12-04: ansiktena följer B30. Resten av sidan visar läget före granskningen och säger det.
- Kompilera `firmware/lo`, `firmware/sensor-test`, `firmware/rorelse-test`, `firmware/skydd-test` och `firmware/mikrofon-test` med PlatformIO. Ändringarna 2026-12-05 gjordes på en dator utan PlatformIO, och delarna mot korten har inte gått genom en kompilator sedan dess. Avklarad 2026-12-05: alla fem kompilerade med PlatformIO 6.2.0 utan fel och utan varningar i projektets egna filer, och inget behövde ändras. Talen står i [build-log.md](build-log.md) och i varje mapps `README.md`.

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

### F3 Ett inre tillstånd väljer uttryck (2026-12-04)

Ansiktet kan rita elva uttryck, men inget bestämmer när de visas. `lagen` i B18 har fyra lägen och ingen koppling till uttrycken. Förslaget går att pröva i [beteende-skiss.html](beteende-skiss.html).

- **Tre värden ändras långsamt:** pigghet, humör och oro. Händelser knuffar dem, och tiden drar dem tillbaka.
- **Två värden är kortlivade:** nyfikenhet och tålamod. De gör att samma petning ger olika svar: nyfiken de första gångerna, skeptisk när tålamodet är slut.
- **Uttrycket väljs ur värdena och får en styrka,** så att Lo kan vara lite eller mycket trött. Korta reaktioner läggs ovanpå: hoppa till, kisa nöjt.
- **Alla tal i skissen är startvärden.** De är inte beslutade.
- **Kräver i firmware:**
  - Händelser från pekytan (petning, klapp) och rörelsesensorn (knuff, lyft, skakning, vält). En drivrutin för QMI8658, Waveshares `Gyro_QMI8658`, finns sedan 2026-12-04 i `firmware/sensor-test` och sedan 2026-12-05 i `firmware/lo`. Den är kompilerad men inte provad på kortet.
  - Fyra ändringar i ritkoden: styrka per uttryck, korta reaktioner ovanpå grunduttrycket, en blick som går att sätta utifrån (B10) och byte utan blinkning när Lo hoppar till.
- **Inte med:** Pratar och Lyssnar väntar på rösten (F1). Huvudets rörelse per uttryck finns sedan 2026-12-05 i skissen och i `firmware/rorelse-test`, som startvärden.
- Blir förslaget beslut får B18 en modul till, eller så växer `lagen`.
- Ritkodens fyra ändringar, modellen (`beteende`) och kopplingen (`koppling`) finns i `firmware/lo/`. Kompilerat och provkört på en dator 2026-12-04, inte provat på kortet.
- Sedan 2026-12-05 får `firmware/lo` händelserna från `sinnen` (pekyta och rörelsesensor). Provat på en dator och kompilerat 2026-12-05, inte provat på kortet.

### F4 Korta läten utan röst (2026-12-04)

Ett mellansteg före rösten (F1). Lo gör korta, mjuka läten vid tydliga reaktioner. De räknas fram på kortet, utan server och utan inspelade ljud. Går att höra i [laten-skiss.html](laten-skiss.html) och på kortet med `firmware/ljud-test`. Dennis gillade idén 2026-12-04.

- **Sju läten:** hoppar till, kisar nöjt, blir nyfiken, blir skeptisk, blir ledsen, somnar och vaknar. Högst 600 ms. Inga melodier och inget tal.
- **Tre klangfärger att välja mellan:** Ren, Trä och Nynna.
- **Sällsynta:** minst 8 s mellan två läten, samma läte högst en gång per minut, och inga i vila (B14).
- **Inte beslutat:** om Lo ska ha läten, vilka, klangfärg och styrka. Ingen har lyssnat än.
- **Förstärkaren (NS8002) är alltid på.** Om den susar i vila går det inte att stänga av i programvaran. Avstängningsstiftet SD (stift 1) stänger av förstärkaren vid hög nivå. Det står i ett allmänt datablad för 8002-kretsar ("8002 DataSheet V1.0", samma stiftordning), inte i Nsiways eget datablad för NS8002, som inte gick att hämta. I texten ur Waveshares schema ligger SD i samma nät som förstärkarens GND (stift 7). Inte kontrollerat på kortet eller i en läsbar bild av schemat.

### F5 Lo på telefonens rygg (2026-12-14)

En andra kropp för Lo: skärmkortet på baksidan av en MagSafe-powerbank (Linocell, 5000 mAh), så att Lo sitter på telefonens rygg. Idén kommer från produkten Tony (myfriendtony.com). Den var inte släppt 2026-12-14 och har ingen app att undersöka, så förslaget bygger samma slags funktion med öppna standarder i stället för att efterlikna den. Skiss: [ryggskarm-skiss.html](ryggskarm-skiss.html). Dennis valde 2026-12-14 att börja med steg 1, som är gemensamt med skrivbordsroboten.

- **Ansiktet, beteendet och sinnena tas ur `firmware/lo`.** Servona utgår.
- **Notiser, samtal och klocka** kommer över Bluetooth med Apples tjänst för notiser (ANCS), som finns i iPhone och inte kräver någon app. Bluetooth i Arduino-ramverket är inte provat.
- **Fråga och svar** går över Wi-Fi till en tjänst hemma (F1) eller i molnet. En egen app behövs först när frågan ska gå via telefonen utan Wi-Fi.
- **Stegen:** 0 kolla powerbanken utan att öppna den, 1 Lo på kortet, 2 notiser till ansiktet, 3 telefonens rörelse, 4 hållare utanpå powerbanken, 5 fråga och svar, 6 allt i ett skal, 7 egen app. Till och med steg 5 går det utan att öppna powerbanken och utan egen app.
- **Antaget, inte mätt:** powerbankens mått ur Kjells annons, 103 × 67 × 13 mm och 128 g. Skärmkortets djup, 12,3 mm, gör bygget tjockt.
- **Inte beslutat:** om bygget görs, och om det i så fall kommer före eller efter skrivbordsroboten.
