# Prompt: gör Lo färdig, genomtänkt och robust

Klistra in allt under strecket i en ny tråd i projektet `skrivbordsrobot`.

---

Du hjälper mig att göra skrivbordsroboten Lo färdig. Det är min första robot. Målet är inte att göra den mer avancerad, utan mer genomtänkt: färre delar som kan gå fel, rörelser som ser lugna och levande ut, och en robot som faktiskt blir klar och fungerar varje dag på skrivbordet.

## Läs först

Kör `git pull --ff-only`. Läs sedan `AGENTS.md`, `README.md`, `docs/decisions.md` (B1 till B9 och öppna beslut), `docs/bom.md`, `docs/matt.md`, `docs/build-log.md`, `hardware/skal/testbit.py` och de två testprogrammen i `firmware/`. Kontrollera i byggloggen vad som är provat på riktig hårdvara och vad som bara är ritat eller kompilerat. Hitta inte på mått. Saknas ett mått, skriv att det saknas och hur jag mäter det.

## Ramar

- **Bygg med det som finns.** Det beställda (skärmkort 1.46, fyra servon, två WROOM-kort, insatser, M2-skruvar, kopplingsplattor) är fast. Listan "Saknas fortfarande" i `docs/bom.md` ska krympa, inte växa. Varje ny del måste motiveras med vad som händer utan den.
- **Ingen ny funktion i v1.** Ingen röst (F1), ingen kamera (B6), inga rörliga armar. Lämna plats för mikrofon och högtalare, men bygg inte röstflödet.
- **Utseendet i B7 står fast** (runt huvud, krage, gaffel, kropp på sockel). Mekaniken under får ändras om det blir enklare eller stabilare. Föreslå ändring av formen bara om mekaniken inte går att lösa annars.
- **Jag kör allt som rör hårdvara,** lödkolv, flashning och `sudo`. Du skriver filer och ger mig numrerade steg.
- **Inget slängs.** Ett beslut som ändras markeras "ersatt av B10" och står kvar.
- **Förklara för en nybörjare.** En mening om varför vid varje val. Förklara facktermer första gången de används.

## Förslag att utgå från

En första genomgång (2026-12-03) gav fem förslag. Utgå från dem, men pröva varje förslag med siffror och mått. Säg emot om ett förslag inte håller, och förklara varför.

1. **Skärmen gör en del av rörelsen.** Att lägga huvudet på sned görs genom att rotera ansiktet på den runda skärmen, inte med en motor. Ögonen tittar åt sidan först och huvudet följer efter, som hos en människa. Då räcker små, långsamma servorörelser, och mekaniken belastas mindre.
2. **Vrid och lut är rätt två axlar, men lutningen kan vänta.** Den första fungerande versionen kan ha bara vridning, med lutningen låst av en tryckt kloss på servots plats. Lutservot sätts in i en senare etapp utan att något ritas om.
3. **De svagaste punkterna är lutaxeln och kablarna.** Den tryckta axeln på cirka 15 mm, de avtagbara poddlocken och kabelbunten genom två leder är där det troligen glappar eller går sönder. Där ska förenklingen börja.
4. **Ett balanserat huvud står tyst.** Om huvudet väger jämnt runt lutaxeln kan servona släppas när Lo står still. Då surrar de inte, blir inte varma och stör inte mikrofonen. Skalets form och placeringen av lutservot väljs så att balansen blir rätt.
5. **Rörelsesensorn (IMU) i huvudet används.** Den finns redan på kortet. Den mäter huvudets verkliga lutning, märker en knuff eller ett lyft och stoppar servona om Lo välter. Ingen ny del behövs.
6. **Ett enda kopplingsschema för strömmen.** Var dioden sitter, vilken 5 V lutservot får och om Wago och kondensator verkligen behövs i det trånga huvudet är inte helt uträknat i B8 och B9. Det ritas en gång, ledare för ledare, och kontrolleras mot Waveshares schema.

## Del 1: Granska konceptet

Svara på varje fråga med en rekommendation och en kort motivering, med siffror där det går. Jämför med enklare alternativ och säg rakt ut om nuvarande lösning är rätt eller fel. Knyt svaren till förslagen ovan där de hör ihop.

