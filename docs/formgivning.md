# Formgivning: Lo v1

Det här är formbeskrivningen för Los yttre: skal och finish. Besluten står som B23 till B29 i [decisions.md](decisions.md). Skisserna finns i [formskisser.html](formskisser.html), med den valda riktningen överst och de tre riktningar som valet gjordes från under den.

**Läget 2026-12-03:** inget är ritat i build123d och inget är printat. Måtten kommer från skisserna, sprängskissen och [matt.md](matt.md). Provat på riktigt är servofacket, skruvhålen och glasets passning i testbiten. Mått som väntar står i en egen tabell längre ned.

Riktningar: fram är dit skärmen pekar. Höger och vänster är Los egna, alltså tvärtom mot vad du ser framifrån.

## Idén

Ett ljust klot i en mörk bygel, på en kropp utan armar och ben, på en tunn platta.

- **Det mörka är det som rör sig.** Krage, bygel och poddar är bruna. Klotet som bärs och kroppen som står still är ljusa. Varför: kontrasten visar hur Lo fungerar, och den syns på håll även med svart skärm.
- **Bygeln är Los armar.** Den håller huvudet. Kroppen behöver därför inga egna armar eller ben. Varför: i den här skalan blir armar 5 mm stora knoppar, och det är de som drar Lo mot leksak.
- **Kanterna är fasade,** som på ett mätinstrument. Varför: skrivaren gör en 45° fas ren, medan en rundning blir trappsteg.
- **Lo känns igen på formen.** Inget namn, ingen gravyr och ingen text syns.

## Hela Lo

(Ändras av B36 och B37: med ägget Ø 82 × 50 på plattan Ø 130 × 9 blir Lo cirka 147 mm hög och lutaxeln cirka 116 mm över bordet. Tabellen gäller den förra kroppen.)

| Mått | Värde | Kommentar |
|---|---|---|
| Höjd över bordet | 125,5 mm | Fötter 2,5, platta 9, kropp 28, hals 14, bygel och glapp 10, huvud 62 |
| Bredd över poddarna | cirka 90 mm | |
| Platta | 76 × 120 mm | Ungefär samma yta som en datormus |
| Lutaxelns höjd över bordet | 94,5 mm | Där trycker ett finger på skärmen |
| Huvud mot kropp | 62 mot 38 mm | 1,6 gånger, som i B7 |

Jämfört med en mugg på 95 mm är Lo en mugg och en tredjedel. Står en skärms underkant 12 cm över bordet går Lo inte in under den. Huvudet är ett klot runt lutaxeln, så höjden ändras inte när Lo nickar.

## Regler för alla delar

- **Fas mot bädden, aldrig radie.** En 45° fas bär sig själv. En rundning börjar nästan vågrätt och blir ojämn utan stöd.
- **Den yta som syns mest läggs mot bädden.** Där blir plasten jämnast. Det gäller frontringens framsida, plattans ovansida, bygelns framsida och poddarnas utsidor.
- **Lagerlinjerna får synas, men ska följa formen.** Kravet på släta ytor i B7 gäller inte längre. Inget efterarbete krävs.
- **Lodräta väggar på det som printas stående.** Kurvor i planet blir exakta, kurvor i höjdled blir trappsteg.
- **Hål ritas minst Ø 2,0 mm.** I testbiten gick M2 fritt först i 2,4 mm, så hål blir cirka 0,3 mm mindre än ritat. Jag antar ett munstycke på 0,4 mm. Det står inte i `SKRIVARE.md`.
- **Skarvar mellan delar i samma färg ritas som skuggfogar,** 0,5 till 0,6 mm. Varför: en skarv som ska vara osynlig syns ändå, och då ser den ut som ett fel. En tydlig fog ser avsiktlig ut.
- **Skruvar visas ärligt men i ordning.** Bara M2. Allt går isär med insexnyckel 1,5 mm och en liten krysspårmejsel.
- **Inga stöd.** Varje del har en plan sida att ligga på.

## Färg

Palett DR10, samma som statusringen på skärmen och väggpanelen. Beslut B24.

