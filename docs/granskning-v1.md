# Granskning inför Lo v1

Skriven 2026-12-03 utifrån [prompt-v1-fardig.md](prompt-v1-fardig.md). Målet är en robot som blir klar och fungerar varje dag, inte en mer avancerad robot. Besluten som följer av granskningen står som B10 till B18 i [decisions.md](decisions.md). Checklistan för färdig står i [fardig-v1.md](fardig-v1.md).

## Läget

**Provat på riktig hårdvara:**

- Två servon går att styra från WROOM-kortet. Mittläge L 99 och V 101 med hornen som de sitter nu.
- Ett servo är mätt med skjutmått ([matt.md](matt.md)).

**Bara ritat, kompilerat eller läst:**

- Displaytestet kompilerar men är inte kört på kortet. (Kört och godkänt 2026-12-03 med v2, se byggloggen.)
- Testbiten är ritad men inte printad.
- Kortets mått kommer från Waveshares ritning. Kortet är inte mätt eller vägt.
- Alla vikter, tippkrafter och balansen i huvudet är uppskattade.
- Skelettet och skalet är inte ritade i CAD. Allt om lutaxeln, gaffeln och vridleden bygger på skissen.

**Kontrollerat i den här granskningen:** Waveshares schema (`ESP32-S3-Touch-LCD-1.46-Schematic.pdf`, hämtat 2026-12-03) är läst på nytt för 5 V-vägen, J9 och rörelsesensorn. Stifttabellen i [bom.md](bom.md) stämmer med schemat.

Siffror märkta "uppskattat" är räknade på antagna vikter och mått. De är till för att välja riktning, inte för att låsa mått.

## Ändrat sedan sammanfattningen i chatten

Tre saker blev annorlunda när de räknades igenom:

1. **Lutaxeln:** jag föreslog att dela huvudets skal i lutaxelns plan. En hålig axel löser samma problem utan att skalet ändras, och huvudet går då att ta loss utan att öppnas. Delat skal står kvar som reservlösning (fråga 3).
2. **Klossen:** i stället för en kloss på lutservots plats sitter det riktiga servot på plats från början, låst med en skruv. Då byggs inget om när lutningen kopplas in (fråga 2).
3. **Viloläget:** 10 grader uppåt i stället för 15, eftersom bara 18 grader är kontrollerat mot gaffeln (fråga 1).

## Del 1: Granskning av konceptet

### 1. Ska huvudet röra sig så här?

**Rekommendation: ja, vrid och lut med två servon är rätt. Lägga huvudet på sned görs på skärmen.**

| Rörelse | Görs av | Omfång | Varför |
|---|---|---|---|
| Vrida (sida till sida) | Servo | ±40° | Ändrar vart skärmen pekar. Det går inte att låtsas på en skärm för den som sitter snett framför |
| Luta (nicka) | Servo | -5° till +18°, vila +10° | Samma skäl. Lo står under ögonhöjd och behöver titta upp |
| Lägga på sned | Skärmen | ±12° | Skärmen är rund, så ett roterat ansikte ser ut som ett huvud på sned. Ingen del behövs |
| Blick | Skärmen | Motsvarar ungefär ±15° | Ögonen rör sig direkt och tyst |
| Andas, småröra sig | Skärmen | 2 till 3 bildpunkter | Mindre rörelser än ungefär 0,5° klarar servot ändå inte (se nedan) |

- **Blicken leder.** Ögonen flyttar sig direkt. Huvudet startar 150 till 250 ms senare och tar ungefär 60 % av vinkeln. Resten står ögonen för. Då räcker små och långsamma servorörelser.
- **Lutningens nolla** är när skärmen står lodrät. Från skärmen på cirka 9 cm höjd till ögon 40 cm över bordet på 65 cm avstånd är vinkeln ungefär 25° uppåt (uppskattat). Därför vilar huvudet på +10°, och "tittar på dig" är +18°. B9 har bara kontrollerat 18° mot gaffeln. Om CAD visar att +25° går fritt höjs gränsen.
- **Fart:** vridning högst 60° per sekund, oftast 30. Lutning högst 40° per sekund. Servot klarar tio gånger mer, så marginalen är stor. Långsamt ger också lägre ström och mindre ljud.
- **Gräns för hur mjukt det kan bli:** ett MG90S reagerar först när pulsen ändras ungefär 5 mikrosekunder, vilket är cirka 0,5°. Mycket långsamma rörelser syns därför som små steg. Huvudet rörs inte långsammare än cirka 10° per sekund. Allt som är långsammare eller mindre görs på skärmen.
- **Ansiktet ritas med vinkeln inräknad.** Ögonens och munnens lägen räknas om för varje bild. Att vrida en färdig bild på 412 × 412 punkter är för tungt för processorn.

Knyter till förslag 1: håller.

### 2. Behövs lutningen i första versionen?

**Rekommendation: lutningen ska med i v1, men den kopplas in i en egen etapp. Lutservot sitter på plats från början, låst med en skruv.**

- Bara vridning ger en robot som fungerar tidigare, och varje axel felsöks för sig. Det är rätt ordning för en första robot.
- Lutningen behövs ändå i v1, eftersom nickningen är den rörelse som gör att Lo ser upp på en.
- **En kloss på servots plats håller inte fullt ut.** Den måste ha servots form, vikt och axel, annars ändras balansen och axeln måste ritas två gånger. Enklare: servot, hornet och axeln monteras direkt. En M2-skruv genom gaffelns botten in i huvudets undersida låser huvudet på +10°. Det är ett transportlås som får finnas kvar i v1.
- När lutningen kopplas in tas skruven bort och servokontakten sätts i. Inget ritas om, inget byggs om, och lutaxeln har redan provats för hand.

Knyter till förslag 2: delvis. Etappen håller, klossen byts mot ett lås.

### 3. Lutaxeln

**Rekommendation: nuvarande lösning är nästan rätt men går inte att montera som den är beskriven. Byt till en hålig axel, flytta insatsen till podden och ta bort poddlocken.**

Det som kan gå fel i B9:

| Risk | Varför | Åtgärd |
|---|---|---|
| Axeln ska träffa hornet inne i ett stängt huvud | Byggordningen stänger bakskalet innan axeln skjuts in | Hålig axel, se nedan |
| Oklart hur axeln greppar hornet | Hornet är 19,5 mm långt, men axeln måste gå genom ett hål i podden | Hornet kapas och pressas in i axelns ände |
| Glapp mellan horn och axel | 0,15 mm spel 5 mm från mitten ger nästan 2° glapp i huvudet | Presspassning eller en droppe lim |
| Axeln bryts mellan lagren | En stående utskrift har lagren tvärs över axeln | Axeln printas liggande |
| Höger skruv gängar ur sig | En skruv som sitter i huvudet vrids varje gång huvudet lutar | Insatsen sitter i podden, skruvens spets är tapp |
| Servots axel bär huvudets vikt snett | Servot sitter 15 mm in från väggen | Hålet i huvudets vägg är lagret, servot ger bara vridkraft |

**Hålig axel:**

- Ett enarmat horn kapas till ungefär 6 mm från mitten och pressas in i en ficka i axelns inre ände. Hornets kuggar är det enda som passar på servots räfflade axel. Kuggar i den storleken går inte att printa.
- Axeln har ett hål rakt igenom, cirka 4,5 mm. Den skjuts in utifrån genom vänster podd och huvudets vägg tills hornet glider på servoaxeln. Hålet i väggen styr den rätt.
- Hornets centrumskruv dras utifrån, genom axeln, med en liten skruvmejsel. Huvudet kan alltså vara stängt.
- Axeln låses i podden med en M2-skruv från sidan, eller med en plan yta (D-form) som hindrar den från att snurra.
- Ytterdiameter cirka 10 till 12 mm. Det bestämmer hur stor podden måste vara.
- Det finns flera horn per servo och två servon i reserv, så ett kapat horn kostar inget.

