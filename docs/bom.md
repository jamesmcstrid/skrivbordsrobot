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

Rensad 2026-12-03 efter [granskning-v1.md](granskning-v1.md), del 2. Rader som inte längre ska köpas står kvar med ny status.

Status här: `att köpa`, `ersatt`, `uppskjuten`, `finns`.

### Att köpa, en beställning

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| Wago 221-klämmor, blandad förpackning | minst 2 st 5-poliga, 2 st 2-poliga, 1 st 3-polig | att köpa | Två 5-poliga och en 2-polig i sockeln, en 2-polig i huvudet (B21). Den 3-poliga är till reservlösningen. Utan dem måste det lödas |
| Servoförlängningskabel 3-polig, 45–50 cm | 3 | att köpa | Två genom lederna (B21), en i reserv. 30 cm är för snålt (granskningen, fråga 5) |
| Bygelkablar 1,27 mm hona till 2,54 mm hane | sats om cirka 10 | att köpa | Till J9 stift 1, 3, 18 och 20. Utan dem nås inte J9 |
| Schottky-diod med ben, 1N5819 eller 1N5822 | 2 | att köpa | I sockeln, mellan 5 V och kabeln till kortet (B21). En i reserv. Inte SS34, som är ytmonterad. Utan den driver datorn servona genom kortet |

### Finns hemma (bekräftat av Dennis 2026-12-03)

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| USB-laddare 5 V med USB-A-port, minst 2 A, och en kort tjock USB-A-kabel som får klippas | 1 | finns | Kabeln klipps och kläms direkt i sockeln (B22). 3 A behövs inte. Två servon och kortet drar högst cirka 2 A i toppar. Kabeln högst 1 m |
| Stålvikt cirka 250 g (muttrar, brickor, skruv) | 1 sats | finns | I sockelns viktfack mot tippning (B16, B19). Vägs i etapp 1. Ryms under cirka 180 g köps plattjärn 50 × 10 mm, 65 mm långt |
| Gummifötter, självhäftande | 4 st | finns | Under sockeln. Möbeltassar går bra |
| Multimeter | 1 | finns | Verktyg, inte en del av roboten. Gör det säkert att hitta stift 1 på J9 |
| Superlim | 1 | finns | En droppe i axelns ficka om hornet glappar (B11) |
| Elektrolytkondensator 470–1000 µF, minst 10 V | 1 | finns | Över servomatningen i sockeln. Den i huvudet utgår (B13). Utan den kan kortet starta om när båda servona startar. Finns hemma enligt Dennis 2026-12-03 |
| Dupontkablar 2,54 mm hane-hane och hane-hona | sats | finns | Finns hemma. Behövs inte i roboten längre (B21), bara på labbänken |

### Köps inte till v1

| Del | Status | Kommentar |
|---|---|---|
| USB-C-uttag med skruvplint (5,1 kΩ CC-motstånd på kortet) | ersatt | Dennis valde en fast, avklippt USB-A-kabel i stället (B22). Uttaget behövs bara om laddaren saknar USB-A-port |
| M3-skruv (10–14 mm) och ev. litet lager (683 eller MR63) | ersatt | En M2-skruv ur satsen blir tapp i höger podd (B11) |
| Stiftlist hane 2,54 mm | uppskjuten | Labbänken klarar sig med dupontkablarna |
| Elektrolytkondensator nummer två (huvudet) | ersatt | Behövs inte (B13). Köps bara om kortet startar om vid lutning i etapp 5 |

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

Helt lediga: GPIO1, GPIO3, GPIO12 och GPIO13. Valt i B13: vridservot på GPIO12 (stift 18) och lutservot på GPIO13 (stift 20). GPIO3 är en strappningspinne vid start och sparas till sist.

**Stift 2 (BAT) sitter bredvid stift 1.** 5 V på stift 2 kan skada kortet. Tabellen är kontrollerad mot schemat igen 2026-12-03.

Upptagna internt: skärm QSPI (GPIO21, 40, 41, 42, 45, 46, TE 18, bakgrundsljus 5), pekyta och I2C (GPIO4, 10, 11), SD-kort (GPIO14, 16, 17), mikrofon (GPIO2, 15, 39), högtalare (GPIO38, 47, 48), RTC-avbrott (GPIO9), batteri (GPIO6, 7, 8). Återställningar och IMU-avbrott går via I/O-expandern TCA9554.