| Färg | Kod | Delar | Filament, kandidater |
|---|---|---|---|
| Ljus grågrön | `#D3D8D2` | Frontring, bakskal, kropp, platta, lock | Polymaker Panchroma Matte, Muted White eller Askgrå |
| Brun | `#5B4A3B` | Krage, bygel, poddar, poddlock, hålig axel, nackgaller | Panchroma Matte Earth Brown. Reserv: Charcoal Black |
| Röd, signalfärg | `#E6423A` | Bara transportlåsets knopp | En rest eller ett prov, under 1 g |

- **Varför ljust:** en ljus matt yta visar damm och fingeravtryck minst. Den är fortfarande grå, men ser färdig ut. Mellangrått är färgen på en prototyp, och det valdes bara för att det fanns hemma.
- **Varför brunt och inte svart:** glaset är svart. Med svart bygel skulle skärmen och bygeln läsas som samma sak. Blir det bruna för varmt mot glaset är Charcoal Black reserven.
- **Varför en enda röd detalj:** en signalfärg ska betyda något. Röd knopp framtill betyder att huvudet är låst.
- **Statusringen på skärmen** hämtar sina färger ur samma palett (grön `#0D703F`, röd `#E6423A`), så att skärm och skal hör ihop.
- **Tonerna är inte jämförda mot färgprov.** Filamenten är kandidater. Jämför innan köp. Det går åt två spolar och lite rött.
- **Ingen grå prototyp.** Delarna printas i slutfärg från början.

## Delarna

### Frontring

- **Form:** plan ring runt skärmen med skarp ytterkant. Bakom ringen fortsätter delen som en bit av klotet fram till skarven.
- **Mått:** ytterdiameter 50 mm, öppning Ø 43 mm, plan bredd cirka 3,5 mm. En läpp på 0,8 mm går över glasets kant. Delen är 8,8 mm djup. (Ritat 2026-12-06: läppen är 1,0 mm tjock och står 1,1 mm framför glaset, så delen blir cirka 9,1 mm djup. Ringen hålls av tre pelare som går bakåt längs bakskalets insida.) Glasets ficka har 0,15 mm spel per sida, provat i testbiten.
- **Färg:** ljus.
- **Skarv:** mot bakskalet, 8 mm bakom glasets framsida och 12 mm framför lutaxeln. Ritas som en skuggfog på 0,6 mm.
- **Skruvar:** inga synliga. Ringen bär inte kortet (B29). Hur ringen hålls avgörs i skelettet.
- **Ligger:** framsidan mot bädden. Lagerlinjerna går som ringar runt skärmen.
- **Varför:** ringens framsida är det man tittar mest på, och den får skrivarens jämnaste yta. Läppen skyddar glasets kant om Lo välter framåt.
- **Att tänka på:** första lagret flyter ut lite. Läppens kant fasas 0,2 mm för att bli skarp.
- **Balans:** ringen lägger cirka 20 gram-millimeter framför lutaxeln. Kortet väger 14 g, och huvudet är då cirka 80 gram-millimeter framtungt utan ringen (se [matt.md](matt.md)).

### Skärmen och den svarta kanten

- Glaset är Ø 44,77 mm men bilden bara Ø 36,96 mm. Det ger en svart kant på cirka 4 mm.
- **Öppningen Ø 43 visar 3 mm av kanten.** Den blir urtavlans kant, som på en klocka. Varför: en kant som göms halvt ser ut som ett misstag. En kant som visas helt och ramas in ser avsedd ut.
- **I firmware ritas en tunn linje längst ut i bilden,** så att bildens slut ser ritat ut i stället för att bara ta slut.
- **Avstängd** är Lo en svart skiva i ett ljust klot. Det liknar en lins eller ett öga.
- **Fingrar:** glaset torkas av. Läppen ger en kant där damm kan samlas.

### Bakskal