**Höger sida:** en M2-skruv på 16 till 20 mm ur satsen skruvas utifrån genom en M2-insats i podden. Spetsen sticker in 4 till 5 mm i ett 2,2 mm hål i huvudets vägg. Skruven står still mot podden, så den gängar inte ur sig. M3-skruven och lagret behövs inte. Väggen i huvudet görs så tjock (minst 4 mm) att hålet kan borras upp till M3 om tappen visar sig för klen.

**Poddlocken utgår.** Kvar blir två små hål i poddarnas utsidor. De kan täckas med en tryckt plugg, men det är finish.

**Reservlösning:** om hålig axel inte går att få glappfri delas huvudets skal i lutaxelns plan, så att axeln kan skruvas i hornet bakifrån med huvudet öppet. Det ger en synlig skarv längre bak och sämre lager, därför är det andrahandsvalet.

**Alternativ som valts bort:** lutservot ute vid sidoväggen (krockar med den runda bakdelen enligt B9) och lutservot i podden (podden blir större än kroppen tål, B7).

Knyter till förslag 3: håller.

### 4. Vridleden

**Rekommendation: vikten vilar på servoaxeln. Ringen blir en styrning som bara tar sidotryck. Inga mekaniska stopp.**

- **Två saker kan inte bära samma vikt samtidigt.** Hornet sitter på en bestämd höjd på servoaxeln. Är ringen 0,3 mm för hög bottnar inte hornet. Är den för låg bär den inget. I praktiken bär antingen ringen eller axeln, och vilken det blir avgörs av utskriftens tolerans.
- **Servoaxeln klarar vikten.** Huvud, gaffel och krage väger cirka 100 g (uppskattat), alltså 1 N rakt ner. Det är lite för ett servo med metallkugghjul.
- **Det servoaxeln inte tål är sidotryck.** Ett fingertryck på 2 N, 5 cm över kragen, ger 0,1 Nm som försöker bända axeln. Det tar ringen.
- **Ringen ritas med spel:** cirka 0,3 mm uppåt och nedåt och 0,2 mm åt sidorna. Då rör den inget i vanliga fall. Plast som glider mot plast under last ger ryckiga långsamma rörelser, och det slipper vi.
- **Inga mekaniska stopp.** Servot kan ändå bara vrida ungefär ett halvt varv, så kabeln kan inte snurras upp. Ett stopp inom servots område är precis det som får ett servo att stå och trycka och bli varmt.
- **Två skydd i stället:** gränser i mjukvaran (±45°, programmet använder ±40°), och en kabelslinga som räcker till ±90°. Då sliter inte ens ett programfel av kabeln.
- **Blockerat huvud:** håller någon fast huvudet står servot och trycker. Servona släpps när rörelsen är klar (fråga 8), så det varar högst ett par sekunder.

### 5. Kablar genom lederna

**Ändrat av B21 (se tillägget sist): två kablar med fem ledare går genom lederna. Slingor, dragavlastning och längd gäller som de står här.**

**Rekommendation: tre ledare, som redan valt. Det går inte att minska. Slingorna och dragavlastningen är det som avgör hållbarheten.**

Genom både vridleden och lutleden går samma tre ledare i en servoförlängningskabel:

| Ledare | Från | Till | Ström |
|---|---|---|---|
| 5 V (röd) | Sockeln | Huvudet | Högst cirka 1,1 A (lutservo och kort, uppskattat) |
| GND (brun) | Sockeln | Huvudet | Samma |
| Signal till vridservot (orange) | Huvudet (J9) | Sockeln | Försumbar |

Kortet sitter i huvudet och strömmen kommer in i sockeln, så två ledare behövs för ström. Vridservot sitter i kroppen, så dess signal måste ner. Färre än tre går inte. Lutservot kopplas inne i huvudet och passerar ingen led.

**Slingor:**

- **Vridleden:** kabeln går genom slitsen ungefär 12 mm från vridaxeln. Vid ±90° flyttar sig kabeln cirka 19 mm åt varje håll. En fri slinga på cirka 60 mm mellan två fästpunkter räcker, och böjen blir aldrig snävare än 10 mm.
- **Lutleden:** kabeln går in i huvudet nära lutaxeln. Vid ±18° rör den sig bara 1 till 2 mm. En mjuk slinga på 20 till 30 mm räcker.
- **Mjuk slinga är viktigt för balansen också.** Huvudets obalans är så liten (fråga 8) att en styv kabel kan dra mer än tyngden.

**Dragavlastning:** kabeln kläms fast i en tryckt klämma med en M2-skruv på båda sidor om varje led. Wago-klämmor och kontakter ska aldrig ta emot rörelsen.

**Längd:** vägen från sockeln till huvudet är ungefär 29 cm med slingor (uppskattat ur skissen). En kabel på 30 cm är för snålt. Köp 45 till 50 cm och lägg överskottet i sockeln. Längden låses när skelettet är printat.

**Hålen** i huvudets vägg och genom kroppen görs minst 8 × 3,5 mm, så att kontakten går igenom och kabeln kan bytas utan att klippas.

Knyter till förslag 3: håller.

### 6. Ström

**Ändrat av B21 (se tillägget sist): dioden sitter i sockeln, och schemat nedan är ersatt av schemat i tillägget. Det schemat visar om kortet, regeln om dator och vägg, marginalen och diodtypen gäller som de står här.**

**Rekommendation: dioden flyttas till huvudet, kondensatorn i huvudet utgår, och dator och vägg kopplas inte in samtidigt.**

**Det schemat visar:**

- USB-C-kontaktens 5 V, J9 stift 1 och laddkretsens ingång sitter på samma ledning (nätet USB_5V). Det finns ingen diod eller säkring mellan dem.
- Efter den ledningen sitter en diod på kortet (D3, MBR230) före spänningsregulatorn (U4, MP1605, 2,3 till 5,5 V in, högst 2 A ut).
- J9 stift 2 är batteriledningen (BAT), alldeles bredvid stift 1. **5 V på stift 2 kan skada kortet.** Det är det farligaste kopplingsfelet i hela bygget.
- Inget på kortets 5 V-väg begränsar strömmen till kortet. Servoströmmen går aldrig genom kortet i schemat nedan.

**En Schottky-diod** släpper fram ström åt ett håll och tappar ungefär 0,3 till 0,4 V på vägen.

**Varför dioden flyttas:** B9 har dioden i sockeln. Då behövs antingen fyra ledare genom lederna (rå 5 V till lutservot och diodad 5 V till kortet), eller så får lutservot sin ström efter dioden. Med dioden i huvudet räcker tre ledare, och lutservot får rå 5 V.

**Dioden skyddar bara åt ett håll:**

| Inkopplat | Vad händer |
|---|---|
| Bara väggen | Servona får 5 V direkt. Kortet får cirka 4,6 V genom dioden. Normalfallet |
| Bara datorn | Kortet går. Dioden spärrar, så servona är strömlösa och datorns USB-port slipper servoströmmen. Bra för felsökning |
| Båda | Väggens 5 V ligger genom dioden direkt på datorns USB-port. Så länge datorn är igång händer inget märkbart. Är datorn avstängd eller i vila matas dess port baklänges, och det ska en USB-port inte utsättas för |

B9 skrev att datorn kan sitta i samtidigt. Det stämmer alltså inte helt. **Regeln blir: dra ur väggen innan datorn kopplas in.** Efter första flashningen behövs datorn bara om OTA har gått sönder.

