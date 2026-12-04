#!/usr/bin/env python3
"""Läser en logg från sensortestet och sammanfattar varje markering.

    python3 verktyg/las-logg.py LOGGFIL [namn=värde ...]

För varje markering skrivs:
- vad som skulle göras enligt inspelningsschemat i README.md, och vilka händelser som väntas,
- toppvärden ur rådata: acceleration, vinkelhastighet och pekytan,
- toppvärden som sinnen räknar med: stöt (g), vridning (grader/s) och vinkel från upprätt,
- vilka händelser kortet gav, och vilka sinnen ger med de nuvarande trösklarna
  (eller med trösklarna i namn=värde, till exempel knuffAcc=0.06).

Den andra listan kommer från test/spela-upp, som byggs med make och kör samma
sinnen.cpp som kortet. Går den inte att bygga visas bara kortets händelser.

Kräver python3 och numpy. spela-upp kräver make och g++.
"""

import os
import subprocess
import sys
from collections import Counter

import numpy as np

HAR = os.path.dirname(os.path.abspath(__file__))
TESTMAPP = os.path.normpath(os.path.join(HAR, "..", "test"))
SPELA_UPP = os.path.join(TESTMAPP, "bygg", "spela-upp")

# Inspelningsschemat i README.md. Markering nummer N är rad N.
# (vad som görs, väntade händelser)
SCHEMA = [
    ("Stilla i en minut", {}),
    ("Skriv på tangentbordet i 30 sekunder", {}),
    ("Tio knackningar i bordet, 10 cm från kortet", {"knuff": 10}),
    ("Tio knackningar i bordet en halv meter bort", {"knuff": 10}),
    ("Fem lätta knuffar på boken eller hållaren, inte på skärmen", {"knuff": 5}),
    ("Fem lyft: lyft, håll, ställ ner", {"lyft": 5, "ner": 5}),
    ("Fem skakningar", {"lyft": 5, "skaka": 5, "ner": 5}),
    ("Tre vältningar åt olika håll", {"valt": 3, "upp": 3}),
    ("Tio petningar", {"peta": 10}),
    ("Tio klappar, ett drag var", {"klapp": 10}),
    ("Klappa fram och tillbaka i fem sekunder", {"klapp": "flera"}),
    ("Håll fingret stilla på skärmen i tre sekunder, fem gånger", {}),
    ("Slut", {}),
]


def las_logg(sokvag):
    data, markeringar, kortets = [], [], []
    with open(sokvag, encoding="utf-8", errors="replace") as f:
        for rad in f:
            rad = rad.strip().replace("\r", "")
            if rad.startswith("# markering"):
                delar = rad.split()
                if len(delar) >= 4:
                    markeringar.append((int(delar[2]), int(delar[3])))
            elif rad.startswith("# handelse"):
                delar = rad.split()
                if len(delar) >= 4:
                    kortets.append((int(delar[3]), delar[2]))
            elif rad[:1].isdigit():
                delar = rad.split(",")
                if len(delar) < 10:
                    continue
                try:
                    tal = [float(x) for x in delar[:10]]
                except ValueError:
                    continue  # till exempel ett tecken som monitorn ekade mitt i raden
                tal.append(float(delar[10]) if len(delar) > 10 and delar[10].strip().isdigit() else 0.0)
                data.append(tal)
    return np.array(data, dtype=float).reshape(-1, 11), markeringar, kortets


