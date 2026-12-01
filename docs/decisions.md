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

## Öppna beslut

- Bekräfta stift 1 på J9 mot märkningen på kortet när det kommit.
- Om högtalaren följer med. Annonsen säger "Onboard Speaker", så troligen ja.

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