**Kopplingsschema, ledare för ledare (ersatt av schemat i tillägget, B21):**

```
VÄGG              SOCKEL                              HUVUD

USB-laddare       USB-C-uttag med skruvplint
5 V, minst 2 A
                  (+) ── S1 "5 V"  ─┬─ kondensator +
                         5-polig    ├─ vridservo röd
                                    └─ röd ══ genom lederna ══ röd ── H1 "5 V rå" ─┬─ lutservo röd
                                                                      3-polig      └─ diod, änden utan ring
                                                                                        │
                                                                                      diod
                                                                                        │ änden med ring
                                                                                   H3 "5 V kort"
                                                                                   2-polig
                                                                                        └─ J9 stift 1

                  (−) ── S2 "GND"  ─┬─ kondensator −
                         5-polig    ├─ vridservo brun
                                    └─ brun ═ genom lederna ══ brun ─ H2 "GND" ───┬─ lutservo brun
                                                                      3-polig     └─ J9 stift 3

                  vridservo orange ── orange ═ genom lederna ═ orange ──────────── J9 stift 18 (GPIO12)
                                                               lutservo orange ─── J9 stift 20 (GPIO13)
```

S1, S2, H1, H2 och H3 är Wago 221-klämmor. Färgerna är de vanliga på servokablar. Kontrollera mot de egna servona.

| Nr | Ledare | Från | Till | Kommentar |
|---|---|---|---|---|
| 1 | 5 V in | USB-C-uttag + | S1 | Kort bit kabel, se nedan |
| 2 | GND in | USB-C-uttag − | S2 | |
| 3 | Kondensator + | S1 | | Långa benet |
| 4 | Kondensator − | S2 | | Benet vid randen. **Felvänd kondensator kan spricka** |
| 5 | Vridservo röd | S1 | | Via förlängningskabelns hankontakt |
| 6 | Vridservo brun | S2 | | Samma |
| 7 | Röd genom lederna | S1 | H1 | |
| 8 | Brun genom lederna | S2 | H2 | |
| 9 | Orange genom lederna | Vridservots kontakt | J9 stift 18 | Oklippt hela vägen |
| 10 | Lutservo röd | H1 | | |
| 11 | Lutservo brun | H2 | | |
| 12 | Lutservo orange | Lutservots kontakt | J9 stift 20 | |
| 13 | Diod | H1 | H3 | Ringen på dioden mot H3 |
| 14 | 5 V till kortet | H3 | J9 stift 1 | Bygelkabel |
| 15 | GND till kortet | H2 | J9 stift 3 | Bygelkabel |

**Så byggs det utan lödning:**

- **I sockeln:** vridservots kontakt sätts i förlängningskabelns hanände. Kabelns röda och bruna ledare klipps ungefär 6 cm från den änden. De fyra ändarna kläms i S1 och S2. Den orange ledaren klipps inte. Vridservot går då att byta genom att dra ur en kontakt.
- **I huvudet:** förlängningskabelns honände och lutservots kontakt behåller sina kontakter. I varje kontakt sätts tre stift: signalen kommer från en bygelkabel till J9, och röd och brun kommer från en halv dupontkabel (hane) vars andra ände skalas och kläms i H1 respektive H2.
- **Ledare 1 och 2** görs av en bit av reservförlängningskabeln. Den är kort, så den tunna ledaren klarar strömmen.
- **Tunna ledare i Wago:** skala 11 mm, vik dubbelt, tvinna och dra i ledaren efteråt. Bygel- och dupontkablar är tunnare än Wago är gjord för. Det här är den osäkraste delen av kopplingen och provas på bordet i etapp 3 innan något byggs in. Lossnar stiften ur kontakterna säkras de med tejp.

**Behövs Wago och kondensator i huvudet?**

- **Wago: ja, tre stycken** (två 3-poliga och en 2-polig). (Ersatt av B21: en 2-polig.) Det är trångt och måste ritas in i CAD innan det låses. En 3-polig är ungefär 2 × 2 × 1 cm (ungefärligt, mäts när de kommit).
- **Kondensator i huvudet: nej.** Kabeln upp till huvudet har cirka 0,1 ohm fram och tillbaka (50 cm, 0,13 mm²). Vid 0,7 A tappar den under 0,1 V. Det gör ingen skillnad. Skulle kortet starta om vid snabba lutningar i etapp 5 kläms en kondensator i H1 och H2 då.
- **Kondensator i sockeln: ja, en.** Laddkabeln från väggen kan tappa 0,3 till 0,6 V när båda servona startar samtidigt. Kondensatorn jämnar ut de korta topparna.

**Marginal:** kortet går så länge 5 V vid J9 håller sig över ungefär 3,9 V (uppskattat ur schemat: 3,3 V ut, cirka 0,3 V över regulatorn och 0,3 V över D3). Med dioden får kortet cirka 4,6 V. Det finns alltså 0,7 V att ta av.

**Nätdel och kabel:** två servon som tar i för fullt drar cirka 1,4 A (0,7 A var enligt vanliga datablad för MG90S, inte mätt), och kortet högst 0,5 A. En laddare på minst 2 A räcker. Kabeln ska vara kort och tjock, högst 1 m och gärna märkt 3 A.

**Diodtyp:** 1N5819 eller 1N5822, som har ben. SS34, som stod i inköpslistan, är ytmonterad och saknar ben. Den går inte att klämma.

Knyter till förslag 6: håller.

### 7. Pekskärmen och tippning

**Rekommendation: Lo reagerar på lätt beröring, så ingen behöver trycka. 250 g stål räcker om det läggs långt fram i sockeln och plattan förlängs 1 cm bakåt.**

- **Pekytan känner fingret utan kraft.** Lo reagerar när fingret landar, inte när det trycker. Inga knappar på skärmen som inbjuder till hårda tryck. Två gester räcker: ett kort tryck och en strykning eller ett finger som ligger kvar.
- **Vid beröring håller servona emot.** Är de släppta kopplas de in när fingret landar. Huvudet känns då fast, och servot klarar ett hårt tryck i skärmkanten med fem gångers marginal (B9).

**Tippning bakåt, uppskattat** (250 g stål, övriga delar 175 g, tryck 9 cm upp):

| Fall | Stålets mitt till bakkanten | Tippar vid |
|---|---|---|
| Som B9: stålet mitt i sockeln, plattan 5 cm bakom vridaxeln | 40 mm | cirka 2,0 N |
| Stålet i sockelns främre halva | 65 mm | cirka 2,7 N |
| Dessutom plattan 6 cm bakom vridaxeln | 75 mm | cirka 3,2 N |

- Ett lätt tryck på en pekskärm är 0,3 till 1 N. Ett bestämt tryck är 1 till 3 N. 3 N räcker alltså, 2 N är på gränsen.
- **Avståndet är gratis, vikten är inte det.** Roboten tippar runt sockelns bakkant, så varje gram hjälper mest långt fram. Stålet läggs under benen, inte bakom kroppen.
- Mer stål behövs inte. Mer vikt i huvudet, till exempel motvikter, gör tippningen värre.
- Gummifötterna gör att Lo börjar glida vid ungefär samma kraft som den tippar, cirka 3 N. Det är bra: den glider hellre än välter.
- Siffrorna provas med snöre och muttrar i etapp 4.

### 8. Tyst i vila

**Rekommendation: servona släpps när Lo står still, om bänkprovet visar att kugghjulen håller. Huvudet balanseras genom var delarna sitter, inte med motvikter.**

**Balansen, uppskattad** (alla vikter är gissade och ska vägas):

