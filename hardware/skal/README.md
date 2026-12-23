# Skalet

build123d-skript, STL och bilder för Los skal. Skalets riktiga delar ritas när passningarna nedan är provade.

| Fil | Innehåll |
|---|---|
| `testbit.py` | Testbit v2: servofack, M2-hål, insatshål och glasring. Provad 2026-12-03 |
| `testbit_v1.stl`, `testbit_v1.png` | Testbit v1. Kabelskåran överlappade ett skruvhål |
| `testbit_v2.stl`, `testbit_v2.png` | Testbit v2 |
| `testbit_v3.py`, `testbit_v3.stl`, `testbit_v3.png` | Testbit v3: lutaxeln, tappen, presspassningar och kabelmått |
| `huvud.py` | Huvudet: frontring med tre klackar för skruvar från sidan (B38), bakskal med servofästen och kortets bärare, hålig axel och nackgaller, i build123d. Utkast, inte printat i den här versionen. Konstruktionsvalen och det som är kvar står överst i filen |
| `huvud-frontring.stl`, `huvud-bakskal.stl`, `huvud-axel.stl`, `huvud-nackgaller.stl` | Delarna i utskriftsriktning: frontringen med framsidan ned, bakskalet med öppningen ned, axeln liggande, gallret med utsidan ned |
| `huvud.png`, `huvud-snitt.png` | Huvudet sammansatt med kortet och servot, och i genomskärning genom lutaxeln |
| `kontroll_huvud.py` | Kontroller för `huvud.py`: snittvolymer mot kortet och servot, luft, innanför klotet, vikter och tyngdpunkt. `cad run hardware/skal/kontroll_huvud.py` |
| `julskal.py`, `kontroll_julskal.py` | Julskalet: tillfälligt skal för skärmkortet och en USB-C-kabel, utan servon. Kontrollerna provar krockar, montering och vältning |
| `julskal-kropp.stl`, `julskal-hallare.stl`, `julskal-lucka.stl` | Julskalets delar i utskriftsriktning |
| `julskal_tomte.py` | Tomtedelarna till julskalet, med egna kontroller. Kroppen är oförändrad |
| `julskal-luva.stl`, `julskal-rock.stl` | Tomtedelarna i rött |
| `julskal-kant.stl`, `julskal-tofs.stl` | Tomtedelarna i vitt |
| `julskal-tomte.png` | Julskalet som tomte |
| `julskal.png`, `julskal-bak.png` | Julskalet framifrån och bakifrån |

Bygg och kontrollera:

```bash
cad server start
cad run hardware/skal/testbit_v3.py
cad model dfm <id> --process printing --technology fdm --build-volume 220x220x250
cad model export <id> hardware/skal/testbit_v3.stl
cad model snapshot <id> hardware/skal/testbit_v3.png --preview
```

## Julskalet

Ett tillfälligt skal så att Lo kan stå framme på julafton 2026, innan huvud, bygel och kropp är klara. Inga servon. Ström kommer från en vanlig USB-C-kabel rakt i kortet. Ritat 2026-12-23, inte printat.

**Skriv ut** de tre STL-filerna som de ligger, i PLA med 0,2 mm lager, utan stöd. Alla ryms på bädden. Cirka 73 g om det skrivs ut massivt.

**Det behövs:** kortet, tio M2x6 ur satsen, insexnyckel 1,5 mm och en USB-C-kabel med rak kontakt. Kontakten med knickskydd får vara högst 12,5 × 8 mm och 35 mm lång (antaget, inte mätt).

1. Dra ur strömmen. Skruva ur de tre skruvarna i sidan på det gamla huvudet, ta av ringen och lyft ur kortet.
2. Lägg hållaren på kortets baksida med öppningen mot USB-C. Skruva fast den i kortets tre distanser. Dra lätt.
3. Lägg kroppen med ansiktet ned på något mjukt. Sänk ned kortet bakifrån med USB-C mot magen och skruva hållaren i kroppens tre fästen.
4. Tejpa fast högtalaren på insidan så att den inte skramlar mot kortet.
5. Sätt i USB-C-kabeln och lägg den mitt på foten.
6. Lägg gärna en tyngd på cirka 150 g i botten, helt inlindad i tejp så att ingen metall kan nå kortet.
7. Sätt på luckan med kabeln i öppningen. Fyra skruvar.
8. Ställ Lo på bordet, fäst foten med häftmassa eller dubbelhäftande tejp och sätt i laddaren. Lo lär in sitt upprätta läge vid start, så låt den stå still några sekunder.

