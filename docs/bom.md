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

Rensad 2026-12-03 efter [granskning-v1.md](granskning-v1.md), del 2. Ändrad samma dag efter formgivningen (B24 till B27). Rader som inte längre ska köpas står kvar med ny status.

Status här: `att köpa`, `ersatt`, `uppskjuten`, `finns`.

### Att köpa, en beställning

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| Servoförlängningskabel 3-polig, 45–50 cm | 3 | att köpa | Två genom lederna (B21), en i reserv. 30 cm är för snålt (granskningen, fråga 5) |
| Bygelkablar 1,27 mm hona till 2,54 mm hane | sats om cirka 10 | att köpa | Till J9 stift 1, 3, 18 och 20. Utan dem nås inte J9. Vanliga dupontkablar (2,54 mm) passar inte: J9 har 1,27 mm delning, så en vanlig hona ligger över två stift och kortsluter dem. Sök på "1.27mm to 2.54mm jumper wire female to male" |
| Schottky-diod med ben, 1N5819 eller 1N5822 | 2 | att köpa | I kroppen, lödd mellan 5 V och kabeln till kortet (B21, B26). En i reserv. Inte SS34, som är ytmonterad. Utan den driver datorn servona genom kortet |

### Att köpa för formen (B24 till B26)

Köps inte i samma beställning som raderna ovan. Stålet finns i byggvaruhus.

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| Plattjärn stål 30 × 6 mm | 1 m | att köpa | Sågas till tre bitar på 68 mm, cirka 290 g. Vikten i plattan (B25). Mät stången innan fickorna ritas. (B37: tre bitar på 85 mm i stället, cirka 360 g, i en rund platta Ø 130) |
| Skumtejp, enkelhäftande, cirka 1 mm tjock | tre bitar 5 × 5 mm | att köpa | En på varje arm i huvudet. Kortet kläms på tejpen och skruvas inte (B38). Ska vara cirka 0,5 mm hoptryckt. Köps bara om det saknas hemma |
| Gummilist, självhäftande, cirka 4 mm bred | cirka 45 cm | att köpa | Runt kanten under den runda plattan i stället för fötter (B37). Omkretsen är cirka 40 cm. Mät den innan locket ritas |
| Krympslang, blandade diametrar 2 till 6 mm | 1 sats | att köpa | Över de lödda skarvarna (B26). Köps bara om det saknas hemma |
| Lödtenn | 1 | att köpa | Köps bara om det saknas hemma. Lödkolven finns |
| Filament matt PLA, ljus grågrön nära `#D3D8D2` | 1 kg | att köpa | Frontring, bakskal, kropp, platta och lock (B24). Kandidater: Polymaker Panchroma Matte Muted White eller Askgrå. Jämför mot färgprov först |
| Filament matt PLA, brun nära `#5B4A3B` | 1 kg | att köpa | Krage, bygel, poddar, lock, axel och nackgaller (B24). Kandidat: Panchroma Matte Earth Brown. Reserv: Charcoal Black |
| Filament rött nära `#E6423A` | några gram | att köpa | Bara transportlåsets knopp (B24). En rest eller ett prov räcker |

### Finns hemma (bekräftat av Dennis 2026-12-03)

| Del | Antal | Status | Kommentar |
|---|---|---|---|
| USB-laddare 5 V med USB-A-port, minst 2 A, och en kort tjock USB-A-kabel som får klippas | 1 | finns | Kabeln klipps (B22), går in i plattans sida (B27) och löds (B26). 3 A behövs inte. Två servon och kortet drar högst cirka 2 A i toppar. Kabeln högst 1 m |
| Stålvikt cirka 250 g (muttrar, brickor, skruv) | 1 sats | ersatt | Ersatt av plattjärn 30 × 6 mm (B25). Löst stål är till hälften luft och ryms inte i en 9 mm platta |
| Gummifötter, självhäftande | 4 st | ersatt | Ersatt av gummilist runt kanten (B37). Stod som fötter under plattans lock (B25) |
| Multimeter | 1 | finns | Verktyg, inte en del av roboten. Gör det säkert att hitta stift 1 på J9 |
| Superlim | 1 | finns | En droppe i axelns ficka om hornet glappar (B11) |
| Elektrolytkondensator 470–1000 µF, minst 10 V | 1 | finns | Över servomatningen, i kroppen (B26). Mät diameter och längd. Den i huvudet utgår (B13). Utan den kan kortet starta om när båda servona startar. Finns hemma enligt Dennis 2026-12-03 |
| Dupontkablar 2,54 mm hane-hane och hane-hona | sats | finns | Finns hemma. Behövs inte i roboten längre (B21), bara på labbänken |

### Köps inte till v1

| Del | Status | Kommentar |
|---|---|---|
| Wago 221-klämmor, blandad förpackning | ersatt | Skarvarna löds och täcks med krympslang (B26). Stod som två 5-poliga och två 2-poliga (B21) |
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

Upptagna internt: skärm QSPI (GPIO21, 40, 41, 42, 45, 46, TE 18, bakgrundsljus 5), pekyta och I2C (GPIO4, 10, 11), SD-kort (GPIO14, 16, 17), mikrofon med I2S (WS GPIO2, SCK GPIO15, SD GPIO39, höger kanal, troligen MSM261S4030H0R, se `firmware/mikrofon-test/README.md`), högtalare (GPIO38, 47, 48), RTC-avbrott (GPIO9), batteri (GPIO6, 7, 8). Återställningar och IMU-avbrott går via I/O-expandern TCA9554.