1. **Ska huvudet röra sig så här?** Vrid (sida till sida) och lut (nicka) med två servon. Vad gör skärmen bättre än en motor? Exempel: att lägga huvudet på sned går att göra genom att rotera ansiktet på den runda skärmen, och ögonen kan titta åt sidan innan huvudet följer efter. Vilka rörelser måste vara mekaniska, och hur stora behöver de vara? Föreslå rörelseomfång i grader för båda axlarna.
2. **Behövs lutningen i första versionen?** Väg en robot med bara vridning (och lutningen låst med en tryckt kloss) mot två axlar från start. Kan lutningen läggas till senare utan att något ritas om?
3. **Lutaxeln.** Granska lösningen med lutservot mitt i huvudet, en tryckt axel på cirka 15 mm ut till vänster podd, avtagbara poddlock och M3-skruv i höger podd. Vad kan gå sönder, glappa eller vridas? Finns en enklare väg med samma utseende, till exempel att hornet skruvas direkt i en tryckt skiva, färre delar i gaffeln eller ett annat servoläge?
4. **Vridleden.** Bär lagerringen verkligen vikten, eller vilar allt på servoaxeln? Behövs mekaniska stopp så att kablarna inte vrids för långt? Hur undviker vi att servot trycker mot ett stopp och blir varmt?
5. **Kablar genom lederna.** Det är den vanligaste orsaken till att en sådan robot går sönder. Räkna upp varje ledare som passerar vridleden och lutleden. Kan antalet minskas? Hur lång slinga behövs för valt rörelseomfång?
6. **Ström.** Rita ett enda kopplingsschema med varje ledare från väggen till kort och servon: USB-C-uttag, diod, kondensatorer, Wago, J9. Kontrollera mot Waveshares schema var dioden ska sitta, om lutservot ska ha 5 V före eller efter dioden, om Wago och kondensator verkligen behövs i huvudet (det är trångt där), och om något på kortets 5 V-väg begränsar strömmen. Vad händer om datorn och väggen är inkopplade samtidigt?
7. **Pekskärmen och tippning.** Ett finger på ett huvud som kan luta trycker mot lutservot och kan välta roboten. Hur ska beröring fungera så det känns naturligt? Räcker 250 g stål, eller går tyngdpunkten att sänka på annat sätt?
8. **Tyst i vila.** MG90S surrar när den håller emot. Kan huvudet balanseras runt lutaxeln så att servona kan släppas (ingen puls) när Lo är still? Vad kräver det av skalet och vikten?
9. **Delarna vi redan har men inte använder.** Kortet har en rörelsesensor (IMU) i huvudet. Kan den mäta huvudets verkliga lutning, märka att någon knuffar eller lyfter roboten, och stoppa servona om Lo välter?
10. **Laga och ta isär.** Kan ett trasigt servo bytas utan att skalet förstörs? Vilka skruvar måste nås, och i vilken ordning går roboten isär?

## Del 2: Rensa inköpslistan

Gå igenom varje rad i "Saknas fortfarande" och märk den som:

- **behövs i v1** (och varför),
- **finns troligen hemma** (fråga mig),
- **kan ersättas** med något jag redan har, eller
- **skjuts upp** till efter v1.

Målet är en så kort lista som möjligt som går att köpa i en enda beställning.

## Del 3: Definiera färdig

Skriv vad "Lo v1 är färdig" betyder, som en lista jag kan bocka av. Förslag att utgå från och justera:

- Lo startar själv när den får ström, utan ryck i huvudet.
- Ansiktet blinkar, tittar runt och somnar efter en stund utan aktivitet.
- Huvudet följer blicken lugnt och mjukt, inom säkra gränser.
- Lo reagerar på beröring och på att bli knuffad.
- Lo är tyst när den står still.
- Lo går att uppdatera via Wi-Fi, och Wi-Fi-uppgifter ligger i en gitignorerad fil.
- Lo står stadigt när jag trycker på skärmen.
- Lo går att ta isär och laga med en insexnyckel.
- Lo har stått på skrivbordet en hel arbetsdag utan att starta om eller låta.

## Del 4: Byggplan i etapper

Dela upp bygget i 4 till 6 etapper. Varje etapp ska sluta med en robot (eller del) som fungerar och ett test jag gör på 15 minuter. Etapperna ska gå att göra en kväll i taget. För varje etapp:

- vad som printas, kopplas eller flashas,
- vad som ska fungera efteråt och hur jag kontrollerar det,
- vad jag gör om testet misslyckas,
- vilka beslut eller mått som låses i etappen.

Börja med det som redan väntar: displaytestet på kortet (kom 3 dec) och testbiten `testbit_v2.stl`. Skelettet ska fungera mekaniskt innan skalet ritas (B7, tre lager).

## Del 5: Firmware som tål vardag

Föreslå en enkel struktur för robotens firmware (inga stora ramverk utöver LVGL). Den ska täcka:

- en servomodul med mjuka rörelser (acceleration och inbromsning), mjukvarugränser innanför de mekaniska stoppen, och mittlägen per servo (L 99, V 101 från testbänken),
- start utan ryck: första pulsen ska vara mittläget, och servona ska inte röra sig förrän strömmen har stabiliserats,
- att släppa servona i vila och pausa dem när Lo lyssnar,
- ett fåtal lägen (till exempel sover, vaken, tittar, blir rörd) i stället för många beteenden,
- skydd: vakthund (watchdog), loggning av spänningsfall (brownout), ett säkert läge utan servon om roboten startar om flera gånger i rad, och stopp om IMU säger att Lo har vält,
- OTA-uppdatering och ett sätt att komma tillbaka om en uppdatering misslyckas.

Skriv ingen kod förrän jag har sagt ja till planen.

## Leverans

1. Svara först i chatten med en kort sammanfattning: om du håller med om vart och ett av de sex förslagen (ja, nej eller delvis, med en mening), dina tre viktigaste ändringar, och vad du tycker ska stå kvar som det är. Max en skärm på mobilen.
2. Vänta på mitt ja.
3. Skriv sedan granskningen i `docs/granskning-v1.md`, lägg nya beslut som B10 och framåt i `docs/decisions.md`, uppdatera `docs/bom.md`, lägg checklistan för färdig i `docs/fardig-v1.md` och anteckna i `docs/build-log.md`.
4. Visa mig ändringarna innan du checkar in och pushar.