### Tomtedelarna

Luvan och rocken i röd PLA, kanten och tofsen i vit. Som filerna ligger, 0,2 mm lager, utan stöd och med gles fyllning (cirka 10 procent). Luvan är 25 mm tjock och väger 44 g om den skrivs ut massivt.

1. Skjut tofsen på luvans spets framifrån, med det öppna spåret bakåt.
2. Skjut in luvan i kanten bakifrån tills det tar stopp. Glappar något: en droppe lim.
3. Fäst kanten på hjässan med dubbelhäftande tejp. Den ska sticka fram ungefär lika långt som framsidan.
4. Fäst rocken på magen med tunn dubbelhäftande tejp, så att hålen hamnar över de två knapparna.

Tofsen är 18 mm och kan sväljas. Limma den om små barn ska röra Lo.

## Huvudet: provutskrift

Provet visar om delarna i `huvud.py` passar ihop med kortet och servot innan något printas i slutfärg. Provutskriften görs i den färg som finns hemma, som ett undantag från B24. Delarna printas om i slutfärg när de passar.

**Skriv ut** STL-filerna i PLA med 0,2 mm lager och utan stöd, så som filerna ligger. Alla ryms på bädden samtidigt. Grovt uppskattat 33 g och 4 till 5 timmar för alla fyra. Bakskalet behöver inte längre målat stöd: sätena som började i luften är borttagna (B38), och kanten för nackgallret växer nu ur väggen (2026-12-12).

| Fil | Ligger | Vikt |
|---|---|---|
| `huvud-bakskal.stl` | Öppningen ned | 22 g |
| `huvud-frontring.stl` | Framsidan ned | 8 g |
| `huvud-axel.stl` | Liggande | 3 g |
| `huvud-nackgaller.stl` | Utsidan ned | 1 g |

Sedan B38 (2026-12-12) har ringen inga pelare. Den skruvas från sidan, och kortet kläms på skumtejp i stället för att skruvas. Skriv bara ut **ringen och bakskalet** igen. Axeln och gallret är oförändrade.

**Det behövs:** kortet, ett servo med medföljande skruvar och ett enarmat horn, tre M2x6 ur satsen, centrumskruven, tre bitar skumtejp på cirka 5 × 5 mm, en insexnyckel 1,5 mm och en krysspårmejsel. Kapa hornet 4,5 mm från mitten (B34). Använd axelns ficka som mall.

**Gör så här och svara på varje fråga:**

1. **Titta på utskriften innan något monteras:** kupolens topp runt nackhålet, armarnas undersidor, lagerhålets tak och ringens klackar. **Svaret:** rent, trådigt eller nedhängande.
2. **Axeln i lagret, utan horn:** stick axeln genom lagerhålet och vrid. **Svaret:** vrider mjukt, glappar eller kärvar.
3. **Servot i fästena:** sänk ned servot framifrån och skruva fast det med sina egna skruvar. **Svaret:** sitter stilla, glappar eller går inte i.
4. **Skumtejpen och kortet:** lägg en bit skumtejp på var och en av de tre armarnas plattor. Lägg kortet på armarna. Skruva inte i distanserna.
5. **Ringen:** lägg ringen över glaset. Klackarna går bara i på ett sätt: en rakt upp och två strax under vågrätt. Tryck ned ringen tills den vilar på bakskalets kant och håll den där. Skruva en M2x6 från sidan genom varje hål i bakskalet. **Svaret:** går klackarna i utan att något tar i, tar skruvarna, ligger läppen an mot glaset runt hela kanten, är skarven jämn, och syns det att ringen trycker på flexkabeln nertill?
6. **Kortet stilla:** tryck på glaset i kanterna och mitt på, och skaka huvudet. **Svaret:** ligger stilla, rör sig eller skallrar.
7. **Axeln och hornet:** tryck in det kapade hornet i axelns ficka. Skjut in axeln utifrån tills hornet glider på servoaxeln och dra centrumskruven genom axeln. **Svaret:** går hornet på utan att något måste tvingas?
8. **Nackgallret:** tryck in det utifrån. Bänd ut det med en liten mejsel i skåran nedtill. **Svaret:** sitter kvar, glappar, går inte i eller går inte att bända ut.
9. **Väg huvudet** med kort, servo, skruvar och axel. Ritningen säger cirka 61 g utan skruvar.

