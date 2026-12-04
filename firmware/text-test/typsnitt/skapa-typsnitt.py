#!/usr/bin/env python3
"""Gör typsnittstabellen src/typsnitt.cpp av typsnittsfilerna i den här mappen.

Varje tecken ritas med FreeType i fyra gånger storleken och skalas ner, så att
varje bildpunkt får sin täckning (hur mycket av punkten tecknet täcker). Täckningen
sparas med fyra bitar, alltså 16 nivåer. Det ger jämna kanter på skärmen.

Behöver Python 3 med Pillow (FreeType och raqm). Kör från vilken mapp som helst:

    python3 skapa-typsnitt.py                 # alla kandidater
    python3 skapa-typsnitt.py inter           # bara en
    python3 skapa-typsnitt.py inter nunito    # några

Storlekar, vikter och teckenuppsättning ändras i listorna nedan. Kör sedan om
skriptet och bygg om. Skriptet skriver också hur mycket flash varje typsnitt tar.
"""

import hashlib
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, features

MAPP = Path(__file__).resolve().parent
UT = MAPP.parent / "src" / "typsnitt.cpp"

# Kandidaterna. axlar är typsnittets variabla axlar: wght = vikt, opsz = optisk
# storlek (Inter). opsz 14 är formen för brödtext, med lite mer luft.
KANDIDATER = [
    dict(id="inter", namn="Inter", fil="inter.ttf", axlar={"wght": 500, "opsz": 14}),
    dict(id="nunito", namn="Nunito", fil="nunito.ttf", axlar={"wght": 600}),
    dict(id="atkinson", namn="Atkinson Hyperlegible Next", fil="atkinson-hyperlegible-next.ttf",
         axlar={"wght": 500}),
]

# Storlekar i bildpunkter per em (typsnittets grundmått). Skärmen har cirka
# 11,15 bildpunkter per millimeter (412 punkter på 36,96 mm).
STORLEKAR = [("stor", 44), ("liten", 30)]

# Tecknen. ? används också för tecken som saknas.
TECKEN = (
    "0123456789"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "ÅÄÖåäö"
    " .,:-%/()+?"
)
SIFFROR = "0123456789"

SKALA = 4          # ritas i fyra gånger storleken och skalas ner
NIVAER = 15        # högsta täckning med fyra bitar
KERN_MINST = 4     # minsta kerning som sparas, i 1/16 bildpunkt
FUNKTIONER = ["kern", "-liga", "-calt", "-dlig", "-clig"]

AXELNAMN = {b"Weight": "wght", b"Optical size": "opsz", "Weight": "wght", "Optical size": "opsz"}


def ladda(kandidat, em):
    typ = ImageFont.truetype(str(MAPP / kandidat["fil"]), size=em * SKALA,
                             layout_engine=ImageFont.Layout.RAQM)
    try:
        axlar = typ.get_variation_axes()
    except OSError:
        axlar = []
    if axlar:
        varden = []
        for ax in axlar:
            nyckel = AXELNAMN.get(ax["name"])
            varden.append(kandidat["axlar"].get(nyckel, ax["default"]))
        typ.set_variation_by_axes(varden)
    return typ


def langd(typ, s):
    return typ.getlength(s, features=FUNKTIONER) / SKALA


def rita_tecken(typ, c):
    """Ritar ett tecken. Svarar med (bredd, höjd, x, y, nivåer) där x och y är
    bitmappens övre vänstra hörn i förhållande till pennan på baslinjen."""
    l, t, r, b = typ.getbbox(c, anchor="ls", features=FUNKTIONER)
    px = math.ceil(max(0, -l) / SKALA) + 1
    py = math.ceil(max(0, -t) / SKALA) + 1
    w = (px * SKALA + max(r, 0) + 2 * SKALA + SKALA - 1) // SKALA
    h = (py * SKALA + max(b, 0) + 2 * SKALA + SKALA - 1) // SKALA
    stor = Image.new("L", (w * SKALA, h * SKALA), 0)
    ImageDraw.Draw(stor).text((px * SKALA, py * SKALA), c, fill=255, font=typ, anchor="ls",
                              features=FUNKTIONER)
    liten = stor.reduce(SKALA)
    q = liten.point(lambda v: int(v * NIVAER / 255.0 + 0.5))
    ruta = q.getbbox()
    if ruta is None:
        return 0, 0, 0, 0, []
    x0, y0, x1, y1 = ruta
    data = list(q.crop(ruta).tobytes())
    return x1 - x0, y1 - y0, x0 - px, y0 - py, data