| Del | Vikt | Läge mot lutaxeln | Vrider |
|---|---|---|---|
| Kort med glas | 25 g | 14 mm framför | 350 framåt |
| Frontring | 10 g | 15 mm framför | 150 framåt |
| Lutservo | 13 g | 5 mm bakom | 65 bakåt |
| Bakskal | 15 g | 12 mm bakom | 180 bakåt |
| Wago, diod, kablar | 8 g | 10 mm bakom | 80 bakåt |

Summan är cirka 175 gram-millimeter framåt på ett huvud på cirka 70 till 80 g. Tyngdpunkten hamnar då ungefär 2 mm framför axeln. Det ger en vridkraft på cirka 0,002 Nm, ungefär 1 % av vad servot orkar. Huvudet är alltså nästan balanserat redan, om gissningarna håller. (Uppdaterat i tillägget efter B20 och B21: cirka 240 gram-millimeter, och gränsen i bänkprovet blir 90 g.)

- **Balansen justeras med Wago-klämmorna.** De är de enda delarna som går att flytta fritt. De läggs lågt och bakom axeln.
- **Utan puls håller bara kugghjulens friktion.** Hur mycket den håller är inte känt och provas i etapp 1: dra ur signalkabeln, häng en vikt i hornets yttersta hål (14 mm från mitten) och öka tills hornet ger sig.
  - Håller hornet 60 g räcker det mot obalansen med fem gångers marginal.
  - Håller det 150 g tål huvudet också ett lätt fingertryck utan ström.
- **Släppa och ta tillbaka utan ryck:** gå till viloläget, vänta 0,3 sekunder, sluta skicka puls. Innan pulsen kommer tillbaka läses huvudets verkliga lutning från rörelsesensorn, och första pulsen läggs där huvudet står.
- **Om bänkprovet misslyckas** (hornet ger sig för lätt, eller servot rycker när pulsen kommer tillbaka) hålls servona i stället, och rörelserna görs så sällan att surret inte stör. Det avgörs med mätning, inte i förväg.

Knyter till förslag 4: delvis. Balansen är rätt mål. Att släppa servona beror mer på kugghjulens friktion än på balansen.

### 9. Delarna vi har men inte använder

**Rekommendation: rörelsesensorn används för knuff, lyft, vält och start utan ryck. Den styr inte servona.**

Sensorn är en QMI8658C. Den sitter på samma I2C-buss som pekytan (GPIO10 och GPIO11). Avbrottsledningarna går via I/O-expandern, så enklast är att läsa den 50 till 100 gånger per sekund. Waveshare har en drivrutin i samma exempel som skärmdrivrutinerna kommer från.

| Användning | Går det? | Hur |
|---|---|---|
| Huvudets verkliga lutning | Ja, i vila, på 1 till 2° när | Tyngdkraftens riktning |
| Start utan ryck | Ja | Läs lutningen innan första pulsen |
| Upptäcka att hornet har hoppat en kugg | Ja | Jämför beordrad och mätt lutning efter en rörelse |
| Knuff | Ja, när servona står still | Kraften avviker från 1 g |
| Lyft | Ja | Kraften ändras länge och huvudet vrids |
| Vält | Ja | Tyngdkraften pekar mer än 45° fel i en halv sekund: servona stoppas |
| Huvudets vridning | Nej | Tyngdkraften ändras inte av vridning, och sensorn saknar kompass |
| Reglera servona | Nej | Servot har redan egen reglering. Två regleringar i rad börjar lätt svänga |

Huvudets egna rörelser ser ut som knuffar för sensorn. Knuff och lyft läses därför bara när servona står still.

Knyter till förslag 5: delvis.

### 10. Laga och ta isär

**Rekommendation: båda servona ska gå att byta utan att något klipps eller bryts. Det går med den håliga axeln och kontakterna i fråga 6.**

Verktyg: en insexnyckel 1,5 mm för alla M2-skruvar och en liten krysspårmejsel för servonas centrumskruvar (troligen krysspår, kontrolleras i etapp 1).

| Steg | Vad | Skruvar |
|---|---|---|
| 1 | Dra ur strömmen | |
| 2 | Bakskalet av | 3 × M2 |
| 3 | Dra ur de två kablarna från kroppen inne i huvudet (B21, B26) | |
| 4 | Lossa centrumskruven genom den håliga axeln och dra ut axeln | 1 centrumskruv, 1 × M2 |
| 5 | Skruva ut tappen i höger podd. Huvudet är loss | 1 × M2 |
| 6 | **Byta lutservo:** dra ur kontakten, lossa servot | 2 × M2 |
| 7 | Lossa vridservots centrumskruv genom hålet i kragen. Krage och gaffel lyfts av | 1 centrumskruv |
| 8 | Dra ur vridservots kontakt. Den ligger i kroppen bredvid servot, med skarvarna (B26). Hur den nås är inte ritat. Ligger den i plattans bakre springa, som är reserven i B26: plattans lock av först (undersidan) | M2, om locket skruvas av |
| 9 | **Byta vridservo:** lossa servot och lyft det uppåt | 2 × M2 |

Krav som följer av det här: kragen får ett hål ovanför vridservots centrumskruv, hålen för kabeln är stora nog för kontakten, och inget limmas utom hornet i axeln.

Efter ett servobyte gäller inte det gamla mittläget. Det mäts om (se del 5).

## Del 2: Inköpslistan

| Rad | Märkning | Motivering |
|---|---|---|
| USB-C-nätdel 5 V 3 A | **Finns hemma** | En vanlig USB-laddare på minst 2 A räcker (fråga 6), med en kort tjock kabel |
| USB-C-uttag med skruvplint | **Behövs i v1** | Utan det hänger en fast kabel ut ur sockeln. Tills det kommit går det att klippa en USB-kabel och klämma ledarna i Wago på bordet. (Ersatt av B22: den avklippta kabeln blir den färdiga lösningen.) |
| Wago 221 | **Behövs i v1** | Fem används: två 5-poliga, två 3-poliga, en 2-polig. Utan dem måste det lödas |
| Elektrolytkondensator | **Behövs i v1, en i stället för två. Finns hemma** | Utan den kan kortet starta om när båda servona startar. Den i huvudet utgår (fråga 6) |
| Servoförlängningskabel | **Behövs i v1** | En i roboten, en i reserv som också ger kopplingstråd. 45 till 50 cm i stället för 20 till 30 |
| Bygelkablar 1,27 till 2,54 mm | **Behövs i v1** | Fyra används (J9 stift 1, 3, 18, 20). Utan dem nås inte J9 |
| Stiftlist hane 2,54 mm | **Skjuts upp** | Labbänken klarar sig med dupontkablarna som finns |
| M3-skruv och lager | **Kan ersättas** | En M2-skruv ur satsen blir tapp (fråga 3) |
| Schottky-diod | **Behövs i v1** | 1N5819 eller 1N5822 med ben, inte SS34. Utan den driver datorn servona genom kortet |
| Stålvikt cirka 250 g | **Finns hemma** | Muttrar, brickor, skruv eller annat stål |
| Gummifötter | **Finns hemma** | Möbeltassar eller liknande |
| Dupontkablar | **Finns** | Två hane-hane går åt till huvudet |

**En beställning, fyra rader** (USB-C-uttaget utgår, B22): Wago 221 i blandad förpackning, tre servoförlängningskablar (ändrat av B21), bygelkablar till J9 och två dioder. Kondensatorn finns hemma.

**Finns hemma enligt Dennis (2026-12-03):** USB-laddare på minst 2 A med kort kabel, cirka 250 g stål, gummifötter, multimeter och superlim. Multimetern är inte en del av roboten, men den gör det säkert att hitta stift 1 på J9 och att kontrollera 5 V innan kortet kopplas in. Superlimmet håller hornet i axeln om presspassningen glappar.

