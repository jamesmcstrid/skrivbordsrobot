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
- **Rörelse, två servon:** vridservot sitter upprätt i kroppen och vrider kragen. Kragen bär en gaffel (halvring) runt huvudets undersida som slutar i sidopoddarna. Huvudet hänger mellan poddarna, och lutaxeln går genom dem. Lutservot ligger i bakhuvudet, och via en tryckt axel fäster det i gaffelns vänstra pod (se B9). Höger pod har ett lager. Kroppen rymmer bara ett servo, därför sitter det andra i huvudet.
- **Lagerring** mellan kropp och krage bär huvudets vikt, så att vridservots axel slipper. Kabelbunten går genom gaffeln med en slack slinga.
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

- **Avtagbara poddlock och M3-axelskruv utifrån:** en hel 3D-printad gaffel i PLA går inte att böja isär för att klämma in huvudet. Poddarna får avtagbara ytterlock (eller delbar gaffel). Sedan B9 skjuts en tryckt axel in utifrån i stället för att hornets centrumskruv dras genom podden. Höger podd får en vanlig M3-skruv som sätts in utifrån genom lager eller glidhål i stället för en fast tapp på huvudet.
- **Vridservot vrids 90 grader i kroppen:** på MG90S sitter axeln förskjuten (ca 6 mm från ena änden, 17 mm från andra) plus kabelutgång på sidan. Långsidan går framåt-bakåt. Rättat i B9: med flänsar räcker inte den smala kroppen, den blir cirka 38 × 38 mm.
- **Kabelväg bredvid axeln:** vridservots axel är massiv, så kabelbunten dras bredvid axeln genom en bågformad slits i kragen. I huvudet leds kabeln ut nära lutaxeln (vid höger podd) och längs gaffelarmen för minsta möjliga böjning. Bunten är en färdig servoförlängningskabel (5 V, GND och vridservots signal), som är mjuk och inte har långa plastkontakter mitt i leden. Lutservot sitter bredvid kortet i huvudet och kopplas direkt till J9 utan att passera någon led.
- **Pekskärm och balans:** lagerringen mellan krage och kropp får en styrkant (fläns) som tar upp sidobrytning när man trycker på skärmen. Sockeln görs högre (ca 14 till 16 mm) och förlängs något bakåt med extra vikt så roboten inte tippar bakåt. Huvudets lutaxel läggs nära tyngdpunkten (lutservot i bakhuvudet balanserar skärm och glas fram) för att minska surr och glapp från MG90S.
- **Servicelucka för flashning och 5 V-skydd (luckan ersatt av OTA i B9):** bakhuvudet får en liten lucka eller öppning för kortets egen USB-C och åtkomst till BOOT/RESET så firmware kan flashas utan att skruva isär huvudet. Koppla aldrig in datorns USB-C i huvudet samtidigt som väggadaptern matar 5 V i sockeln förrän schemat bekräftat skydd mot bakström (eller fysisk brytare/Schottky-diod sitter på plats).
- **Wago 221-klämmor i sockeln:** den beställda 170-håls kopplingsplattan används bara på labbänken. I sockeln byts den mot Wago 221-klämmor tillsammans med elektrolytkondensatorn: lägre bygghöjd, lödfritt och stadigare kontakt för servoströmmen så ESP32:n inte startar om.
- **Lödfritt (2026-12-02):** inget elektroniskt lödas. USB-C-uttaget har skruvplint. 5 V och GND fördelas i Wago 221-klämmor, där även kondensatorn och en eventuell diod kläms. Servokablar kapas, skalas och kläms i Wago. J9 nås med bygelkablar 1,27 till 2,54 mm, och servokontakterna trycks på hanänden. Wago 221 är gjord för ledare från cirka 0,2 mm², och servokablar är tunnare (cirka 26 AWG), så den skalade änden viks dubbelt innan den kläms. Lödkolven används bara för smältinsatserna.
- **Ljud och Wi-Fi i huvudet:** öppningar för mikrofon och högtalare placeras i huvudets skal där komponenterna sitter på 1.46-kortet, inte i de stillastående poddarna. Lämna några millimeter luft mellan lutservots metalldelar och kortets Wi-Fi-antenn, och pausa servorörelser i firmware under läget "Lyssnar".

## B9 Teknisk kontroll med riktiga mått (2026-12-02)

Källor: Waveshares måttritning för versionen med skyddsglas ([docs.waveshare.com](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.46)) och kortets schema ([GitHub](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.46/blob/main/hardware/schematic/ESP32-S3-Touch-LCD-1.46-Schematic.pdf)). Waveshare har mätt för hand, så måtten bekräftas med skjutmått när kortet kommit.

**Kortet:**

- Glas Ø 44,77 mm, synlig skärm Ø 36,96 mm, djup 12,3 mm från glasets framsida till komponenterna på baksidan.
- Tre M2-hål. De två nedre sitter 23,54 mm isär. USB-C pekar nedåt. J9 har hanstift.
- Högtalare och mikrofon sitter på baksidan, antennen i överkanten.
- Med ring runt glaset blir huvudet cirka Ø 60 mm och kroppen cirka 37,5 mm bred (1,6 gånger).

