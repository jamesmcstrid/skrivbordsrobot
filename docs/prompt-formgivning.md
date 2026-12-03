# Prompt: formge LO01, det yttre

Klistra in allt under strecket i en ny tråd i projektet `skrivbordsrobot`.

---

Du hjälper mig att formge skrivbordsroboten Lo, första exemplaret LO01. Mekaniken, strömmen och firmwareplanen är genomtänkta på papper (B1 till B22). Det som inte är tänkt är det yttre: hur Lo ser ut, känns och står på skrivbordet. Målet är en sak jag vill ha framme varje dag och som andra frågar om, inte en elektroniklåda med ett ansikte.

I B7 heter det tre lager: skelett, skal, finish. Skelettet är i stort sett bestämt. Din uppgift är skalet och finishen.

## Läs först

Kör `git pull --ff-only`. Läs sedan:

- `AGENTS.md`, `README.md`
- `docs/decisions.md`, särskilt B7 (utseendet), B9, B10, B11, B16, B19, B20, B21, B22 och listan med öppna beslut
- `docs/matt.md`, `docs/build-log.md`, `docs/granskning-v1.md` (tillägget och byggplanen)
- `docs/sprangskiss.html` och `docs/utseende-forhandsvisning.html`, som visar dagens form
- `hardware/skal/testbit.py`
- Om de finns på maskinen: `~/code/ai-config/design/rams-paletter.md` (färger och formspråk) och `~/code/hardware/3dprint/SKRIVARE.md` (skrivaren)

Kontrollera i byggloggen vad som är provat och vad som bara är ritat. Hitta inte på mått. Flera mått väntar fortfarande (kortets baksida, J9, strömkabeln, stålet). Rita runt dem med marginal och skriv vilka mått formen hänger på.

## Vad som står fast

- **Silhuett C (B7):** runt huvud med ring runt skärmen, två sidopoddar, krage med halvring (gaffel), sittande kropp med stubbiga armar och ben som inte rör sig, sockel. Huvudet är cirka 1,6 gånger kroppens bredd.
- **Karaktären (B7):** slank och lugn. Inget gosedjur, inga öron, tassar eller svans.
- **Skelettets mått:** huvud cirka Ø 60 mm runt lutaxeln, glas Ø 44,77 mm, kropp cirka 38 × 38 mm, sockel 76 × 104 × 16 mm med viktfack fram och fast strömkabel bak. Gaffelns insida 4 mm från huvudet. Rörelser: vrid ±40°, lut -5° till +18° (kanske +25°).
- **Delar per färg (B7):** ring, poddar, krage, kropp och sockel är egna delar.
- **Utskrift:** Ender 3 V2, ett munstycke, en färg per utskrift. Inga stöd (B9 anger hur varje del ligger på bädden). Bara M2-skruvar. Allt ska gå isär med insexnyckel 1,5 mm och en liten krysspårmejsel.
- **Balansen:** huvudet får inte bli tyngre framför lutaxeln (B14, B20).
- **Inget namn syns.** LO01 står inte på roboten, varken som gravyr, plåt eller text. Lo ska kännas igen på formen.

Mekaniken får inte ändras i den här uppgiften. Kräver en formidé att något i skelettet flyttas, skriv det som ett förslag med vad det kostar och vilka beslut det rör. Ändra inget själv.

## Vad som är öppet

Det här ska du formge. Varje punkt ska ha ett svar i det förslag jag väljer.

