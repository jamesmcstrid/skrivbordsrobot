# Skyddstest: omstarter, säkert läge och uppdatering via nätet

Testprogram för skärmkortet (Waveshare ESP32-S3-Touch-LCD-1.46). Det provar modulerna `skydd` och `nat` ur planen (B18, [granskningen](../../docs/granskning-v1.md) del 5) innan de flyttas in i `firmware/lo`:

- räknare för omstarter per orsak, sparade i kortets minne
- säkert läge efter tre onormala omstarter i rad
- vakthund på huvudslingan, 5 sekunder
- Wi-Fi med uppgifter ur en fil som git inte ser
- uppdatering via Wi-Fi med lösenord
- vägen tillbaka: en ny version som inte intygar sig själv ersätts av den förra

Det hänger ihop med fyra punkter i [checklistan](../../docs/fardig-v1.md): säkert läge, uppdatering via Wi-Fi, en trasig uppdatering backar, och Wi-Fi-uppgifterna i en gitignorerad fil. Kortet byggs in i huvudet, så uppdatering via nätet måste fungera innan dess.

**Modulernas hem är `firmware/lo` sedan 2026-12-05.** `skydd`, `intyg`, `nat`, `skydd-kort`, `verktyg/hemligt.py` och `hemligt-mall.ini` är kopierade dit och kopplade in i [Lo](../lo/README.md#skyddet-och-nätet). Filerna här har samma kod, bara kommentaren överst om hemmet skiljer. Proven `skydd-prov.cpp`, `intyg-prov.cpp` och `hemligt-prov.py` finns i båda mapparna och är lika. Ändras något görs det i `firmware/lo` och kopieras hit. `ring` och `main.cpp` stannar här: Lo ritar statusringen ovanpå ansiktet med modulen `status` i stället. Det här testprogrammet är kvar som det var och provas på kortet först.

## Läget

- **Kompilerat med PlatformIO 2026-12-05,** alla fyra miljöerna. Koden skrevs på en dator utan PlatformIO, och `main.cpp`, `nat.cpp` och `skydd-kort.cpp` var bara syntaxprovade mot egna stubbar. Kompilatorn hittade inga fel och inga varningar i projektets egna filer, inte heller med `-Wall -Wextra`, och inget behövde ändras.

  | Miljö | Utan `hemligt.ini` | Med påhittade uppgifter |
  |---|---|---|
  | `esp32-s3-devkitc-1` | flash 6,5 % (423 604 byte), RAM 6,9 % (22 624 byte) | flash 15,8 % (1 038 280 byte), RAM 15,6 % (51 260 byte) |
  | `ota` | som ovan | som ovan |
  | `ota-trasig-krasch` | flash 6,5 % (423 748 byte), RAM 6,9 % | flash 15,8 % (1 038 408 byte), RAM 15,6 % |
  | `ota-trasig-utan-nat` | flash 6,5 % (423 656 byte), RAM 6,9 % | flash 7,9 % (517 400 byte), RAM 8,3 % (27 136 byte) |

  Utan `hemligt.ini` är Wi-Fi-namnet tomt, och kompilatorn tar bort koden för Wi-Fi och uppdatering. Därför är bygget med uppgifter mer än dubbelt så stort, utom `ota-trasig-utan-nat`, som aldrig startar Wi-Fi. Uppgifterna i provbygget var påhittade, och filen togs bort direkt efteråt. Byggs en `ota`-miljö utan `hemligt.ini` skriver plattformen "Error: Please specify IP address or host name of ESP device ...", eftersom ingen adress finns. Bygget går ändå igenom. Det är bara uppladdningen som behöver adressen.
- Inte provat på kortet.
- `skydd`, `intyg`, `ring` och `verktyg/hemligt.py` är provkörda på en dator (se Prov på datorn).

## Skärmen

Ingen text. En ring längs kanten visar läget:

| Ring | Läge |
|---|---|
| Grön | Vanligt läge |
| Gul | Säkert läge |
| Turkos, fylls medurs under en minut | Ny version via nätet som väntar på intyg |
| Blå, fylls medurs | Uppdatering tas emot |
| Röd | Versionen ger upp och backar till den förra |

Pricken upptill blinkar en gång i sekunden så länge huvudslingan går. Färgen är Wi-Fi: vit uppe, orange ansluter, grå av. Står pricken still har slingan hängt sig.

## Tangenter i monitorn

| Tangent | Gör |
|---|---|
| `r` | Räknarna: orsak till den här starten, raden, starter per orsak |
| `w` | Wi-Fi, uppdatering via nätet, vilken plats versionen kör från och intyget. Lösenord visas aldrig, bara "ifyllt" eller "tomt" |
| `n` | Nollställ räknarna och raden. Läget ändras först vid nästa start |
| `o` | Starta om, anmält. En vanlig omstart |
| `O` | Starta om utan anmälan, som en felväg i programmet. Räknas som onormal |
| `v` | Häng slingan med flit. Vakthunden ska starta om kortet efter 5 s |
| `k` | Krascha med flit |
| `h` | Hjälpen |

Var tionde sekund skrivs en rad: läge, Wi-Fi, intyg och raden.

## Reglerna i skydd

Orsakerna kommer ur `esp_reset_reason()` och översätts i `skydd::orsakUrKod()`:

| Orsak | ESP-IDF | Räknas som |
|---|---|---|
| Ström på: laddaren i, eller knappen RST | `POWERON`, `EXT` | vanlig |
| Anmäld omstart från programmet: efter uppdatering, backning, `o` | `SW` med anmälan (och `DEEPSLEEP`, som inte används) | vanlig |
| Oanmäld omstart från programmet: `O`, eller en felväg som startar om | `SW` utan anmälan | onormal |
| Omstart via USB: flashning, monitorn | `USB`, `JTAG` | vanlig |
| Strömfall medan kortet gick | `BROWNOUT`, `PWR_GLITCH` | onormal |
| Vakthund | `TASK_WDT`, `INT_WDT`, `WDT` | onormal |
| Krasch | `PANIC`, `CPU_LOCKUP` | onormal |
| Annat | `UNKNOWN`, `SDIO`, `EFUSE` | onormal |

- **En omstart från programmet räknas bara som vanlig om den är anmäld.** Programmet anropar `anmalOmstart()` direkt före varje avsiktlig omstart: efter en lyckad uppdatering via nätet, när en ny version backar själv, och vid `o`. Utan anmälan räknas omstarten som onormal, så att en felväg i vår egen kod som slutar i en omstart inte kan gå runt utan att säkert läge slår till. Anmälan sparas i samma post som räknarna och läses och raderas vid varje start, vilken orsaken än är. En gammal anmälan ursäktar aldrig en senare omstart. Beslutat 2026-12-05.
- **Urdragen ström räknas inte.** När strömmen är helt borta startar kortet nästa gång med `POWERON`. Hinner spänningsvakten slå till medan strömmen försvinner kan det räknas ett strömfall, men nästa riktiga start är `POWERON` och bryter raden.
- **Raden** är antalet onormala omstarter i följd. En onormal start ökar den med ett. Den nollställs av en vanlig start, av en minut utan omstart i vanligt läge, och av `n`.
- **Säkert läge** blir det när raden är minst tre vid start. Raden når bara tre om omstart två och tre kom inom en minut efter start, vilket är granskningens "tre onormala omstarter inom en minut efter start".
- **I säkert läge** nollställer tiden inte raden. En krasch till ger säkert läge igen.
- **Ut ur säkert läge:** laddaren ur och i, en uppdatering via nätet (omstarten efteråt är anmäld), flashning via USB, eller `n` följt av `o`.
- **Säkert läge betyder:** inga servon (flaggan `SERVON_I_PROGRAMMET` och `servonTillatna()` i `main.cpp`; programmet har inga servon), Wi-Fi och uppdatering går som vanligt.
- **Lagringen:** två platser i kortets NVS-minne. Varje sparning går till platsen som inte har den nyaste posten, med löpnummer och kontrollsumma. En start skriver en post, en till efter en minut om raden inte redan var noll, och en till vid en anmälan.
- **Anmälan och uppdateringen:** `ArduinoOTA.cpp` i Arduino-ESP32 3.1.1 (`_runUpdate()`) anropar `onEnd` när `Update.end()` lyckats, och först därefter `delay(100)` och `ESP.restart()`. Anmälan görs i `onEnd` och är sparad innan den svarar (`Preferences::putBytes()` gör `nvs_commit()`). Den automatiska omstarten behöver inte stängas av.
- **Byts postens format** mellan två versioner kan den nya inte läsa den gamlas anmälan, och omstarten efter den uppdateringen räknas som onormal en gång.

## Vägen tillbaka

1. En uppdatering via nätet skrivs till den lediga platsen (`app0` eller `app1`). Startprogrammet märker den som ny.
2. Vid nästa start märker startprogrammet den som "väntar på intyg" och startar den.
3. Versionen intygar sig själv när Wi-Fi är uppe, uppdateringen lyssnar och en minut har gått sedan start (`intyg.h`).
4. Startar kortet om innan dess, av vilken orsak som helst, startar startprogrammet den förra versionen i stället.
5. Kommer Wi-Fi aldrig upp ger versionen upp efter tre minuter och begär själv den förra. Annars skulle Lo sitta fast med en version som inte går att uppdatera. Tre minuter är bekräftat av Dennis 2026-12-05.

Arduino-ESP32 intygar annars varje ny version direkt vid start. `nat.cpp` stänger av det med `verifyRollbackLater()`.

### Det som är kontrollerat i källorna

- **Rollback är påslaget** i de färdigbyggda biblioteken som pioarduino 53.03.11 använder (`esp32-arduino-libs-idf-release_v5.3-cfea4f7c-v1.zip`, enligt `platform.json` i pioarduino 53.03.11). Där har `esp32s3/qio_opi/include/sdkconfig.h` raden `#define CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1` och `esp32s3/sdkconfig` raden `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`. Samma rad står i `configs/defconfig.common` i esp32-arduino-lib-builder sedan 2022.
- **Startprogrammet** byggs ur `esp32s3/bin/bootloader_qio_80m.elf` i samma zip (`tools/pioarduino-build.py` i Arduino-ESP32 3.1.1). Filen innehåller texterna `ESP_OTA_IMG_PENDING_VERIFY` och `Error in write_otadata operation`, som hör till rollbackkoden.
- **Kärnan:** `cores/esp32/esp32-hal-misc.c` i 3.1.1 har den svaga funktionen `verifyRollbackLater()` och intygar i `initArduino()` om den svarar false.
- **Vakthunden** startas av ramverket: `CONFIG_ESP_TASK_WDT_INIT`, `CONFIG_ESP_TASK_WDT_PANIC` och `CONFIG_ESP_TASK_WDT_TIMEOUT_S 5` i samma `sdkconfig.h`.
- **Partitionstabellen** `tools/partitions/default_16MB.csv` i 3.1.1 har två platser för program: `app0` (ota_0, 0x10000) och `app1` (ota_1, 0x650000), 6,25 MB var, och `otadata` på 0xe000.

### Kontrollera på datorn med PlatformIO

Samma sak i de filer som faktiskt används, efter första bygget. Punkt 1 till 3 är kontrollerade 2026-12-05 med pioarduino 53.03.11, se resultatet under listan.

1. `grep -n "CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE" ~/.platformio/packages/framework-arduinoespressif32-libs/esp32s3/qio_opi/include/sdkconfig.h` ska visa `#define CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1`.
2. `grep -n "verifyRollbackLater" ~/.platformio/packages/framework-arduinoespressif32/cores/esp32/esp32-hal-misc.c` ska visa raderna där funktionen är svag och används i `initArduino()`.
3. `cat ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/default_16MB.csv` ska visa `app0` och `app1`.
4. På kortet, efter en uppdatering via nätet: `w` ska visa "startprogrammet: väntar på intyg" och sedan "intygad". Visar den "inget läge" efter en uppdatering via nätet är rollback inte igång i startprogrammet.

Resultat 2026-12-05, på datorn:

- `sdkconfig.h` (`esp32s3/qio_opi`) har `#define CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1` och `esp32s3/sdkconfig` har `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`. Vakthunden: `CONFIG_ESP_TASK_WDT_INIT 1`, `CONFIG_ESP_TASK_WDT_PANIC 1` och `CONFIG_ESP_TASK_WDT_TIMEOUT_S 5`.
- `esp32-hal-misc.c` (Arduino-ESP32 3.1.1) har `verifyRollbackLater()` som svag funktion och anropar den i `initArduino()` inom `#ifdef CONFIG_APP_ROLLBACK_ENABLE`. I det byggda programmet finns en enda `verifyRollbackLater`, som stark symbol, alltså den i `nat.cpp`.
- Startprogrammet byggs ur `bootloader_qio_80m.elf`. Den innehåller `ESP_OTA_IMG_PENDING_VERIFY` och `write_otadata`, och den byggda `bootloader.bin` innehåller texten `Error in write_otadata operation`.
- `default_16MB.csv` och den byggda `partitions.bin`: `nvs` 0x9000, `otadata` 0xe000 (8 kB), `app0` ota_0 0x10000 och `app1` ota_1 0x650000 (6 400 kB var), `spiffs` 0xc90000 och `coredump` 0xff0000.
- Punkt 4 återstår, eftersom den kräver kortet.

## Så kör du

Bara USB-C till datorn. Inget i J9, ingen extern matning och inga servon.

### 1. Uppgifterna

1. Kontrollera att `git check-ignore -v firmware/skydd-test/hemligt.ini` (i repots rot) svarar med en rad ur `.gitignore`. Svarar den inget: skapa inte filen, säg till.
2. Kopiera mallen i mappen `firmware/skydd-test`: `cp hemligt-mall.ini hemligt.ini`.
3. Fyll i `hemligt.ini`: nätets namn och lösenord, ett namn för kortet (till exempel ett med små bokstäver och bindestreck) och ett eget lösenord för uppdatering, 8 till 64 bokstäver och siffror.
4. Kontrollera filen: `python3 verktyg/hemligt.py`. Den ska säga "Filen går att läsa" och visa "ifyllt" eller "tomt" per rad, aldrig värdena.

### 2. Första flashningen, via USB

1. Koppla skärmkortet till datorn med USB-C.
2. Öppna mappen `firmware/skydd-test` i VS Code med **File → Open Folder**.
3. Ladda upp med USB: `pio run -e esp32-s3-devkitc-1 -t upload`. Bygget ska skriva "hemligt.ini: Wi-Fi-uppgifterna är med i bygget."
4. Öppna monitorn: `pio device monitor`.
5. Monitorn ska visa "Start: omstart via USB" (eller "ström på"), "Vanligt läge", platsen `app0`, "Behöver inget intyg" och sedan "Wi-Fi uppe" och "Uppdatering via nätet lyssnar". Ringen är grön och pricken vit. Står det "vakthund" eller "annat" efter flashningen: skriv av siffran efter "ESP-IDF" och säg till. Då räknas flashningen som onormal, och översättningen behöver ändras.
6. Tryck `w` och `r`. Kopiera texten ur monitorn till chatten.

Står det `Connecting...` länge: håll inne **BOOT**, dra ur och sätt tillbaka USB-kabeln, släpp BOOT och ladda upp igen.

### 3. Uppladdning via nätet

Kortet kan sitta kvar i USB för ström och monitor. Datorn och kortet ska vara på samma nät.

1. `pio run -e ota -t upload`. Skriptet tar adressen och lösenordet ur `hemligt.ini`.
2. Ringen blir blå och fylls. Kortet startar om.
3. Monitorn ska visa "anmäld omstart från programmet", en ny byggtid, den andra platsen (`app1`) och "Ny via nätet: väntar på intyg". Ringen är turkos och fylls.
4. Efter en minut med Wi-Fi uppe: "Versionen är intygad". Ringen blir grön.

Hittas inte kortet: sätt `kortets_adress` i `hemligt.ini` till adressen som monitorn visar efter "Wi-Fi uppe", eller ange den en gång med `pio run -e ota -t upload --upload-port <adress>`. Frågar macOS om inkommande anslutningar för Python: tillåt, uppladdningen behöver det.

## Prova checklistans fyra punkter

### Säkert läge efter tre onormala omstarter

1. Tryck `k` inom en minut efter start. Kortet startar om. Gör det två gånger till, varje gång inom en minut efter start.
2. Efter tredje kraschen: ringen är gul och monitorn säger "SÄKERT LÄGE". `r` visar raden 3 och krasch 3.
3. Tryck `w`: Wi-Fi ska vara uppe och uppdateringen lyssna.
4. Gör om med `v` i stället för `k` en gång: efter cirka 5 s startar vakthunden om kortet, och `r` visar en vakthund till.
5. Vänta mer än en minut och tryck `k`: det är fortfarande säkert läge.
6. Dra ur USB-kabeln och sätt i den igen: vanligt läge, raden 0, "ström på" har ökat.
7. Prova att en lyckad minut bryter raden: `k`, `k`, vänta tills monitorn säger "En minut utan omstart", `k`. Vanligt läge.
8. Prova att urdragen ström inte räknas: dra ur och sätt i kabeln fem gånger, med några sekunder emellan. Vanligt läge, raden 0.
9. Prova anmälan: tryck `o` tre gånger, varje gång inom en minut efter start. Vanligt läge, raden 0, och `r` visar "anmäld omstart från programmet" tre gånger till.
10. Tryck `O` tre gånger, varje gång inom en minut efter start. Efter tredje: säkert läge, och `r` visar "oanmäld omstart från programmet" 3. Dra ur och sätt i kabeln.
11. Prova att en anmälan bara gäller en omstart: `o`, sedan `O` tre gånger, varje gång inom en minut efter start. Efter tredje `O`: säkert läge. Fallet med urdragen ström mellan anmälan och omstart provas på datorn.
12. Prova att uppdatering tar Lo ur säkert läge: kom till säkert läge (punkt 1), ladda sedan upp via nätet (`pio run -e ota -t upload`). Den nya versionen startar i vanligt läge.

### Uppdatering via Wi-Fi

1. Ladda upp via nätet tre gånger i rad, utan att röra kortet: `pio run -e ota -t upload`, vänta tills ringen är grön, igen.
2. Byggtiden i monitorn ska vara ny varje gång, och platsen växla mellan `app0` och `app1`.

### En trasig uppdatering backar

1. Notera byggtiden och platsen som kör nu (`w`).
2. `pio run -e ota-trasig-krasch -t upload`. Den nya versionen startar, ringen är turkos, och efter 20 s kraschar den.
3. Kortet startar om med den förra versionen: samma byggtid och plats som i steg 1, och "Platsen ... har en version som startprogrammet backade från". Ringen är grön (raden är 1 efter kraschen).
4. `pio run -e ota-trasig-utan-nat -t upload`. Den nya versionen startar utan Wi-Fi: pricken är grå och ringen turkos.
5. Efter tre minuter blir ringen röd, monitorn säger "Backar till den förra", och den förra versionen startar.
6. Ladda upp en vanlig version igen: `pio run -e ota -t upload`.

### Wi-Fi-uppgifterna i en gitignorerad fil

I repots rot:

1. `git status` ska inte visa `hemligt.ini`.
2. `git check-ignore -v firmware/skydd-test/hemligt.ini` ska visa raden i `.gitignore`.
3. Sök efter lösenorden utan att skriva dem på skärmen: `git grep -l -F -e "$(sed -n 's/^wifi_losenord *= *//p' firmware/skydd-test/hemligt.ini)"` ska inte visa något. Samma med `ota_losenord`. (Är värdet tomt hittar sökningen alla filer, så gör det bara med ifyllda värden.)

## Filerna

| Fil | Innehåll |
|---|---|
| `src/skydd.h`, `src/skydd.cpp` | Räknare, rad, säkert läge och vakthundens anrop. Ingen Arduino-kod |
| `src/intyg.h`, `src/intyg.cpp` | När en ny version räknas som fungerande. Ingen Arduino-kod |
| `src/ring.h`, `src/ring.cpp` | Ringen och pricken, ritade rad för rad. Ingen Arduino-kod |
| `src/skydd-kort.h`, `src/skydd-kort.cpp` | Lagringen i NVS, vakthunden och orsaken till start på kortet |
| `src/nat.h`, `src/nat.cpp` | Wi-Fi, uppdatering via nätet och anropen till startprogrammet |
| `src/main.cpp` | Skärmen, tangenterna och huvudslingan |
| `src/waveshare/` | Waveshares drivrutiner, samma som i `firmware/lo` |
| `verktyg/hemligt.py` | Läser `hemligt.ini` före bygget och ger uppgifterna till programmet och till uppladdningen |
| `hemligt-mall.ini` | Mallen utan uppgifter |
| `test/` | Prov på datorn |

`hemligt.py` skriver uppgifterna till `.pio/build/<miljö>/hemligt/hemligt-uppgifter.h`, som bara finns i byggmappen. Lösenordet för uppdatering ges till uppladdningen som `--auth=...` och syns därför på kommandoraden om PlatformIO körs med `-v`.

## Prov på datorn

I mappen `test`:

```
make
```

På en Mac: `make CXX="clang++ -isysroot /Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk"`. `make manga` kör skydd med 30 olika slumpfrön.

- `skydd-prov`: förlopp av omstarter in och läge ut (tre krascher ger säkert läge, en lyckad minut emellan nollställer, urdragen ström och anmäld omstart räknas inte, tre oanmälda omstarter från programmet ger säkert läge, en gammal anmälan ursäktar inget, vägarna ut ur säkert läge), strömavbrott mitt i en anmälan, översättningen av ESP-IDF:s orsaker, lagringen när strömmen försvinner mitt i en skrivning vid varje byte, och 200 000 slumpade starter mot en egen modell av reglerna.
- `intyg-prov`: intyget ges bara med nätet uppe och efter en minut, och backning efter tre minuter utan nät. Kända förlopp och 100 000 slumpade.
- `ring-prov`: ringen och pricken punkt för punkt mot ett facit, och att bara ändrade rader ritas.
- `hemligt-prov.py`: filen tolkas, felen visar aldrig ett värde, C-strängarna kommer tillbaka lika ur ett C++-program, och skriptet i en låtsad byggmiljö. Alla uppgifter är påhittade och skrivs i en tillfällig mapp utanför repot.
