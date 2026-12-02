# Inköpslista

Status: `att köpa`, `i kundvagn`, `beställd`, `finns`.

## Beställt på Amazon.se (2026-12-01)

| Del | Antal | Pris | Status | Kommentar |
|---|---|---|---|---|
| Waveshare ESP32-S3-Touch-LCD-1.46, med skyddsglas (rund 1,46" pekskärm 412x412, högtalare och mikrofon på kortet, 8 MB PSRAM) | 1 | 428,89 kr | beställd | Leverans 3 dec. Se beslut B5 |
| Greluma 9G mikroservo med metallkugghjul (MG90S-typ) | 4 st | 164,89 kr | beställd | Leverans 2 dec. Två används, två i reserv |
| ESP32 WROOM-32 NodeMCU, USB-C, CH340 | 2 st | 184,90 kr | beställd | Leverans 2 dec. Labbkort för annat, och för servotester |
| Bolatus smältinsatser i mässing M2–M6, med spets till lödkolven | 360 st | 181,91 kr | beställd | Leverans 3 dec. M2 till skalet, resten till andra utskrifter |
| M2-skruvsats YOUYIDUN M2-930 (insex, 6–20 mm, muttrar, brickor) | 930 st | 98,98 kr | beställd | Leverans 2 dec. Till insatserna i skalet |
| ELEGOO mini-kopplingsplatta 170 hål | 6 st | 83,14 kr | beställd | Leverans 2 dec. Till labbänken och WROOM-korten (används inte i sockeln, se beslut B8) |

Summa: 1 142,71 kr.

## Saknas fortfarande

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| USB-C-nätdel 5 V 3 A | 1 | att köpa | Matar kort och servon. Två servon och kortet kan dra över 2 A i toppar. Kanske finns hemma |
| USB-C-uttag med skruvplint (5,1 kΩ CC-motstånd på kortet) | 1 | att köpa | Strömintag bak i sockeln. Skruvplinten gör det lödfritt. Utan CC-motstånd ger en USB-C-laddare ingen ström. 5 V-vägen är bekräftad i schemat (B9) |
| Wago 221-klämmor (3- eller 5-poliga) | 3–4 st | att köpa | För 5 V och GND i sockeln och i huvudet (B9). Lödfritt, låg bygghöjd och mindre glapp än kopplingsplatta (B8) |
| Elektrolytkondensator 470–1000 µF, minst 10 V | 2 | att köpa | En över servomatningen i sockeln och en vid lutservot i huvudet (B9). Gärna en blandad sats |
| Servoförlängningskabel 3-polig, 20–30 cm | 2–3 st | att köpa | Kabelbunten genom lederna: 5 V, GND och vridservots signal. Mjuk och med färdiga kontakter, lödfri. Ena änden kapas och kläms i Wago (B8) |
| Bygelkablar 1,27 mm hona till 2,54 mm hane | 6–10 st | att köpa | Till kortets stiftlist J9. Servokontakterna trycks på hanänden, inget lödas. J9 har hanstift enligt Waveshares ritning |
| Stiftlist hane 2,54 mm | några rader | att köpa | För labbtest mot kopplingsplattan |
| M3-skruv (10–14 mm) och ev. litet lager (683 eller MR63) | 1–2 st | att köpa | Axelskruv utifrån i höger podd, i en M3-insats i huvudet (B8, B9). Kan börja med slät M3-skruv i glidhål |
| Schottky-diod (t.ex. SS34 eller 1N5822) | 1–2 st | att köpa | Behövs: J9 stift 1 sitter direkt på USB-C:s 5 V (B9). Sitter mellan sockelns 5 V och J9 så att datorn kan vara inkopplad samtidigt. Benen kläms i Wago, inget lödas |
| Stålvikt cirka 250 g (muttrar M8–M10 eller brickor) | 1 sats | att köpa | I sockeln mot tippning när man trycker på skärmen (B9). Kanske finns hemma |
| Gummifötter, självhäftande | 4 st | att köpa | Under sockeln, mot glidning och tippning (B9). Kanske finns hemma |
| Dupontkablar 2,54 mm hane-hane och hane-hona | sats | finns | Finns hemma. Till labbänken och WROOM-korten |

## Stiftlist J9 på skärmkortet

2x10 stift med 1,27 mm delning. Läst ur Waveshares schema (ESP32-S3-Touch-LCD-1.46.pdf). Stiftnumren gäller schemat. Kontrollera var stift 1 sitter mot märkningen på kortet innan något kopplas.

| Stift | Signal | Stift | Signal |
|---|---|---|---|
| 1 | 5 V från USB | 2 | BAT |
| 3 | GND | 4 | GND |
| 5 | USB D- (GPIO19) | 6 | SCL (GPIO10) |
| 7 | USB D+ (GPIO20) | 8 | SDA (GPIO11) |
| 9 | GPIO0 (BOOT) | 10 | 3V3 |
| 11 | GPIO1 | 12 | GND |
| 13 | GPIO3 | 14 | TXD (GPIO43) |
| 15 | SD SCLK (GPIO14) | 16 | RXD (GPIO44) |
| 17 | SD MISO (GPIO16) | 18 | GPIO12 |
| 19 | SD MOSI (GPIO17) | 20 | GPIO13 |

Helt lediga: GPIO1, GPIO3, GPIO12 och GPIO13. Förslag: servona på GPIO12 och GPIO13. GPIO3 är en strappningspinne vid start och sparas till sist.

Upptagna internt: skärm QSPI (GPIO21, 40, 41, 42, 45, 46, TE 18, bakgrundsljus 5), pekyta och I2C (GPIO4, 10, 11), SD-kort (GPIO14, 16, 17), mikrofon (GPIO2, 15, 39), högtalare (GPIO38, 47, 48), RTC-avbrott (GPIO9), batteri (GPIO6, 7, 8). Återställningar och IMU-avbrott går via I/O-expandern TCA9554.