def spela_upp(sokvag, troskar):
    """Kör test/spela-upp. Svarar (händelser, lägesrader, inställningar) eller None."""
    try:
        subprocess.run(["make", "-s", "-C", TESTMAPP, "spela-upp"], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    except (OSError, subprocess.CalledProcessError) as fel:
        print(f"OBS: kunde inte bygga spela-upp ({fel}). Bara kortets händelser visas.\n")
        return None
    with open(sokvag, "rb") as f:
        res = subprocess.run([SPELA_UPP, "--lage", *troskar], stdin=f, capture_output=True, text=True)
    if res.returncode != 0:
        print(f"OBS: spela-upp misslyckades: {res.stderr.strip()}\n")
        return None
    handelser, lage, inst = [], [], {}
    for rad in res.stdout.splitlines():
        d = rad.split(",")
        if d[0] == "h":
            handelser.append((int(d[1]), d[2]))
        elif d[0] == "l":
            lage.append([float(x) for x in d[1:6]])
        elif d[0] == "i":
            inst[d[1]] = d[2]
    return handelser, np.array(lage, dtype=float).reshape(-1, 5), inst


def tal(v, dec=3):
    return f"{v:.{dec}f}".replace(".", ",")


def lista(handelser, t0):
    if not handelser:
        return "(inga)"
    return ", ".join(f"{n} {tal((t - t0) / 1000, 1)}" for t, n in handelser)


def rakna(handelser):
    c = Counter(n for _, n in handelser)
    return ", ".join(f"{c[k]} {k}" for k in sorted(c)) if c else "inga"


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    sokvag, troskar = sys.argv[1], sys.argv[2:]
    data, markeringar, kortets = las_logg(sokvag)
    if len(data) == 0:
        print("Inga datarader i loggen. Var loggningen på (tangenten l)?")
        return 1
    uppspelat = spela_upp(sokvag, troskar)

    tid = data[:, 0]
    dt = np.diff(tid)
    print(f"Loggen: {len(data)} datarader, {tal((tid[-1] - tid[0]) / 1000, 1)} sekunder, "
          f"{len(markeringar)} markeringar, {len(kortets)} händelser från kortet.")
    if len(dt):
        print(f"Tid mellan prov: median {tal(np.median(dt), 1)} ms, längst {tal(dt.max(), 0)} ms, "
              f"glapp över 20 ms: {int((dt > 20).sum())}.")
    if troskar:
        print("Ändrade trösklar: " + " ".join(troskar))
    print()

    # Avsnitt: före första markeringen, och sedan från varje markering till nästa.
    granser = [(0, int(tid[0]))] + markeringar
    for i, (nummer, start) in enumerate(granser):
        slut = granser[i + 1][1] if i + 1 < len(granser) else int(tid[-1]) + 1
        urval = (tid >= start) & (tid < slut)
        if nummer == 0 and not urval.any():
            continue
        if nummer == 0:
            rubrik, vantat = "Före första markeringen", None
        elif nummer <= len(SCHEMA):
            rubrik, vantat = SCHEMA[nummer - 1]
        else:
            rubrik, vantat = "Utanför schemat", None
        print(f"=== Markering {nummer}: {rubrik} ({tal((slut - start) / 1000, 1)} s)")
        if vantat is not None:
            print("    väntat:      " + (", ".join(f"{v} {k}" for k, v in vantat.items()) or "inga händelser"))

        d = data[urval]
        if len(d):
            acc, gyro = d[:, 1:4], d[:, 4:7]
            g = np.linalg.norm(acc, axis=1)
            w = np.linalg.norm(gyro, axis=1)
            print(f"    rådata:      |a| {tal(g.min())} till {tal(g.max())} g, |gyro| max {tal(w.max(), 1)} grader/s, "
                  f"per axel a max {' '.join(tal(x) for x in np.abs(acc).max(axis=0))} g")
            nere = d[:, 7] > 0
            if nere.any():
                byten = int(np.sum(np.diff(nere.astype(int)) == 1) + (1 if nere[0] else 0))
                print(f"    pekytan:     nere i {tal(nere.mean() * 100, 0)} % av proven, {byten} landningar")
            if nummer == 1 or rubrik.startswith("Stilla"):
                print(f"    brus:        a spridning {' '.join(tal(x, 4) for x in acc.std(axis=0))} g, "
                      f"gyro medel {' '.join(tal(x, 2) for x in gyro.mean(axis=0))} och spridning "
                      f"{' '.join(tal(x, 2) for x in gyro.std(axis=0))} grader/s")

        if uppspelat is not None:
            handelser, lage, _ = uppspelat
            lu = lage[(lage[:, 0] >= start) & (lage[:, 0] < slut)]
            redo = lu[lu[:, 4] > 0] if len(lu) else lu
            if len(redo):
                stot, vrid, vinkel = redo[:, 1], redo[:, 2], redo[:, 3]
                print(f"    sinnen ser:  stöt max {tal(stot.max())} g (99 % under {tal(np.percentile(stot, 99))}), "
                      f"vrid max {tal(vrid.max(), 1)} (99 % under {tal(np.percentile(vrid, 99), 1)}) grader/s, "
                      f"vinkel {tal(vinkel.min(), 0)} till {tal(vinkel.max(), 0)} grader")
            elif len(lu):
                print("    sinnen ser:  inte redo än (lär in nollpunkt och upprätt läge)")
        kh = [(t, n) for t, n in kortets if start <= t < slut]
        print(f"    kortet gav:  {rakna(kh)}. {lista(kh, start)}")
        if uppspelat is not None:
            uh = [(t, n) for t, n in uppspelat[0] if start <= t < slut]
            namn = "med ändrade trösklar" if troskar else "uppspelat nu"
            print(f"    {namn + ':':12} {rakna(uh)}. {lista(uh, start)}")
        print()

    if uppspelat is not None:
        print("Trösklar i uppspelningen: " + " ".join(f"{k}={v}" for k, v in uppspelat[2].items()))
    print("Tiderna efter händelserna är sekunder efter markeringen.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