def bygg(kandidat, storlek, em):
    typ = ladda(kandidat, em)
    tecken = []
    bild = bytearray()
    for c in sorted(TECKEN, key=ord):
        steg = langd(typ, c)
        b, h, x, y, niv = rita_tecken(typ, c)
        tecken.append(dict(c=c, kod=ord(c), steg=steg, b=b, h=h, x=x, y=y, niv=niv))

    # Siffrorna får samma bredd, så att räknare inte hoppar i sidled.
    bredast = max(t["steg"] for t in tecken if t["c"] in SIFFROR)
    for t in tecken:
        if t["c"] in SIFFROR:
            t["x"] += int(round((bredast - t["steg"]) / 2))
            t["steg"] = bredast

    for t in tecken:
        t["start"] = len(bild)
        niv = t["niv"]
        for i in range(0, len(niv), 2):   # två bildpunkter per byte, den första i de höga bitarna
            hog = niv[i]
            lag = niv[i + 1] if i + 1 < len(niv) else 0
            bild.append((hog << 4) | lag)

    kern = []
    bokstaver = [c for c in sorted(TECKEN, key=ord) if c not in SIFFROR and c != " "]
    ensam = {c: langd(typ, c) for c in bokstaver}
    for a in bokstaver:
        for b in bokstaver:
            k = langd(typ, a + b) - ensam[a] - ensam[b]
            k16 = int(round(k * 16))
            if abs(k16) >= KERN_MINST:
                kern.append((ord(a), ord(b), k16))

    ovan, under = typ.getmetrics()
    ovan = int(round(ovan / SKALA))
    under = int(round(under / SKALA))
    versal = -typ.getbbox("H", anchor="ls")[1] / SKALA
    xhojd = -typ.getbbox("x", anchor="ls")[1] / SKALA
    radavstand = int(round(em * 1.25))
    return dict(kandidat=kandidat, storlek=storlek, em=em, tecken=tecken, bild=bild, kern=kern,
                ovan=ovan, under=under, versal=int(round(versal)), xhojd=int(round(xhojd)),
                radavstand=radavstand)


def flash(t):
    return len(t["bild"]) + 12 * len(t["tecken"]) + 6 * len(t["kern"]) + 32


def cnamn(t):
    return f"{t['kandidat']['id']}_{t['storlek']}"


def hexrader(data, per_rad=24):
    rader = []
    for i in range(0, len(data), per_rad):
        rader.append("  " + ", ".join(f"0x{v:02X}" for v in data[i:i + per_rad]) + ",")
    return "\n".join(rader) if rader else "  0,"