- **Form:** klot runt lutaxeln. Bakhuvudet är nästan ett halvt klot.
- **Mått:** Ø 62 mm, 2 mm vägg. Öppning Ø 22 mm mitt i nacken för nackgallret. (Ritat 2026-12-06: gallret trycks in inifrån mot en kant, så den synliga öppningen blir Ø 20.)
- **Färg:** ljus.
- **Skruvar:** tre M2 i försänkningar, i en triangel på en cirkel Ø 47 mm. En sitter rakt upp, två snett nedåt. (Ritat 2026-12-06: M2x8 i runda försänkningar Ø 4,4 på en cirkel Ø 45,6, de nedre 25° under vågrätt. De gängar i frontringens pelare.) (Ersatt av B38 2026-12-12: tre M2x6 från sidan, strax bakom skarven, rakt upp och 20° under vågrätt. De gängar i korta klackar på ringen. Bakhuvudet har inga skruvar.) Framifrån syns ingen, rakt från sidan skymtar en. Vad de skruvas i avgörs i skelettet. Satsens längsta skruv är 20 mm.
- **Hål:** lagret för den håliga axeln på vänster sida och hålet för tappen på höger (B11). Mikrofonhålet, se nedan.
- **Ligger:** öppningen mot bädden. Lagerlinjerna går som ringar runt nacken.
- **Varför öppningen i nacken:** närmast mitten kliver varje lager ut mer än 0,5 mm, och där blir ytan som sämst. Öppningen tar bort just den biten och ger den till gallret.
- **Varför synliga skruvar:** dolda skruvar kräver pluggar, och pluggar syns som ringar ändå. Tre skruvar i en triangel är ett mönster.

### Nackgaller

- **Form:** rund skiva med prickmönster, infälld i nacken.
- **Mått:** Ø 21,4 mm i en öppning på Ø 22. 19 hål Ø 2 mm: ett i mitten, sex runt det och tolv ytterst, med 3,6 mm mellan hålen. Hålen blir cirka Ø 1,7 i utskrift.
- **Färg:** brun.
- **Fäste:** trycks i från insidan mot en kant. Passningen är inte provad.
- **Ligger:** utsidan mot bädden.
- **Funktion:** högtalaren sitter bakom (B29). Den som sitter mitt emot ser baksidan, och den får en egen detalj.

### Mikrofonhål

- **Mått:** ett hål Ø 2 mm i bakskalet.
- **Plats:** klotets undersida på Los högra sida, ovanför bygeln. Där sitter mikrofonen på kortet. Hålet hamnar cirka 20 mm bakom kortet.
- **Varför där:** ringen får vara hel. I viloläget syns hålet inte framifrån.
- **Inte provat:** om Lo hör bra genom det. Hör Lo dåligt flyttas hålet fram mot skarven, och då syns det framifrån. Mikrofonen används inte i v1.

### Bygel

- **Form:** plant band i en halvcirkel under huvudet, från podd till podd.
- **Mått:** 6 mm tjockt och 12 mm brett, med 0,8 mm fas. Insidan ligger 4 mm från klotet.
- **Färg:** brun.
- **Detaljer:** servokablarna ligger synliga i en skåra på baksidan, från kragen upp till höger podd. Deras brunt, rött och orange ligger nära paletten. Skårans mått avgörs av kablarna, som inte är mätta.
- **Skruvar:** mot kragen underifrån, dolda (B9). Mot poddarna, se nedan.
- **Ligger:** platt, med framsidan mot bädden och skåran uppåt. Lagerlinjerna följer bågen.
- **Varför plant band:** det är den form som blir bäst när bygeln ligger på bädden. Glappet mot klotet är lika brett i alla lägen, eftersom huvudet är ett klot runt lutaxeln.

### Poddar och lock

- **Form:** två runda nav mitt på lutaxeln, ett på varje sida.
- **Mått:** Ø 20 mm och 10 mm breda. Ett infällt lock Ø 15 mm på utsidan (B35).
- **Färg:** brun, även locken.
- **Egna delar** (B28). Bygelns ände går in i ett spår i podden, så att formen tar lutservots vridkraft. En M2 håller ihop fogen. Fogen är inte ritad.
- **Bakom locken:** centrumskruven genom den håliga axeln på vänster sida, tappen på höger (B11). Locken trycks i. Passningen är inte provad.
- **Ligger:** stående, med utsidan mot bädden.
- **Varför runda:** ett runt nav säger axel. En hög kapsel säger öra.

