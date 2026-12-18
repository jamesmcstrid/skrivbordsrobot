# Kontext för AI-sessioner

Liten skrivbordsrobot med ESP32-S3, rund skärm och två servon. Läs [README.md](README.md) först.

## Konventioner

- Svenska i dokumentation och commit-meddelanden. Inga tankstreck (em dash), inget säljigt språk.
- Dennis kör allt som rör hårdvara, flashning, `sudo` och systeminstallationer. AI:n skriver filer och ger kommandona som numrerade steg.
- Gör en skrivskyddad inventering innan något befintligt ändras.
- Fil- och mappnamn i kebab-case utan å, ä, ö.
- Inga nätverksuppgifter eller Wi-Fi-lösenord i repot. Sådant ligger i en gitignorerad fil.
- Skalet ritas i build123d, på samma sätt som i repot `3dprint`. Mät de faktiska delarna innan måtten låses.
- Läs databladet och pinout för exakt det kort som köpts innan pinnar väljs. Gissa inte från minnet.

## Var saker ligger

| Sökväg | Innehåll |
|---|---|
| `LICENSE`, `NOTICE` | Apache 2.0 för repot. `NOTICE` listar filer från andra och deras villkor. En ny fil från någon annan läggs till där |
| `docs/bom.md` | Inköpslista med status |
| `docs/decisions.md` | Beslut med motivering, och öppna beslut |
| `docs/build-log.md` | Datum och vad som gjordes |
| `docs/matt.md` | Uppmätta mått på delarna |
| `docs/granskning-v1.md` | Granskning inför v1: mekanik, kopplingsschema, byggplan i etapper, firmwareplan |
| `docs/fardig-v1.md` | Checklista för när v1 är färdig |
| `docs/sprangskiss.html` | Sprängskiss i 3D över alla delar. Utkast, inte ritning. Visar formen efter B23 till B29. Antagna mått står på sidan |
| `docs/formgivning.md` | Formbeskrivning: varje del med form, mått, färg, skarvar, skruvar och lagerriktning. Även det som valdes bort |
| `docs/formskisser.html` | Skisser över formen: vald riktning Ägg med bygel (B36) överst, sedan riktning A med den förra kroppen (B23) och de tre riktningar som valet gjordes från |
| `docs/ansikte-skiss.html` | Rörlig skiss av ansiktet: elva uttryck, tårar, svett och munnen när Lo pratar (B30). Utkast, inte firmware |
| `docs/beteende-skiss.html` | Skiss av beteendet: händelser knuffar pigghet, humör och oro, och uttrycket väljs ur värdena (B32, F3). Har också buden utifrån och två reglage för natt och trygghet (B40, B41): blocket MODELL jämförs steg för steg mot `beteende` i `firmware/lo`, så en ändring i modellen görs lika på båda ställena. Visar också huvudets rörelse, blocket RORELSE, som `servo` och `rorelse` i `firmware/lo` och `firmware/rorelse-test` jämförs mot. Utkast, inte firmware |
| `docs/laten-skiss.html` | Skiss av lätena: sju korta läten i tre klangfärger, samma räknesätt som `firmware/ljud-test` (F4). Utkast, inte firmware |
| `docs/kopplingsschema.html` | Kopplingsschemat för bordet i etapp 3: J9 som på kortet, kopplingsplattan med S1, S2 och S3, servona och strömkabeln. Bild, hål för hål och ordningen |
| `docs/ryggskarm-skiss.html` | Skiss till förslag F5: Lo på telefonens rygg, med skärmkortet på en MagSafe-powerbank. Form, hur delarna hänger ihop och stegen 0 till 7. Utkast, inget är byggt |
| `docs/testbank.html` | Bildguide för servotestbänken (WROOM, kopplingsplatta, mittläge) |
| `firmware/servo-test/` | PlatformIO-testprogram för servon på WROOM-32 |
| `firmware/display-test/` | PlatformIO-testprogram för skärmkortet: färger, ansikte och pektest. Provat på kortet |
| `firmware/ansikte-test/` | PlatformIO-testprogram som visar ansiktet i rörelse och mäter bilder per sekund (B30). Läs `README.md` i mappen |
| `firmware/lo/` | Robotens firmware: ansiktet styrt av beteendemodellen (F3), med händelser från `sinnen` (pekyta och rörelsesensor), huvudet med två servon (`huvud`, `rorelse`, `servo`, `lim-ledc`: blicken leder, hållning per uttryck, spärr i säkert läge, stopp vid vält), skyddet (räknare, säkert läge, vakthund), nätet (Wi-Fi, uppdatering med väg tillbaka) och släckt läge (`slackt`: tre snabba tryck gör skärmen svart och servona tysta, B39). Livet i `liv` (B40, B41): bud utifrån över Wi-Fi (`bud`, UDP-port 4210, skickas med `verktyg/bud.py`), dygnsrytm ur klockan från nätet (`dygn`) och tryggheten som sparas på kortet (`minne`). Statusringen och texten ovanpå ansiktet i `status`. Hemmet för `sinnen`, `servo`, `rorelse`, `skydd`, `intyg`, `nat` och `verktyg/hemligt.py`. Wi-Fi-uppgifterna i `hemligt.ini` (gitignorerad), mallen `hemligt-mall.ini`. Allt utom `main.cpp`, `rorelsesensor.cpp`, `skydd-kort.cpp`, `nat.cpp`, `lim-ledc.cpp`, `bud-kort.cpp`, `dygn-kort.cpp` och `minne-kort.cpp` saknar Arduino-kod och går att provköra på en dator. `nat`, `skydd`, `skydd-kort` och `intyg` delas med `firmware/skydd-test` och ändras inte utan att kopian följer med: nytt som rör kortet läggs i egna filer. Läs `README.md` i mappen |
| `firmware/lo/test/` | Prov på datorn. `make` jämför modellen med beteendeskissen och provar ritningen, klockan, sinnena, takten och hela kedjan från sensor till uttryck, servona och rörelsen mot skissens block RORELSE, kopplingen till huvudet, och skyddet, intyget, `hemligt.py`, statusringen, trippeltrycket, buden, dygnet, minnet och livet. `make bilder` ritar bilder av ansiktet. På en Mac utan `g++`: `make CXX="clang++ -isysroot <sökväg till SDK>"` |
| `firmware/sensor-test/` | Loggprogram för rörelsesensor och pekyta, med en kopia av `sinnen` från `firmware/lo` och Waveshares drivrutin för QMI8658. Prov på datorn i `test/` |
| `firmware/text-test/` | Testprogram för text utan LVGL: tre typsnitt, textritning rad för rad och prov på datorn |
| `firmware/ljud-test/` | Testprogram som spelar lätena (F4). Prov på datorn: `sh firmware/ljud-test/test/kor-prov.sh` |
| `firmware/rorelse-test/` | Bänkprogram för WROOM med modulerna `servo` och `rorelse` (B10, B14). Modulernas hem är `firmware/lo` sedan 2026-12-05, kopiorna här har samma kod. Prov på datorn: `make` i `test/`. Inte provat på bänken |
| `firmware/skydd-test/` | Testprogram för `skydd`, `intyg` och `nat` (B18, B33). Modulernas hem är `firmware/lo` sedan 2026-12-05, kopiorna här har samma kod. Wi-Fi-uppgifterna i `hemligt.ini` (gitignorerad), mallen `hemligt-mall.ini`. Prov på datorn: `make` i `test/` |
| `firmware/mikrofon-test/` | Testprogram som visar mikrofonens ljudnivå och skillnaden mot en referens, för mikrofonhålet (B29). Prov på datorn: `make` i `test/` |
| `hardware/skarmkort/` | Waveshares STEP-modell och måttritning för skärmkortet med glas, och lägen ur modellen. Nollpunkten är glasets mitt |
| `hardware/skal/` | Skalet. `README.md` i mappen har provanvisningen för testbit v3 |
| `firmware/` | PlatformIO-projekten, ett per mapp. Robotens firmware är `firmware/lo/`, de andra är testprogram |