## Del 3: Färdig

Checklistan står i [fardig-v1.md](fardig-v1.md). Ändringar mot förslaget:

- "Utan ryck" är omskrivet till något som går att mäta. Ett servo kan rycka till lite när det får ström, och det går inte att programmera bort.
- "En insexnyckel" blev en insexnyckel och en liten mejsel, eftersom servonas centrumskruvar har krysspår.
- "Tyst" har fått ett avstånd.
- Lagt till: Lo klarar att strömmen dras ur när som helst, och ingenting i v1 kräver att datorn och väggen sitter i samtidigt.

## Del 4: Byggplan i etapper

Sex etapper. Varje etapp är en kväll, med utskrifter som får gå för sig själva. Mellan etapp 3 och 4 ritar jag skelettet i build123d, när måtten från etapp 1 finns. (Ändrat av B24: jag ritar delarna i slutform, med skelettet inuti dem: kortets bärare, fogarna, facken och skruvlägena. Måtten i avsnittet Mått som väntar i [formgivning.md](formgivning.md) behövs också.)

### Etapp 1: Kortet, testbiten och två bänkprov

Det som redan väntar. Tabellen att fylla i står i [matt.md](matt.md).

**Ordning som sparar tid:** starta utskriften av testbiten först, eftersom den går av sig själv. Kör displaytestet och mät medan den printas. Prova testbiten sist.

- **Görs:**
  - Displaytestet flashas enligt [display-test.html](display-test.html).
  - `testbit_v2.stl` printas.
  - Kortet mäts och vägs.
  - Bänkprovet "servo utan puls" (fråga 8).
  - Beställningen i del 2 läggs.
- **Fungerar efteråt:** kortet visar fem färger och ett ansikte, och tryck på skärmen ger koordinater i monitorn.
- **Test på 15 minuter:**
  - Kör displaytestet och tryck i mitten och i fyra kanter.
  - Prova servot i testbitens fack, skruva i en M2 i varje hål och lägg glaset i ringen.
- **Om det misslyckas:**
  - Svart skärm: kontrollera USB-kabeln och porten i monitorn. Stämmer de har jag fel i testprogrammet, inte du i kopplingen.
  - Testbiten passar inte: jag ritar v3 med nya spel.
- **Låses:** håldiametrar för M2 och insatser, spel i servofacket, glasets fördjupning, kortets mått och vikt, var stift 1 på J9 sitter, och om servona får släppas i vila.

Mått som saknas och hur de tas:

| Mått | Hur |
|---|---|
| Kortets vikt | Köksvåg eller brevvåg, med glas |
| Glasets diameter, kortets djup, hålbilden | Skjutmått, jämför med B9 |
| Var högtalare, mikrofon och antenn sitter | Skjutmått från de två nedre hålen |
| Servots vikt | Våg, med kabel |
| Servokabelns längd | Linjal |
| Centrumskruven: huvudets diameter, längd, spår | Skjutmått. Avgör hålet i axeln |
| Var på hornet hålen sitter | Skjutmått från mitten till första och sista hålet |
| Vad hornet håller utan puls | Vikt i yttersta hålet, se fråga 8 |
| Kortets djup där lutservot hamnar, och var J9 och högtalarkontakten sitter | Skjutmåttets djupsticka från glasets framsida, se tillägget |
| Var kabeln lämnar servohuset | Titta och mät från botten |
| Hur mycket stål som ryms på 70 × 55 mm, högst 11 mm högt (Utgår, B25: tre bitar plattjärn 30 × 6 mm köps, och stångens verkliga mått mäts innan plattans fickor ritas.) | Våg och linjal, se tillägget |

### Etapp 2: Ansiktet lever

Görs medan beställningen är på väg, när etapp 1 har visat att skärmen och pekytan fungerar.

- **Görs:** robotens firmware, första versionen, flashas på kortet via USB. Inga servon.
- **Fungerar efteråt:** ansiktet blinkar, tittar runt, lägger sig på sned och somnar. Det reagerar på beröring och på att kortet knuffas. Uppdatering via Wi-Fi fungerar.
- **Test på 15 minuter:**
  - Låt kortet ligga i 5 minuter och se att det somnar.
  - Rör skärmen och knacka på bordet.
  - Skicka en ny version via Wi-Fi.
  - Skicka en version som är trasig med flit och se att den gamla kommer tillbaka.
- **Om det misslyckas:** kortet går alltid att flasha om via USB. Wi-Fi-fel felsöks i monitorn.
- **Låses:** ansiktets utseende i rörelse, filen för Wi-Fi-uppgifter, sättet att uppdatera.

### Etapp 3: Ström och servon på bordet

När beställningen kommit. Hela kopplingen byggs på bordet, utan tryckta delar.

Omskrivet 2026-12-04 efter B26: skarvarna löds, och Wago-klämmorna köps inte.

- **Görs:**
  - Kroppens del av schemat kopplas först på kopplingsplattan, utan kortet: S1, S2 och S3, dioden och kondensatorn.
  - Sedan huvudets del (H1), och sist J9.
  - Inget löds än. Skarvarna löds när kablarnas längder är kända med delarna på plats, i etapp 4 (B26).
  - Firmware med servomodulen flashas.
- **Fungerar efteråt:** båda servona rör sig mjukt från kortet, med ström från väggen.
- **Test på 15 minuter:**
  - Dra i varje ledare.
  - Slå på strömmen tio gånger och se hur mycket hornen rycker.
  - Låt båda servona röra sig samtidigt i 5 minuter och läs av räknaren för omstarter. Den ska stå på noll.
  - Dra ur väggen och koppla in datorn: kortet ska gå och servona vara döda. Det visar att dioden sitter rätt.
- **Om det misslyckas:**
  - Kortet startar om: kortare och tjockare laddkabel, sedan större kondensator.
  - Servona rycker vid start: ett motstånd på 10 kΩ mellan signal och GND.
  - Ledare glappar i kopplingsplattan: byt till bygelkablar med fasta stift. Det gäller bara provet, eftersom skarvarna sedan löds (B26).
- **Låses:** kopplingsschemat (B13, med ändringarna i B21 och B26), kondensatorns storlek, pinnarna.

### Etapp 4: Lo står och vrider

Omskriven 2026-12-04 efter B24. Delarna printas i slutform och slutfärg från början. Det finns alltså inget skelett som sedan får ett skal: skelettet är fästena, facken och fogarna inuti delarna. En del som ritas om printas om i samma färg. Formen står i [formgivning.md](formgivning.md).

- **Görs:**
  - Plattjärnet mäts och sågas till tre bitar på 68 mm (B25). (B37: tre bitar på 85 mm, till den runda plattan Ø 130.)
  - I ljust printas platta, lock, kropp, frontring och bakskal. I brunt printas krage, bygel, poddar, poddlock, hålig axel och nackgaller. Transportlåsets knopp printas i rött (B24). Styrringen printas också (B12).
  - Skarvarna löds när kablarnas längder är kända med delarna på plats: S1, S2 och S3, dioden och kondensatorn i kroppen, H1 i huvudet och strömkabeln (B26). Polariteten mäts innan något löds (B22).
  - Allt monteras med båda servona. Fötterna sätts i locket.
  - Lutningen är låst med transportlåset. Lutservot är inte inkopplat (B17).