**Ström:** J9 stift 1 sitter direkt på samma 5 V som USB-C (nätet USB_5V), utan diod. Sockelns 5 V matar servona direkt och kortet genom en Schottky-diod till J9 stift 1. Dioden kläms i Wago. Då kan datorn sitta i samtidigt utan att två 5 V-källor krockar.

**Ändringar:**

- **Lutservot sitter i mitten bakom kortet.** Ute vid sidoväggen kolliderar det med den runda bakdelen. Servot ligger med långsidan framåt-bakåt, och axeln hamnar cirka 20 mm bakom glaset. En tryckt axel på cirka 15 mm går från hornet ut genom huvudets vägg till vänster podd och skruvas fast där. Hornet är enarmat och pekar bakåt, så att det går fritt från kortet. Det ger cirka 5 mm marginal mot bakskalet och behåller den runda formen.
- **Kroppen blir cirka 38 × 38 mm.** MG90S är 32,2 mm med flänsar, och axeln sitter cirka 6 mm från ena änden. Servot ligger med långsidan framåt-bakåt, och axeln hamnar 5,5 mm bakom kroppens mitt, rakt under huvudet. Det syns inte framifrån, och kroppen får en liten mage. Det rättar B8.
- **Rumpan står på sockeln.** Kroppens undersida är plan och står direkt på sockelplattan, och benen ligger framför på plattan. Vikten går rakt ner i stället för genom benen som hävarmar. Kroppen printas då också på sin plana undersida.
- **Tippning:** ett tryck på skärmen sker cirka 9 cm upp. Utan vikt välter roboten redan under 1 N. Cirka 250 g stål i sockeln, sockeln minst 5 cm bakom vridaxeln och gummifötter ger ungefär 2 N. Vikterna är uppskattade.
- **Gaffelns glapp:** huvudets nederkant sjunker cirka 1,5 mm vid 18 graders lutning. Halvringens insida ligger 4 mm från huvudet.
- **Hållkraft:** ett hårt tryck i skärmkanten ger ungefär en femtedel av vad MG90S klarar.

**Förenklingar för utskrift och montering:**

- **Ingen servicelucka.** Första flashningen görs på bänken, sedan uppdateras roboten via Wi-Fi (OTA). Huvudet tas bara isär om något går fel. Det ersätter serviceluckan i B8.
- **Inga stöd:** frontringen printas med framsidan ned, bakskalet med öppningen ned, gaffeln platt, kragen stående, kroppen i ett stycke stående (servot sänks ned ovanifrån), och sockeln upp och ned med lock under. Gaffel och krage blir två delar som skruvas ihop.
- **Få skruvtyper:** M2 överallt och en M3 på bärsidan.
- **Kortet** skruvas i sina tre M2-hål på piggar i frontringen. Bakskalet hålls med tre M2.
- **Huvudet har inget som sticker ut på sidorna.** Det sätts mellan gaffelarmarna, och den tryckta axeln och M3-skruven skjuts in utifrån.
- **Wago och kondensator även i huvudet,** eftersom lutservot sitter där.
- **Kabelrännor** i gaffeln och kragen ritas in från början.

**Ordning:** mät servona (2 dec), mät och väg kortet (3 dec), testbit för skrivarens tolerans när Dennis säger till, sedan skelettet i build123d.

## Öppna beslut

- Bekräfta stift 1 på J9 mot märkningen på kortet när det kommit (3 dec).
- Mät servona med skjutmått: kropp, flänsar, var axeln sitter och hornen (2 dec).
- Kontrollera om högtalaren följer med i paketet och mät exakt placering av mikrofon, högtalare och Wi-Fi-antenn på kortet.
- Bekräfta Waveshares mått med skjutmått (glas 44,77 mm, djup 12,3 mm, hålbilden) och att lutservot ryms i mitten bakom kortet med luft till antennen.
- Väg kortet och en provprintad skalhalva för att bekräfta att MG90S klarar huvudets vikt och att tyngdpunkten hamnar nära lutaxeln.
- Lås kroppens mått (cirka 38 × 38 mm) och poddarnas storlek (för den tryckta axeln, avtagbara lock och M3-skruven) när servon och kort är uppmätta.
- Prova testbiten (`hardware/skal/testbit_v2.stl`): servofack, M2-hål, insatshål och glasets fördjupning. Välj håldiametrar efter resultatet.
- Servoskruvarna får gå direkt i plasten: hålen sitter 27,0 mm isär och en insats får inte plats mellan hålet och facket (mindre än 0,5 mm vägg). Bekräftas med testbiten.
- Kabelskåran i testbit v1 överlappade höger servoskruvhål och är borttagen i v2. Ny skåra ritas när kabeluttaget är mätt.
- Väg den hopsatta roboten och prova tippning med ett fingertryck.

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