### Krage

- **Form:** rund hals mellan kropp och bygel, med fasad topp.
- **Mått:** Ø 32 mm. Halsen är 14 mm hög med glappet mot kroppen. Toppen smalnar i 45° till Ø 21 mm.
- **Färg:** brun.
- **Skarv:** 0,6 mm glapp mot kroppen. Kragen sitter mitt över kroppens runda rygg, så glappet ser likadant ut i alla vridlägen.
- **Ligger:** stående.
- **Varför brun:** kragen vrids med huvudet. Gränsen mellan brunt och ljust är gränsen mellan det som rör sig och det som står still.

### Kropp

(Ersatt av B36 2026-12-06: kroppen blir ett ägg. Måtten är inte låsta. Skissen står i [formskisser.html](formskisser.html). Texten nedan gäller den förra kroppen.)

- **Form:** rak mage, rund rygg kring vridaxeln, lodräta väggar. Inga armar eller ben.
- **Mått:** 38 mm bred, 43,5 mm djup, 28 mm hög. Främre hörnen har 6 mm radie. Ryggen är en halvcirkel med 19 mm radie. 1,5 mm fas upptill och 0,5 mm nertill.
- **Färg:** ljus.
- **Skarv:** fasen nertill ger en skuggfog mot plattan.
- **Skruvar:** underifrån genom plattan, två fram och en bak. Inga syns. Lägena avgörs i skelettet.
- **Inuti:** vridservot i mitten. Lödda skarvar, diod och kondensator i facken bredvid och bakom (B26). Det är inte ritat.
- **Ligger:** stående på sin plana undersida. Lagerlinjerna blir jämna vågräta varv.
- **Varför rund rygg:** vridaxeln sitter 5,5 mm bakom mitten på en fyrkantig kropp (B9). En rund krage hamnar då snett och sticker ut baktill. Med rund rygg sitter kragen mitt över.
- **Plats på plattan:** magen står 31,5 mm innanför plattans framkant, ryggen 45 mm innanför bakkanten.

### Platta och lock

(Ersatt av B36 och B37 2026-12-06: plattan blir rund, Ø 130 × 9 mm, med gummilist runt kanten och tre bitar plattjärn 30 × 6 × 85 mm. Texten nedan gäller den förra plattan.)

- **Form:** tunn avlång platta med rundade hörn. Beslut B25.
- **Mått:** 76 × 120 × 9 mm, hörnradie 8 mm, 1,5 mm fas runt ovansidan. Framkanten ligger 56 mm framför vridaxeln och bakkanten 64 mm bakom.
- **Färg:** ljus, även locket.
- **Lock:** hela undersidan, 1,4 mm tjockt och indraget 1,5 mm. Plattan ser då ut att sväva 2 mm över bordet. Skruvas underifrån med M2.
- **Inuti:** tre bitar plattjärn 30 × 6 × 68 mm, cirka 290 g. En springa på 5 mm fram för kroppens skruvar och en på 18 mm bak för strömkabeln. Tjockleken är 1,4 mm ovansida, 6 mm stål, 0,2 mm spel och 1,4 mm lock.
- **Ligger:** upp och ned, med ovansidan mot bädden. Fasen hamnar då mot bädden.
- **Varför tunn:** den gamla sockeln på 16 mm var den del som mest liknade en låda. Massivt stål gör att 9 mm räcker.
- **Det här blev inte löst:** bakom kroppen finns 45 mm tom platta. Den behövs mot tippning, och den samlar damm.

### Fötter

(Ersatt av B37: en gummilist runt plattans kant.)

- Fyra självhäftande gummifötter i 0,5 mm djupa försänkningar i locket.
- De sitter 3 mm innanför plattans kant. Varför: Lo tippar runt fötterna, inte runt plattans kant. Varje millimeter inåt kostar cirka 0,05 N.
- Skisserna antar Ø 10 × 2,5 mm. Fötterna är inte mätta.