1. **Proportioner och hållning.** Ringens tjocklek och profil, poddarnas form, kragen, kroppens mage, armar och ben, sockelns form (platta, plint eller något annat). Hur hög blir Lo totalt? Jämför med en kaffekopp, en mus och en skärmfot.
2. **Ytor och kanter.** Radier eller fasningar, och var kanterna är skarpa. Hur faller lagerlinjerna på varje del med den orientering B9 anger? Formge med lagerlinjerna, inte mot dem.
3. **Skarvar och skruvar.** Var syns delningslinjerna? Ska skruvarna döljas eller visas ärligt? Vilka skruvar ser man från framsidan, sidan och baksidan?
4. **Skärmen och ringen som en enhet.** Glaset är Ø 44,77 mm men bilden bara Ø 36,96 mm, så det finns en svart kant på cirka 4 mm. Hur får ringen den kanten att se avsiktlig ut? Hur hänger statusringen på skärmen (B7) ihop med skalets färger?
5. **Färg och material.** B7 säger grå matt PLA. Pröva det. Föreslå en Rams-palett (DR01 till DR10), vilken färg varje del får och högst en signalfärg. Filamentet ska gå att köpa i Sverige. Säg om grått ska stå kvar.
6. **Detaljer med en funktion.** Högtalargaller och mikrofonhål (punktmönster, minsta hål som Ender 3 V2 klarar), pluggen över poddhålen (B11), kabelns utgång bak, gummifötterna, transportlåset (B17), viktfackets lock.
7. **Baksidan.** Bakhuvudet är nästan ett halvt klot. Den som sitter mitt emot mig ser bara baksidan. Den ska vara lika genomtänkt som framsidan.
8. **I rörelse och avstängd.** Hur ser glappen vid gaffeln och mellan krage och kropp ut vid fullt utslag? Hur ser Lo ut med svart skärm?

## Ramar

- **Inga nya köpdelar** utan motivering. Inköpslistan ska inte växa för utseendets skull.
- **Printbart utan efterarbete** som standard. Slipning, spackel eller lack får föreslås som tillval, aldrig som krav.
- **Tål vardag:** fingrar på skärmen, damm, fingeravtryck på matta ytor.
- **Inget slängs.** Ett beslut som ändras markeras "ersatt av B23" och står kvar.
- **Säg emot.** Tycker du att silhuett C eller något i B7 gör Lo sämre, säg det rakt ut och förklara varför. Men föreslå inget som rör mekaniken utan att räkna på det.
- **Förklara för en nybörjare** i formgivning. En mening om varför vid varje val.

## Del 1: Tre riktningar

Ta fram tre tydligt olika formriktningar, alla inom silhuett C och skelettets mått. Ge varje riktning:

- en mening om idén och ett arbetsnamn,
- skisser framifrån, från sidan, bakifrån och snett framifrån, i skala och bredvid en kaffekopp,
- palett och färg per del,
- de viktigaste detaljerna från listan ovan,
- vad som blir svårt att printa och vad det kostar i mekanik, om något.

Visa riktningarna på en sida, `docs/formskisser.html`, med samma ritteknik och skala som `docs/sprangskiss.html` så att jämförelsen blir ärlig. Sidan ska gå att läsa på mobilen. Avsluta med din rekommendation och varför.

Sluta där och vänta på att jag väljer.

## Del 2: Fördjupa den valda

När jag har valt:

1. Skriv formbeskrivningen i `docs/formgivning.md`: varje del med form, mått som går att ange, färg, skarvar, skruvar, detaljer och lagerriktning. Ange vilka mått som väntar på mätning.
2. Uppdatera `docs/formskisser.html` med den valda riktningen i detalj, och visa Lo vid fullt vrid- och lututslag.
3. Lägg besluten som B23 och framåt i `docs/decisions.md`. Markera det som ersätts i B7.
4. Lägg nya öppna frågor i listan med öppna beslut, och lägg till i `docs/fardig-v1.md` om formen kräver en kontroll.
5. Anteckna i `docs/build-log.md`.

Skalet ritas inte i build123d än. Skelettet ska fungera mekaniskt först (B7, etapp 4 och 5). Om en grov formmodell i build123d hjälper att avgöra proportionerna, fråga mig först.

## Leverans

1. Svara först i chatten med en kort sammanfattning av del 1: de tre riktningarna i en mening var, din rekommendation och de frågor jag måste svara på. Max en skärm på mobilen.
2. Vänta på mitt val.
3. Gör del 2.
4. Visa mig ändringarna innan du checkar in och pushar.
