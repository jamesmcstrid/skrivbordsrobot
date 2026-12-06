# Skärmkortet

Waveshares egna filer för ESP32-S3-Touch-LCD-1.46 med skyddsglas. Hämtade 2026-12-06 från [Resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.46/Resources-And-Documents), arkivet "Structural Diagram-With Cover". Filerna är oförändrade, bara omdöpta.

| Fil | Innehåll |
|---|---|
| `waveshare-1-46-med-glas.stp` | STEP-modell av kortet med glas och komponenter. Ritad i Creo 2024-10-14 |
| `waveshare-1-46-med-glas.pdf` | Måttritning: glaset, djupet och hålbilden mot glasets mitt |

## Modellens koordinater

- Nollpunkten är glasets mitt på glasets framsida.
- x åt höger sett framifrån, alltså åt Los vänstra sida. y uppåt, USB-C nedåt. z ut ur glaset, så kortet ligger på negativ z.
- Mått i mm.

## Ur modellen

Sett framifrån. Los högra sida är till vänster i bilden.

| Del | Läge | Kommentar |
|---|---|---|
| Övre M2-distansen | x 0, y +17,75 | Mitt i sidled |
| Nedre M2-distansen, Los vänstra | x +12,00, y −14,95 | |
| Nedre M2-distansen, Los högra | x −11,54, y −15,45 | Ligger 0,5 mm lägre än den andra. Samma i ritningen |
| Distansernas ovansida | z −10,90 | Mätt 10,9 med skjutmått |
| Distansernas ytterdiameter | 3,5 | Waveshares namn: SMTSO-M2-3.5 |
| J9 | x −17,02 till −11,52, y −6,10 till +6,33 | Mitten 14,3 mm åt Los högra sida, i höjd med glasets mitt |
| J9:s stiftspetsar | z −12,95 | Skjutmåttet gav 12,1. Modellens värde gäller (2026-12-06) |
| Mikrofonen | x −16,6 till −11,8, y −14,5 till −9,6 | Los högra sida, nedtill |
| Högtalaren | x +3,9 till +18,5, y −5 till +5, z −6,9 till −10,1 | Los vänstra sida. Så ligger den i modellen. Den riktiga är lödd på en sladd |
| USB-C | x ±4,47, y −23,00 till −15,40 | |
| Kortet | y −23,00 till +19,64, bredd 39,18 | Ritningen |

Avstånden mellan hålen i modellen stämmer med mätningen 2026-12-03: 23,54 mellan de nedre och cirka 35 från vart och ett av dem till det övre.