### Strömkabel

- **Plats:** ut genom en skåra i plattans högra sida, 20 mm bakom vridaxeln, i höjd med kroppens rygg. Beslut B27.
- **Skåran** är öppen nedåt och stängs av locket. Då behöver inget träs genom ett hål.
- **Dragavlastning:** kabeln kläms i en S-kurva mellan tappar i plattans bakre springa, eller mellan ribbor som locket trycker ihop. Vilket avgörs när kabeln är mätt.
- **Varför på sidan:** mitt bak på en sittande figur ser kabeln ut som en svans. På höger sida hamnar den på samma sida som servokablarnas slinga, och baksidan blir ren.

### Transportlås

- **Form:** en liten röd knopp på M2-skruven som låser huvudets lutning (B17).
- **Mått:** Ø 5 mm, cirka 4 mm hög.
- **Färg:** röd. Los enda färg utanför skärmen.
- **Två lägen:** när den låser sitter den i bygelns undersida och skymtar framifrån i glappet under huvudet. Annars parkeras den bak på bygeln, så att skruven inte kommer bort.
- **Inte ritat:** var låshålet i huvudet sitter.

## Skruvar och skarvar som syns

| Varifrån | Skruvar | Skarvar |
|---|---|---|
| Framifrån | Inga | Glaset mot läppen, glappet mot bygeln |
| Från sidan | En av bakskalets skymtar | Skarven mellan frontring och bakskal, poddens lock |
| Bakifrån | Tre på bakhuvudet | Nackgallrets kant, kragen mot kroppen |
| Underifrån | Lockets skruvar | Lockets kant |

## Lagerlinjer per del

| Del | Ligger på bädden | Lagerlinjerna |
|---|---|---|
| Frontring | Framsidan ned | Ringar runt skärmen |
| Bakskal | Öppningen ned | Ringar runt nacken |
| Nackgaller, poddlock | Utsidan ned | Syns inte |
| Bygel | Platt, framsidan ned | Följer bågen |
| Poddar | Stående, utsidan ned | Ringar runt lutaxeln |
| Krage, kropp | Stående | Vågräta varv |
| Platta | Upp och ned | Vågräta varv på kanten |
| Lock | Platt | Syns inte |

Slå på Lagerlinjer i [formskisser.html](formskisser.html) för att se dem, förstorade åtta gånger.

## I rörelse

- Rörelserna är som i B10: vrid ±40°, lut -5° till +18°, viloläge +10°. Skisserna visar varje ytterläge, båda på en gång och +25°.
- **Glappet mellan klot och bygel är 4 mm i alla lägen.**
- **Ringen går fri från bygeln** i hela lutområdet, också vid +25°.
- **Det enda som rör sig utöver huvudet** är servokablarnas slinga vid höger podd. Slingans längd provas i etapp 5.

## Tippning

Uppskattat, med snöret i skärmhöjd som i tipprovet och runt fötternas kant. Stål 290 g, övriga delar cirka 160 g med kortets vägda 14 g.

| Riktning | Tippar vid cirka |
|---|---|
| Bakåt, tryck på skärmen | 2,7 N |
| Bakåt, huvudet vridet 40° | 2,5 N |
| Framåt | 2,5 N |
| Rakt åt sidan | 1,6 N |
| Kravet i checklistan, 250 g bakåt | 2,45 N |

- Sockeln i B19 ger cirka 2,7 N bakåt räknat på samma sätt. B16 och B19 räknade med trycket 9 cm upp och runt sockelns kant, och fick därför 3,2 N.
- Med vridet huvud finns ingen marginal mot kravet. Där är det plattans bredd som begränsar.
- Varje millimeter platta bakåt ger cirka 0,05 N.
- Reserv om provet inte håller: en längre platta med samma tre stålbitar. Mot vridet huvud hjälper en bredare platta.

## Mått som väntar