- **Fungerar efteråt:** Lo står på bordet i sin färdiga form, visar ansiktet och vrider huvudet efter blicken.
- **Test på 15 minuter:**
  - Vrid till ±40° och se att rörelsen är jämn.
  - Kör till ±90° en gång och se att kabeln inte spänns.
  - Väg huvudet.
  - Tipprovet: ett snöre runt huvudet i skärmhöjd, bakåt över en bokkant, med en påse muttrar. Lo ska tåla minst 250 g. Gör det också med huvudet vridet 40° åt vardera hållet (B25).
  - Lyft Lo i strömkabeln. Kabeln rör sig inte i plattan (B27).
  - Titta framifrån i viloläget och vid ±40°: glappet mellan klot och bygel är lika brett på båda sidor (B23).
- **Om det misslyckas:**
  - Ryckig vridning: mer spel i styrringen. Hjälper inte det är två kablar för styvt, och reserven i B21 används.
  - Kabeln spänns: längre slinga.
  - Lo tippar: en längre platta med samma stålbitar. Med vridet huvud hjälper en bredare platta (B25).
  - Skarvarna, dioden eller kondensatorn ryms inte i kroppen: skarvarna, dioden och vridservots kontakt läggs i plattans bakre springa. Kondensatorn står kvar i kroppen (B26).
  - En del passar inte: den ritas om och printas om i samma färg. Bara den delen (B24).
- **Låses:** plattans mått, kroppen med sina fack, poddarna och fogen mot bygeln, kablarnas längder.

### Etapp 5: Lutningen in

- **Görs:** transportlåset tas bort, lutservots kontakt sätts i, firmware med lutning och rörelsesensor flashas. (B23: låset tas inte bort utan parkeras bak på bygeln, så att skruven inte kommer bort.)
- **Fungerar efteråt:** Lo nickar och tittar upp, är tyst i vila och reagerar på knuff.
- **Test på 15 minuter:**
  - Luta mellan -5° och +18° och se att inget tar i gaffeln. (B23: bygeln.)
  - Låt Lo stå still i 10 minuter: inget ljud, och huvudet har inte sjunkit.
  - Slå av och på strömmen: huvudet ska inte hoppa.
  - Lägg ett finger på skärmen: huvudet ska hålla emot.
  - Lägg Lo på sidan: servona ska stanna.
- **Om det misslyckas:**
  - Huvudet sjunker: lägg kontakterna och kabelöverskottet längre bak i huvudet, eller håll servot i stället för att släppa det.
  - Glapp i lutningen: lim i axelns ficka.
  - Kortet startar om vid lutning: kondensator i huvudet.
  - (B24: en del i huvudet som måste ändras printas om i sin färg.)
- **Låses:** rörelseomfång, viloläge, om servona släpps (B14).

### Etapp 6: En arbetsdag

Omskriven 2026-12-04 efter B24. Förut printades skalet här och monterades över skelettet. Nu är Lo redan i sin färdiga form efter etapp 4 och 5.

- **Görs:** delar som har ritats om under etapp 4 och 5 printas om i sin färg. Öppningarna för mikrofon och högtalare finns, men används inte. Lo ställs på skrivbordet.
- **Fungerar efteråt:** Lo är hel och står på skrivbordet.
- **Test:** checklistan i [fardig-v1.md](fardig-v1.md). Själva kontrollen tar 15 minuter. Sista raden är en hel arbetsdag med avläsning på kvällen.
- **Om det misslyckas:**
  - Räknarna för omstarter visar orsaken (strömfall, vakthund eller krasch), och den åtgärdas i sin etapp.
  - En punkt under Form i checklistan håller inte, till exempel en ojämn fog: den delen ritas om och printas om i samma färg.
- **Låses:** v1.

## Del 5: Firmware som tål vardag

Ingen kod är skriven än. (Sedan 2026-12-04 finns en första del i `firmware/lo/`: `ansikte`, beteendemodellen `beteende` ur förslaget F3 och kopplingen mellan dem. Testprogrammen `firmware/sensor-test` (med `sinnen`), `firmware/text-test` och `firmware/ljud-test` finns också. Allt är kompilerat och provat på en dator, inget på kortet. Sedan 2026-12-05 finns också `servo` och `rorelse` i `firmware/rorelse-test`, `skydd` och `nat` i `firmware/skydd-test` och `firmware/mikrofon-test`. De är provade på en dator och kompilerade 2026-12-05, `rorelse-test` för WROOM-kortet och de andra för skärmkortet, men inte provade på kortet eller bänken.) Dennis sa ja till planen 2026-12-03, och koden skrivs från etapp 2.

### Struktur

Ett PlatformIO-projekt i `firmware/lo/`, Arduino-ramverket och LVGL. (Ändrat av B31: ansiktet ritas med egen kod, LVGL utgår.) Samma plattform som displaytestet, så Waveshares drivrutiner följer med. En huvudslinga som går 50 gånger per sekund, samma takt som servopulsen.

| Modul | Ansvar |
|---|---|
| `servo` | Puls till de två servona, mjuka rörelser, gränser, släppa och ta tillbaka |
| `ansikte` | Ritar ögon, ögonlock, mun och statusring med LVGL (B31: med egen kod) |
| `rorelse` | Blicken leder, huvudet följer. Delar en önskad blick mellan skärm och servon |
| `sinnen` | Pekyta och rörelsesensor blir händelser: tryck, strykning, knuff, lyft, vält |
| `lagen` | De få lägena och bytena mellan dem |
| `skydd` | Vakthund, räknare för omstarter, säkert läge |
| `nat` | Wi-Fi och uppdatering via nätet |

### Servomodulen

- **Puls direkt med LEDC** (processorns inbyggda pulsgenerator), 50 Hz och 14 bitar. Det ger steg på 1,2 mikrosekunder, finare än servot kan följa.
- **Mittlägen sparas i mikrosekunder, per servo.** Testbänkens 99 och 101 motsvarar 1545 och 1566 mikrosekunder med testprogrammets skala (500 till 2400). De gäller bara så länge hornen sitter som nu. När hornen monteras i roboten mäts mittlägena om och sparas i kortets minne.
- **Gränser i tre lager:** det programmet använder (vrid ±40°, lut -5° till +18°), mjukvarugränsen strax utanför (±45°, -8° till +20°), och sist vad mekaniken tål. Ingen kod utanför modulen kan beordra något utanför mjukvarugränsen.
- **Mjuk rörelse:** varje förflyttning får en kurva som startar och slutar i stillastående, med en högsta fart och en högsta acceleration. Ett nytt mål mitt i en rörelse böjer av kurvan utan hack.
- **Släppa:** gå till vila, vänta 0,3 sekunder, sluta skicka puls. **Ta tillbaka:** första pulsen läggs där huvudet står (lutningen mäts, vridningen är den senast kända).
- Samma funktion används senare för att pausa servona när Lo lyssnar.

### Start utan ryck

1. Servopinnarna lämnas orörda.
2. Vänta 1 sekund så att strömmen har stabiliserats.
3. Läs varför kortet startade. Avgör om det blir vanligt eller säkert läge.
4. Starta skärmen, visa sovande ansikte.
5. Läs huvudets lutning från rörelsesensorn.
6. Första pulsen: lutning där huvudet står, vridning i mittläget (där Lo ställer sig innan den somnar).
7. Gå mjukt till viloläget och vakna.

Det som inte går att programmera bort: ett servo kan rycka någon grad när det får ström. Det mäts i etapp 3.

### Lägen

Fyra lägen som syns, och två för skydd:

| Läge | Ansikte | Servon |
|---|---|---|
| Sover | Slutna ögon, långsam andning | Släppta |
| Vaken | Blinkar, tittar runt ibland | Släppta mellan rörelserna |
| Tittar | Blicken och huvudet går mot något (beröring, knuff) | Rör sig |
| Blir rörd | Reagerar på finger eller strykning | Håller emot |
| Vält | Förvånat ansikte | Stoppade tills Lo står upp |
| Säkert läge | Ansikte med gul statusring och en kort text | Aldrig på |