**Raderna:** `docs/matt.md`, Huvudet, provutskrift. Skriv också där om något annat inte passade.

## Testbit v3: provanvisning

Skriv ut `testbit_v3.stl` i PLA med 0,2 mm lager och utan stöd, så som filen ligger. Grovt uppskattat 25 g och 2 till 3 timmar. Biten har 13 delar.

**Så hittar du rätt hål.** Varje rad går från minst till störst, med början vid det fasade hörnet. Väggen bak och kammen fram har var sitt fasat hörn, båda till vänster. Provpoddarna har 1, 2 och 3 skåror på sidan. Axlarna märks med längden: kortast är axel 1. Locken och gallerskivorna är likadana. Ta ett nytt för varje hål, eftersom ett lock som har suttit hårt kan ha tryckts ihop.

Ingen mätning behövs. Varje prov är passar eller passar inte.

### 1. Lockets presspassning (B28): provpoddarna

Fickan i poddens undersida är lockets plats. Undersidan är poddens utsida, som i den riktiga podden.

| Podd | Spel per sida |
|---|---|
| 1 skåra | 0,06 |
| 2 skåror | 0,13 |
| 3 skåror | 0,20 |

- Tryck i ett lock med fasen utåt tills det ligger jäms med undersidan. Tryck mot bordet.
- Vänd podden och skaka. Locket ska sitta kvar.
- Ta loss det med en nagel eller en liten skruvmejsel i kanten.
- **Svaret:** den podd där locket sitter kvar men går att få loss. Lösast som håller är bäst, eftersom den riktiga podden inte går att trycka ut bakifrån.
- Ser du att bron över fickan har hängt ned mycket: skriv det i kommentaren. Den riktiga podden får samma tak.
- **Raden:** `matt.md`, Testbiten, "Poddlock: spel 0,06, 0,13 eller 0,20".

### 2. Insatsen i podden (B11): provpoddarna

Hålet uppifrån är 3,0 i podd 1, 3,2 i podd 2 och 3,4 i podd 3. Godset runt är lika stort som i den riktiga podden.

- Smält in en M2-insats i varje podd med lödkolven, tills den ligger jäms med ytan.
- Skruva i en M2. Titta från sidan om skruven står rakt.
- Skruva vidare inifrån insatsen tills spetsen sticker igenom bron och ut i lockets ficka. Det är också så du trycker ut ett lock som sitter för hårt.
- **Svaret:** den podd där insatsen sitter fast och står rakt.
- **Raden:** `matt.md`, Testbiten, "Insatshål: 3,0, 3,2 eller 3,4 mm". Skriv att provet gjordes i provpodden.

### 3. Tappens hål i huvudet (B11): de tre små hålen i väggen

Hålen är Ø 2,2, 2,4 och 2,6, vågräta som i bakskalet och på samma höjd över bädden som lutaxeln. Väggen är 4 mm, som huvudets vägg vid tappen.

- Skruva en M2 på 12 mm genom en provpodd från lockets sida, som i roboten, så att spetsen sticker ut 4 till 5 mm ovanför insatsen. Stick in spetsen i hålen ett i taget och vrid podden.
- **Svaret:** det minsta hål där podden vrids fritt utan att skruven tar i.
- **Raden:** `matt.md`, Testbiten, "Tappens hål i huvudet: 2,2, 2,4 eller 2,6 mm".

### 4. Den håliga axeln (B11): axlarna

Axlarna är printade liggande, som den riktiga axeln. Den plana ytan undertill är den som ska låsa axeln i podden. Fickan för hornet sitter i den ena änden.

| Axel | Längd | Fickans spel per sida | Hålet genom axeln |
|---|---|---|---|
| 1 | 12 mm | 0 | 4,4 |
| 2 | 14 mm | 0,1 | 4,6 |
| 3 | 16 mm | 0,2 | 4,8 |

Kapa ett enarmat horn (det finns reserver). Lägg hornet i fickan och använd fickans ände som mall: kapa armen där fickan slutar, cirka 5 mm från mitten.