| Mått | Avgör | Beslut |
|---|---|---|
| Plattjärnets verkliga bredd och tjocklek | Fickorna i plattan. Varmvalsat stål har rundade kanter | B25 |
| Strömkabelns ytterdiameter | Skåran i sidan och dragavlastningen | B27 |
| Gummifötternas diameter och höjd | Försänkningarna, skuggfogen och totalhöjden | B25 |
| Kondensatorns diameter och längd | Om den ryms i kroppen | B26 |
| Skarvarnas och diodens mått | Om de ryms i kroppen eller läggs i plattan | B26 |
| Servokablarnas bredd och tjocklek | Skåran i bygeln | B21 |
| J9:s avstånd från kortets mitt | Om bygelkablarna går fria från lutservot. Vilken podd som får axeln och vilken sida kablarna går på. (Ur Waveshares modell 2026-12-06: 14,3 mm åt Los högra sida, se [matt.md](matt.md).) | B20, B29 |
| Hålbildens läge mot glasets mitt | Var kortets tre fästen hamnar bakom lutservot. (Ur Waveshares modell 2026-12-06, se [matt.md](matt.md).) | B29 |
| Högtalarens mått och sladdlängd | Nackgallrets diameter, och om högtalaren når dit | B29 |
| Mikrofonens läge från kortets mitt | Var hålet hamnar | B29 |
| Den håliga axelns diameter | Poddens minsta diameter | B11, B28 |
| Presspassning för poddlock och nackgaller | Om de sitter utan lim | B28 |
| Filamentens ton mot färgprov | Vilka spolar som köps | B24 |
| M2-skruvarnas färg i satsen | Hur mycket de tre skruvarna bak syns | B23 |

Raderna för mätningarna finns i [matt.md](matt.md).

## Förslag som rör skelettet

De här sakerna behövs för formen men är inte bestämda. De ritas när skelettet ritas.

- **Kortets bärare.** Kortet skruvas bakifrån i sina distanser. Mellan distanserna och lutservots framsida finns cirka 3 mm, och distansen nere på Los högra sida hamnar troligen bakom servot.
- **J9 mot lutservot.** J9 sitter på samma sida som servots kropp. Med bygelkablar når J9 cirka 22 mm bakom glaset, och servot ligger mellan 14 och 26 mm. Vänds servot byter poddarna roll, och servokablarna och strömkabeln byter sida. Formen är lika på båda sidor.
- **Fogen mellan podd och bygel.** Spår som tar vridkraften, en M2 som håller ihop.
- **Kroppens fack.** Skarvar, diod, kondensator och vridservots kabel ska rymmas bredvid och bakom servot. Ryms de inte läggs skarvar och diod i plattans bakre springa.
- **Kroppens skruvar och kabelhålet** i plattans ovansida.
- **Låshålet för transportlåset** i huvudet.
- **Sprängskissen** visade sockeln i B19 och Wago-klämmorna. Uppdaterad 2026-12-04 efter B23 till B29. Skelettets delar i listan ovan är inte ritade där.

## Prövat och valt bort

Inget slängs. Det här prövades och valdes bort, med skälet. Skisserna av B och C och de fyra varianterna av A står kvar i [formskisser.html](formskisser.html).

### Riktningar

- **B. Sten.** En enda mjuk, grå form, som silhuett C skissades i B7: tjock ring, höga poddar, runda armar och ben, dolda skruvar bakom fem pluggar. Valdes bort för att den arbetar mot skrivaren: rundningar uppåt blir trappsteg, och i en enda färg är skarvar och lagerlinjer det enda ögat har att titta på. Den tjocka ringen lägger också cirka 40 gram-millimeter framför lutaxeln.
- **C. Visir.** Mörkt huvud där glas, ring och skal smälter ihop, med allt i liv. Dennis andra val. Valdes bort för att mörk matt plast visar damm och fingrar mest, och för att glas i liv är den osäkraste passningen. Det är den riktning som löser den svarta kanten bäst, och den jag skulle välja om Lo ska vara mörk.

### Huvudet

