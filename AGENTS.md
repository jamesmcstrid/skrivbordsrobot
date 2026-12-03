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
| `docs/sprangskiss.html` | Sprängskiss i 3D över alla delar. Utkast, inte ritning |
| `docs/testbank.html` | Bildguide för servotestbänken (WROOM, kopplingsplatta, mittläge) |
| `firmware/servo-test/` | PlatformIO-testprogram för servon på WROOM-32 |
| `hardware/skal/` | Skalet |
| `firmware/` | PlatformIO-projektet |