- **Fickan:** tryck in hornet med kuggarna utåt. **Svaret:** den axel där hornet går in hela vägen och sitter utan glapp när du vrider på det.
- **Hålet:** stick centrumskruven genom axeln från den släta änden, och sedan krysspårmejseln. **Svaret:** det minsta hål där skruvens huvud går igenom utan att ta i.
- Om hornet inte går in i någon ficka, eller är löst i alla: skriv det. Måtten för hornet är antagna (se nedan).
- **Raderna:** `matt.md`, Testbiten, "Hornets ficka i axeln: spel 0, 0,1 eller 0,2" och "Hålet genom axeln: 4,4, 4,6 eller 4,8 mm".

### 5. Lagret i huvudets vägg (B11): de fyra stora hålen i väggen

Hålen är vågräta, som i bakskalet, och väggen är 4 mm. Tre är runda med 0,1, 0,2 och 0,3 mm spel per sida. Det fjärde, längst till höger, är droppformat med 0,2 mm spel. Droppen hänger inte ned i taket men har en spets där huvudet vilar på axeln.

- Stick en axel genom varje hål och vrid den. Lyft och tryck axeln åt sidorna och känn efter glapp.
- **Svaret:** det runda hål där axeln vrids fritt med minst glapp. Säg också om droppen kändes bättre eller sämre än det runda hålet med samma spel, och om taket i de runda hålen hade hängt ned.
- **Raden:** `matt.md`, Testbiten, "Lagret i huvudets vägg: spel 0,1, 0,2 eller 0,3, och droppen".

### 6. Nackgallrets presspassning (B29): de tre stora hålen i plattan

Hålen har samma spel som lockens fickor: 0,06, 0,13 och 0,20 mm per sida, från vänster. Plattan är 2 mm, som bakskalets vägg. Plattans ovansida motsvarar bakskalets utsida.

- Tryck i en gallerskiva underifrån med fasen först, tills den ligger jäms med ovansidan.
- **Svaret:** det hål där skivan sitter kvar när plattan skakas, men går att trycka ut.
- Titta också på gallrets små hål: är alla 19 öppna?
- **Raden:** `matt.md`, Testbiten, "Nackgaller: spel 0,06, 0,13 eller 0,20".

### 7. Kablarnas mått: kammen fram

Kammen har tre grupper skåror, från vänster:

| Grupp | Skåror | Ger |
|---|---|---|
| 1, raka och smala | 0,9, 1,1, 1,3, 1,5 | Servokabelns tjocklek |
| 2, raka och breda | 2,8, 3,1, 3,4, 3,7, 4,0 | Servokabelns bredd |
| 3, runda i botten | 3,0, 3,4, 3,8, 4,2, 4,6, 5,0 | Strömkabelns ytterdiameter |

- Tryck ned kabeln uppifrån i skårorna. Servokabeln på högkant i grupp 1 och platt i grupp 2.
- **Svaret:** den minsta skåra där kabeln går ned till botten utan att klämmas. Det är ritmåttet för skåran i bygeln och i plattan, med skrivarens avvikelse inräknad.
- Förlängningskablarna är inte köpta. Prova dem i samma kam när de kommer.
- **Raderna:** `matt.md`, Formen, "Servokabelns bredd och tjocklek" och Strömkabeln, "Ytterdiameter". Skriv att det är skårans ritmått.

## Antaganden i testbit v3

Inget av detta är mätt. Det står också överst i `testbit_v3.py`.

| Antagande | Värde | Varifrån |
|---|---|---|
| Hornets nav, diameter | 7,0 | Hornets bredd vid axeln i `matt.md` |
| Hornets arm smalnar till 4,0 | 16 mm från mitten | Yttersta hålet 14,0 plus cirka 2 |
| Hornet kapas | 5 mm från mitten | Granskningen fråga 3 säger cirka 6. Kortare ger en smalare axel |
| Axelns ytterdiameter | 14,8 | Följer av fickan och 1,2 mm gods |
| Lockets tjocklek och fickans djup | 2,0 | Inte bestämt |
| Insatsernas längd | högst 4 mm | Inte uppmätta. Hålet är 5 mm djupt, som i v2 |
| Huvudets vägg vid axel och tapp | 4,0 | Granskningen fråga 3 |
| Lutaxelns höjd i bakskalets utskrift | 12 mm | B29 |