Sover efter några minuter utan beröring eller knuff. Vaknar av beröring eller knuff.

### Skydd

- **Vakthund (watchdog):** en timer som startar om kortet om huvudslingan hänger sig i mer än 5 sekunder.
- **Spänningsfall (brownout):** processorn startar om sig själv om spänningen sjunker för lågt. Vid nästa start går det att läsa att det var orsaken.
- **Räknare:** varje omstart sparas med orsak (strömfall, vakthund, krasch, vanlig start). Räknarna visas på en dold skärm, till exempel efter ett långt tryck, och i loggen.
- **Säkert läge:** tre onormala omstarter inom en minut efter start ger en start utan servon, med Wi-Fi och uppdatering igång. Då går ett fel att rätta över nätet i stället för att Lo står och startar om. (B33: en omstart från programmet räknas som onormal om den inte är anmäld i förväg.)
- **Vält:** se fråga 9.
- **Blockerat huvud:** ingen rörelse får hålla på längre än ett par sekunder. Skiljer sig beordrad och mätt lutning mer än 5° efteråt släpps servot.

### Uppdatering och vägen tillbaka

- **Wi-Fi-uppgifter** ligger i en fil som git inte ser, till exempel `firmware/lo/hemligt.ini`. Den läggs i `.gitignore` innan den skapas, och en mall utan uppgifter checkas in. (B33: varje firmwareprojekt har en egen `hemligt.ini` och mallen `hemligt-mall.ini`.)
- **OTA** (uppdatering via Wi-Fi) med lösenord. Kortet har två platser för program. En ny version skrivs till den lediga platsen.
- **Vägen tillbaka:** den nya versionen måste själv intyga att den fungerar: Wi-Fi uppe och en minut utan omstart. Gör den inte det startar kortet den gamla versionen igen. Det bygger på en funktion i ESP32:s startprogram (rollback). Att den är påslagen i den Arduino-version vi använder kontrolleras när koden skrivs. (B33: en version utan Wi-Fi på tre minuter backar själv. Rollback är påslaget i Arduino-ESP32 3.1.1, belagt i källorna 2026-12-05.)
- **Sista utvägen:** bakskalet av (tre M2), väggen urdragen, USB-kabel i kortet.

### Ordning i koden

Etapp 2: `ansikte`, `sinnen`, `lagen`, `skydd`, `nat`. Etapp 3: `servo` och `rorelse` för vridning. Etapp 5: lutning och sensorns del av starten.

## Tillägg 2026-12-03: det sprängskissen visade, och lösningarna

[sprangskiss.html](sprangskiss.html) ritar alla delar skalenligt i 3D. Det är ett utkast och inte en ritning, men tre saker syntes när delarna lades på plats. Alla tre är lösta samma dag i besluten B19, B20 och B21, och sprängskissen visar nu lösningarna. (Sedan 2026-12-04 visar sprängskissen formen i B23 till B29, med platta och lödda skarvar i stället för sockeln och klämmorna.) Siffrorna bygger på mått som inte är låsta och bekräftas i etapp 1.

### Stålet ryms inte som muttrar. Löst i B19: större sockel med viktfack

**Problemet:**

- 250 g stål är 32 cm³ om det är massivt (7,85 g per cm³).
- Utkastets sockel på 72 × 100 × 14 mm rymde cirka 32 cm³ i den främre halvan. Bara massivt stål nådde 250 g. Muttrar och brickor är ungefär till hälften luft och gav cirka 125 g.

**Lösningen:**

- Sockeln blir 76 × 104 × 16 mm. Framkanten ligger 40 mm framför vridaxeln och bakkanten 64 mm bakom.
- De främre 58 mm är ett viktfack på cirka 71 × 58 × 11,5 mm, cirka 45 cm³. Bakom en vägg ligger kopplingsfacket.
- Facket räcker för det sämsta stålet, och sockeln når längre bakåt, vilket hjälper alla delar och inte bara stålet.

| Stål | Ryms cirka | Tippar vid cirka |
|---|---|---|
| Massivt (plattjärn) | 250 g i 70 % av facket | 3,2 N |
| Brickor i staplar | 230 g | 3,0 N |
| Lösa muttrar | 180 g | 2,6 N |
| Kravet i checklistan | 250 g i snöret | 2,45 N |

- Fyllnadsgraderna är uppskattade (brickor 65 %, muttrar 50 %). Övriga antaganden är samma som i fråga 7.
- **Mät i etapp 1:** lägg stålet i en rektangel på 70 × 55 mm, högst 11 mm högt, och väg det som ryms. (Utgår, B25: plattjärn köps, och stångens verkliga mått mäts innan plattans fickor ritas.)
- **Ryms under cirka 180 g:** köp en bit plattjärn. 50 × 10 mm, 65 mm långt, väger cirka 255 g och passar facket.
- Löst stål läggs i en påse som locket trycker fast, så att det inte skramlar när huvudet rör sig.

### Lutservots fläns krockade med kortet. Löst i B20: servot vänds ett kvarts varv

**Problemet:**

- Servots fästöron sticker ut 4,6 mm utanför huset på varje kortsida (32,1 mot 22,9 mm), och axeln sitter 6,4 mm från närmaste kortsida. Med långsidan bakåt ligger flänsens spets 11,0 mm framför axeln.
- Med axeln 20 mm bakom glaset (B9) hamnade spetsen 9,0 mm bakom glaset. Kortet är upp till 12,3 mm djupt.

**Lösningen:**

- Servot vrids ett kvarts varv runt sin egen axel, så att långsidan pekar nedåt. Axeln sitter kvar på samma ställe.
- Mot kortet vänds då den smala sidan. Den är 12,1 mm bred med axeln i mitten, så framsidan hamnar 6,05 mm framför axeln, alltså 13,95 mm bakom glaset. Det ger 1,65 mm luft mot kortets högsta komponent, över hela ytan.
- Huvudet är ett klot runt lutaxeln. Servot går därför lika fritt mot skalet nedåt som bakåt: cirka 3 mm vid husets hörn och 7 mm vid flänsens spets.
- Nedåt är bättre än uppåt: motorn hamnar längst från antennen i kortets överkant (B8), och servots tyngd hamnar under axeln.
- Ingen fläns kapas, huvudet växer inte, och bakhuvudet blir fritt bakom servot.

**Det kostar lite balans.** Tabellen i fråga 8 räknade med servot 5 mm bakom axeln. Nu ligger det rakt under, och klämmorna har flyttat till sockeln (B21):

| Del | Vikt | Läge mot lutaxeln | Vrider |
|---|---|---|---|
| Kort med glas | 25 g | 14 mm framför | 350 framåt |
| Frontring | 10 g | 15 mm framför | 150 framåt |
| Lutservo | 13 g | Rakt under | 0 |
| Bakskal | 15 g | 12 mm bakom | 180 bakåt |
| Klämma, kontakter, kabelöverskott | 7 g | 12 mm bakom | 85 bakåt |

Summan är cirka 240 gram-millimeter framåt i stället för 175. Tyngdpunkten hamnar cirka 3 mm framför axeln. Det är fortfarande drygt 1 % av vad servot orkar. Gränsen i bänkprovet flyttas: hornet ska hålla minst 90 g i yttersta hålet utan puls, i stället för 60 g, för fem gångers marginal.

- **Mät i etapp 1:** kortets djup där servot hamnar (bakom mitten och nedre halvan), var J9 och högtalarkontakten sitter, och var kabeln lämnar servohuset.
- **Räcker inte 1,65 mm,** till exempel om bygelkablarna i J9 hamnar just där, flyttas axeln bakåt. Varje millimeter gör huvudet cirka 1,3 mm större i diameter. Servot kan också spegelvändas, så att axeln går ut i höger podd.