def skriv(typsnitt, valda):
    ut = []
    ut.append("// Genererad av typsnitt/skapa-typsnitt.py. Ändra inte för hand, kör skriptet igen.")
    ut.append("// Täckning med fyra bitar per bildpunkt, två bildpunkter per byte, den första i de höga bitarna.")
    ut.append("//")
    for k in valda:
        fil = MAPP / k["fil"]
        summa = hashlib.sha256(fil.read_bytes()).hexdigest()[:16]
        axlar = ", ".join(f"{n} {v}" for n, v in k["axlar"].items())
        ut.append(f"// {k['namn']}: typsnitt/{k['fil']} ({axlar}), sha256 {summa}. Licens SIL OFL 1.1,")
        ut.append(f"//   se typsnitt/kallor.md.")
    ut.append("")
    ut.append('#include "typsnitt.h"')
    ut.append("")
    ut.append("namespace typsnitt {")
    ut.append("namespace {")
    ut.append("")
    for t in typsnitt:
        n = cnamn(t)
        ut.append(f"// {t['kandidat']['namn']}, {t['em']} bildpunkter per em. {flash(t)} byte.")
        ut.append(f"const uint8_t {n}_bild[] = {{")
        ut.append(hexrader(t["bild"]))
        ut.append("};")
        ut.append("")
        ut.append(f"const Tecken {n}_tecken[] = {{")
        for g in t["tecken"]:
            kod = g["kod"]
            vis = g["c"] if g["c"] not in "\\" else "\\\\"
            steg16 = int(round(g["steg"] * 16))
            ut.append(f"  {{0x{kod:04X}, {steg16}, {g['b']}, {g['h']}, {g['x']}, {g['y']}, {g['start']}}},  // {vis}")
        ut.append("};")
        ut.append("")
        ut.append(f"const Kern {n}_kern[] = {{")
        if t["kern"]:
            for i in range(0, len(t["kern"]), 6):
                bit = t["kern"][i:i + 6]
                ut.append("  " + " ".join(f"{{0x{a:04X}, 0x{b:04X}, {k}}}," for a, b, k in bit))
        else:
            ut.append("  {0, 0, 0},")
        ut.append("};")
        ut.append("")
    ut.append("}  // namespace")
    ut.append("")
    for t in typsnitt:
        n = cnamn(t)
        ut.append(f"const Typsnitt {n.upper()} = {{")
        ut.append(f"  \"{t['kandidat']['namn']}\", {t['em']}, {t['ovan']}, {t['under']}, {t['radavstand']}, "
                  f"{t['versal']}, {t['xhojd']},")
        ut.append(f"  {len(t['tecken'])}, {n}_tecken, {n}_bild, {len(t['kern'])}, {n}_kern, {flash(t)},")
        ut.append("};")
        ut.append("")
    ut.append("const Kandidat KANDIDATER[] = {")
    for k in valda:
        stor = f"{k['id']}_stor".upper()
        liten = f"{k['id']}_liten".upper()
        ut.append(f"  {{\"{k['namn']}\", &{stor}, &{liten}}},")
    ut.append("};")
    ut.append("")
    ut.append(f"const int ANTAL_KANDIDATER = {len(valda)};")
    ut.append("")
    ut.append("}  // namespace typsnitt")
    ut.append("")
    UT.write_text("\n".join(ut), encoding="utf-8")


def main():
    if not features.check("freetype2") or not features.check_feature("raqm"):
        sys.exit("Pillow saknar FreeType eller raqm. Installera Pillow med dem.")
    if [n for n, _ in STORLEKAR] != ["stor", "liten"]:
        sys.exit("STORLEKAR ska ha just namnen stor och liten, i den ordningen (se typsnitt.h).")
    val = sys.argv[1:]
    valda = [k for k in KANDIDATER if not val or k["id"] in val]
    if not valda:
        sys.exit("Okänd kandidat. Välj bland: " + ", ".join(k["id"] for k in KANDIDATER))

    typsnitt = []
    for k in valda:
        for storlek, em in STORLEKAR:
            typsnitt.append(bygg(k, storlek, em))
    skriv(typsnitt, valda)

    print(f"Skrev {UT}")
    print(f"{'Typsnitt':34} {'em':>3} {'versal':>6} {'tecken':>6} {'kern':>5} {'bild':>7} {'flash':>7}")
    for k in valda:
        summa = 0
        for t in typsnitt:
            if t["kandidat"] is not k:
                continue
            f = flash(t)
            summa += f
            print(f"{k['namn'] + ' ' + t['storlek']:34} {t['em']:3} {t['versal']:6} {len(t['tecken']):6} "
                  f"{len(t['kern']):5} {len(t['bild']):7} {f:7}")
        print(f"{k['namn'] + ', båda storlekarna':34} {'':3} {'':6} {'':6} {'':5} {'':7} {summa:7}")


if __name__ == "__main__":
    main()
