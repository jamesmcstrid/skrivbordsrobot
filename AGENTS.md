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
| `docs/bom.md` | Inköpslista med status |
| `docs/decisions.md` | Beslut med motivering, och öppna beslut |
| `docs/build-log.md` | Datum och vad som gjordes |
| `docs/matt.md` | Uppmätta mått på delarna |
| `docs/granskning-v1.md` | Granskning inför v1: mekanik, kopplingsschema, byggplan i etapper, firmwareplan |
| `docs/fardig-v1.md` | Checklista för när v1 är färdig |
| `docs/sprangskiss.html` | Sprängskiss i 3D över alla delar. Utkast, inte ritning. Visar läget före B23 till B29 |
| `docs/formgivning.md` | Formbeskrivning: varje del med form, mått, färg, skarvar, skruvar och lagerriktning. Även det som valdes bort |
| `docs/formskisser.html` | Skisser över formen: vald riktning (B23) överst, de tre riktningar som valet gjordes från under den |
| `docs/ansikte-skiss.html` | Rörlig skiss av ansiktet: elva uttryck, tårar, svett och munnen när Lo pratar (B30). Utkast, inte firmware |
| `docs/beteende-skiss.html` | Skiss av beteendet: händelser knuffar pigghet, humör och oro, och uttrycket väljs ur värdena (B32, F3). Utkast, inte firmware |
| `docs/testbank.html` | Bildguide för servotestbänken (WROOM, kopplingsplatta, mittläge) |
| `firmware/servo-test/` | PlatformIO-testprogram för servon på WROOM-32 |
| `firmware/display-test/` | PlatformIO-testprogram för skärmkortet: färger, ansikte och pektest. Provat på kortet |
| `firmware/ansikte-test/` | PlatformIO-testprogram som visar ansiktet i rörelse och mäter bilder per sekund (B30). Läs `README.md` i mappen |
| `hardware/skal/` | Skalet |
| `firmware/` | PlatformIO-projektet |