### Tre Wago i huvudet var för trångt. Löst i B21: två kablar, en klämma

**Problemet:**

- Två 3-poliga och en 2-polig klämma gick in i huvudet med 1 till 2 mm till godo, utan plats för ledarna. Varje ledare ska in 11 mm i klämman och sedan böjas.
- Jag räknade också på att bara flytta klämmorna till det fria utrymmet bakom det vända servot. De går in, men med samma snåla marginal. En 3-polig klämma är nästan en tredjedel av huvudets innerdiameter.

**Lösningen:**

- Klämmorna behövdes för att 5 V och GND delades i huvudet, till lutservot och till kortet. Delningen flyttas till sockeln, där det finns plats.
- Då går två servoförlängningskablar genom lederna i stället för en. Kabel A går till kortet och kabel B till lutservot.
- Dioden flyttas tillbaka till sockeln, där B9 hade den. B13 flyttade den till huvudet för att slippa en fjärde ledare. Nu är det huvudets utrymme som är trångt, inte lederna.
- I huvudet blir det en enda 2-polig klämma, och den bär bara lutservots signal.
- Två kablar är styvare än en. De ligger platt mot varandra, så de böjs nästan lika lätt, men det provas i etapp 4 och 5.

**Nytt kopplingsschema. Det här ersätter schemat i fråga 6:**

```
VÄGG              SOCKEL                                             HUVUD

USB-laddare       fast USB-A-kabel, avklippt (B22)
5 V, minst 2 A
                  (+) ── S1 "5 V"  ─┬─ kondensator +
                         5-polig    ├─ vridservo röd
                                    ├─ kabel B röd ══ genom lederna ══════ lutservo röd
                                    └─ diod, änden utan ring
                                          │
                                        diod
                                          │ änden med ring
                                     S3 "5 V kort"
                                     2-polig
                                          └─ kabel A röd ══ genom lederna ═ J9 stift 1

                  (−) ── S2 "GND"  ─┬─ kondensator −
                         5-polig    ├─ vridservo brun
                                    ├─ kabel A brun ═ genom lederna ══════ J9 stift 3
                                    └─ kabel B brun ═ genom lederna ══════ lutservo brun

                  vridservo orange ── kabel A orange ═ genom lederna ═════ J9 stift 18 (GPIO12)

                                                     lutservo orange ── H1 ── J9 stift 20 (GPIO13)
                                                                      2-polig
```

| Nr | Ledare | Från | Till | Kommentar |
|---|---|---|---|---|
| 1 | 5 V in | Strömkabelns plusledare | S1 | **Mät polariteten med multimeter först** (B22) |
| 2 | GND in | Strömkabelns minusledare | S2 | |
| 3 | Kondensator + | S1 | | Långa benet |
| 4 | Kondensator − | S2 | | Benet vid randen. **Felvänd kondensator kan spricka** |
| 5 | Vridservo röd | S1 | | Via kabel A:s hankontakt, korta biten |
| 6 | Vridservo brun | S2 | | Samma |
| 7 | Diod | S1 | S3 | Ringen på dioden mot S3 |
| 8 | Kabel A röd | S3 | J9 stift 1 | Kortets 5 V, efter dioden |
| 9 | Kabel A brun | S2 | J9 stift 3 | |
| 10 | Kabel A orange | Vridservots kontakt | J9 stift 18 | Oklippt hela vägen |
| 11 | Kabel B röd | S1 | Lutservo röd | Rå 5 V |
| 12 | Kabel B brun | S2 | Lutservo brun | |
| 13 | Kabel B orange, korta biten | Lutservots kontakt | H1 | Cirka 5 cm |
| 14 | Bygelkabel | H1 | J9 stift 20 | Hanstiftet klipps av och ledaren skalas |
| 15 | Kabel B orange, långa biten | | | Används inte. Tejpas i båda ändar |

**Så byggs det utan lödning:**

- **Kabel A, kortets kabel.**
  - Hanänden ligger i sockeln, och vridservots kontakt sätts i den.
  - Röd och brun klipps cirka 6 cm från hanänden. De korta bitarna kläms i S1 (röd) och S2 (brun), och matar vridservot.
  - Den långa röda kläms i S3 och den långa bruna i S2. Den orange klipps inte.
  - Honänden ligger i huvudet. I den sätts hanstiften från tre bygelkablar: J9 stift 1 i röd, stift 3 i brun och stift 18 i orange. Stiften säkras med tejp.
- **Kabel B, lutservots kabel.**
  - Hanänden ligger i huvudet, och lutservots kontakt sätts i den. Servot sitter alltså i en riktig kontakt.
  - Den orange ledaren klipps cirka 5 cm från hanänden. Den korta biten kläms i H1 tillsammans med bygelkabeln från J9 stift 20.
  - I sockeln klipps honkontakten av när längden är bestämd. Röd kläms i S1 och brun i S2.
- **Kontakterna går inte att förväxla i huvudet.** Lutservots kontakt passar bara i kabel B:s hanände, och bygelkablarnas stift passar bara i kabel A:s honände.
- **Alla poler i S1 och S2 används.** Behövs en till, till exempel för en kondensator i huvudets matning, byts klämman mot två.
- Tunna ledare i Wago hanteras som i fråga 6: skala 11 mm, vik dubbelt, tvinna och dra i ledaren efteråt.

- **Strömkabeln (B22).** En USB-A-kabel klipps i telefonänden och skalas några centimeter. Sätt den i laddaren och mät: 5 V mellan två av ledarna, oftast röd och svart. Dra ur laddaren, kläm plus i S1 och minus i S2, och klipp och tejpa de andra ledarna. Kabeln hålls av en klämma innanför sockelns bakvägg.

**Det som inte ändras:**

- Dra ur väggen innan datorn kopplas in.
- J9 stift 2 är batteriledningen. Stift 1 bekräftas med multimeter innan något kopplas.
- Med bara datorn inkopplad går kortet, och båda servona är strömlösa. Provet i etapp 3 gäller som det står.
- Kortet får cirka 4,6 V. Marginalen blir något bättre än förut, eftersom lutservots ström inte längre går i samma ledare.

**Reserv:** blir två kablar för styvt i lederna används en kabel som i B13. Lutservots GND tas då från J9 stift 4, som också är GND enligt schemat, och huvudet får en 3-polig klämma (rå 5 V) och en 2-polig (dioden till stift 1). Det är två klämmor i stället för tre, men lutservots ström går då genom en bygelkabel.

**Inköpet ändras på en rad:** tre förlängningskablar i stället för två. Två går åt, en är reserv. Blandförpackningen med Wago räcker som förut.

## Det som står kvar som det är

- Formen i B7: runt huvud, krage, gaffel, kropp på sockel. (Ersatt av B23: klot i en bygel, kropp utan armar och ben, tunn platta.)
- Två axlar, vrid och lut, med servona där de sitter.
- Servoförlängningskabel genom lederna. (Antalet är ändrat av B21: två kablar.)
- Lödfritt med Wago 221. (Ersatt av B26: lödda skarvar i kroppen.)
- Cirka 250 g stål i sockeln. (Sockelns mått och viktfack: B19.) (Ersatt av B25: cirka 290 g plattjärn i en 9 mm platta.)
- OTA i stället för servicelucka.
- Skelettet före skalet. (Ersatt av B24: delarna printas i slutform och slutfärg från början.)
- Ritningen i [utseende-forhandsvisning.html](utseende-forhandsvisning.html) visar läget före granskningen. Den ritas om när skelettet finns i CAD.
