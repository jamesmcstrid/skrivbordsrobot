# Lo v1 är färdig när

Bocka av när punkten är kontrollerad på den hopbyggda roboten, inte tidigare. Bakgrunden står i [granskning-v1.md](granskning-v1.md).

## Start och vardag

- [ ] **Lo startar själv när den får ström.** Kontroll: sätt i laddaren tio gånger. Ansiktet visas varje gång inom 10 sekunder.
- [ ] **Huvudet hoppar inte vid start.** Kontroll: huvudet flyttar sig högst ett par grader innan den mjuka rörelsen börjar, alla tio gångerna.
- [ ] **Lo tål att strömmen dras ur när som helst.** Kontroll: dra ur mitt i en rörelse fem gånger. Lo startar normalt efteråt.
- [ ] **Lo har stått på skrivbordet en hel arbetsdag.** Kontroll: åtta timmar. Räknarna för omstarter står på noll på kvällen, och Lo har inte låtit i vila.

## Ansikte och rörelse

- [ ] **Ansiktet blinkar, tittar runt och lägger huvudet på sned.**
- [ ] **Lo somnar** efter några minuter utan beröring och vaknar av beröring eller knuff.
- [ ] **Blicken leder och huvudet följer,** lugnt och utan hack. Kontroll: titta från sidan under tio rörelser.
- [ ] **Huvudet håller sig inom gränserna:** vrid ±40°, lut -5° till +18°. Kontroll: inget tar i gaffeln, och kabeln spänns inte.
- [ ] **Lo är tyst när den står still.** Kontroll: inget ljud hörs på 50 cm avstånd i ett tyst rum, och huvudet har inte sjunkit efter 10 minuter.

## Beröring och skydd

- [ ] **Lo reagerar på ett lätt finger på skärmen,** utan att man behöver trycka.
- [ ] **Lo reagerar på en knuff.** Kontroll: knacka på bordet bredvid.
- [ ] **Lo står stadigt när jag trycker på skärmen.** Kontroll: tipprovet med snöre och muttrar, minst 250 g.
- [ ] **Lo står stadigt också med huvudet vridet.** Kontroll: samma tipprov med huvudet vridet 40° åt vardera hållet (B25).
- [ ] **Strömkabeln tål ett ryck.** Kontroll: lyft Lo i kabeln. Kabeln rör sig inte i plattan (B27).
- [ ] **Lo stannar om den välter.** Kontroll: lägg den på sidan. Servona slutar röra sig.
- [ ] **Lo går i säkert läge** efter tre onormala omstarter i rad, utan servon men med Wi-Fi.

## Uppdatering

- [ ] **Lo går att uppdatera via Wi-Fi.** Kontroll: tre uppdateringar i rad utan att öppna något.
- [ ] **En trasig uppdatering backar.** Kontroll: skicka en version som är trasig med flit. Den gamla kommer tillbaka.
- [ ] **Wi-Fi-uppgifterna ligger i en gitignorerad fil.** Kontroll: `git status` visar inte filen, och `git grep` hittar inte lösenordet.

## Form

- [ ] **Glappet mellan klot och bygel är jämnt.** Kontroll: titta framifrån i viloläget och vid ±40°. Glappet är lika brett på båda sidor (B23).
- [ ] **Skarven mellan frontring och bakskal är en jämn fog** runt hela huvudet (B29).
- [ ] **Inget namn och ingen text syns på Lo.** Den röda knoppen är enda färgen utanför skärmen och sitter parkerad bak på bygeln (B23).

## Laga

- [ ] **Lo går att ta isär med en insexnyckel 1,5 mm och en liten krysspårmejsel.** Inget är limmat utom hornet i axeln.
- [ ] **Båda servona går att byta utan att klippa en kabel.** Kontroll: ordningen i granskningens fråga 10 är provad en gång.
- [ ] **Ingenting kräver att datorn och väggen sitter i samtidigt.**

## Inte med i v1

Röst (F1), kamera (B6) och rörliga armar. Öppningarna för mikrofon och högtalare finns i skalet men används inte.