- **Glas i liv, utan ring.** Renare, men glasets kant ligger oskyddad om Lo välter, och springan runt glaset syns. Prövat som variant 2 och 4 av A.
- **Tjock vulst runt skärmen** (B7, B). Börjar som en rundning mot bädden och hänger fritt de första lagren.
- **Mikrofonhål i ringens nederkant.** Omgång 1. Valdes bort när kortet mättes: mikrofonen sitter nere till höger, och ringen blir renare utan hål.
- **Ljudhål under hakan** (B) **och en krans av prickar direkt i skalet** (C). Prickarna hamnar i bakskalets trappstegade topp.
- **Dolda skruvar bakom pluggar** (B). Pluggarna syns som ringar ändå, och fem presspassningar ska provas.

### Färg

- **Mellangrått** (B7, palett DR03 i B). Det valdes för att det fanns hemma och för en prototyp. Mellangrå matt plast visar form och fel tydligast.
- **Mörk palett, DR07:** antracit `#292A2E` med gråviolett `#50474C` och korall `#E15E3E`. Prövat som variant 3 och 4 av A. Döljer lagerlinjer bäst, men också idén med ljust klot i mörk bygel. Gråviolett hittade jag inte säkert som filament, och palettens statusfärger blir svaga mot svart skärm.
- **Korallfärgade pluggar i axlarna** (C). Två signaldetaljer i stället för en.

### Poddar och bygel

- **Höga poddar som i B.** Stående kapslar på var sida om huvudet läses som öron eller hörlurar.
- **Riktiga öron.** Två små toppar på huvudets ovansida. Öron är tillåtna igen, men Dennis valde runda nav. Inte skissat.
- **Bred vagga som i C.** 16 mm djup bygel med klotformad insida. Inte vald.
- **Poddar i ett stycke med bygeln.** Då blir poddarna raka klackar, eftersom runda nav inte går att printa liggande utan stöd.

### Kropp, sockel och platta

- **Armar och ben** (B7). Armarna blev skenor i A och linjer i C. Dennis tog bort dem: bygeln är armarna.
- **Sockeln 76 × 104 × 16 mm** (B19). Dubbelt så bred som kroppen och den del som mest liknade en låda.
- **Kroppen breder ut sig mot bordet,** som en kägla utan synlig platta. Inte skissat.
- **Rund fot,** cirka Ø 104 mm. 28 mm bredare på bordet. Inte skissat.
- **Fat bakom Lo** för gem och småsaker. Inte skissat.
- **Platta 76 × 112 mm med Lo i mitten.** Först vald. Ger cirka 2,4 N mot kravet 2,45 N när tippningen räknas i skärmhöjd.
- **4 mm längre i varje ände,** med Lo kvar i mitten. Cirka 2,6 N. Dennis valde 8 mm bakåt i stället, som ger mest marginal.
- **Lo cirka 10 mm längre fram** på plattan 76 × 112 mm. Cirka 0,2 N till.
- **Tjockare platta** med två lager stål längst fram, cirka 15 mm. Nästan lika tjock som sockeln i B19.
- **Tjockare stål, 30 × 8 mm.** Hittades inte i byggvaruhusen.

### Vikt, kablar och skarvar

- **Stålet som finns hemma** (muttrar och brickor). Det är till hälften luft och kräver cirka 16 mm höjd.
- **Wago-klämmor** (B8, B13, B21). De kräver ett kopplingsfack, och det var det som gjorde sockeln hög.
- **Köpta krympskarvar med lodring.** Ingen lödkolv behövs, men det är en ny köpdel och skarvarna blir längre.
- **Strömkabel mitt bak** (B22). Ser ut som en svans på en sittande figur.
- **Kabeln på vänster sida.** Då hamnar strömkabeln och servokablarna på var sin sida.
- **Servokablarna under ett lock** (C). Ett lock som måste passas in, för att dölja kablar vars färger redan ligger nära paletten.

## Tillval, inte krav

- Skarven mellan frontring och bakskal kan slipas lätt om den blir ojämn.
- Lagerlinjerna på bakskalet kan slipas och lackas matt. Det ändrar tonen, så lacka då alla ljusa delar.
