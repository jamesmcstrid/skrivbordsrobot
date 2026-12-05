# Sätter ihop bilderna från bilder.cpp till tre PNG-filer i test/bilder/.
# Kräver Pillow. Körs av Makefile: python bilder.py <mapp med ppm> <utmapp>
#
#   uttryck.png     alla elva uttryck i full styrka
#   styrka.png      fem uttryck i styrka 30, 60 och 100 %
#   reaktioner.png  hoppa till och kisa nöjt, bild för bild
#   huvud.png       lutning av hela ansiktet och förskjutning av blicken (B10)

import os
import sys

from PIL import Image, ImageDraw, ImageFont

IN, UT = sys.argv[1], sys.argv[2]
BAK = (233, 230, 223)       # samma ljusa bakgrund som skisserna
UTANFOR = (40, 40, 40)      # utanför den runda skärmen
TEXT = (40, 40, 40)


def typsnitt(storlek):
    for fil in ("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "DejaVuSans.ttf", "Arial.ttf"):
        try:
            return ImageFont.truetype(fil, storlek)
        except OSError:
            pass
    return ImageFont.load_default(storlek)


def rund(fil, sida):
    bild = Image.open(os.path.join(IN, fil + ".ppm")).convert("RGB")
    mask = Image.new("L", bild.size, 0)
    ImageDraw.Draw(mask).ellipse((0, 0, bild.width - 1, bild.height - 1), fill=255)
    ut = Image.new("RGB", bild.size, UTANFOR)
    ut.paste(bild, (0, 0), mask)
    return ut.resize((sida, sida), Image.LANCZOS)


def ark(rubrik, rader, sida, namn):
    """rader: lista av rader, varje rad en lista av (fil, text)."""
    kol = max(len(r) for r in rader)
    luft, text_h, rubrik_h = 14, 26, 40
    bredd = luft + kol * (sida + luft)
    hojd = rubrik_h + len(rader) * (sida + text_h + luft) + luft
    ark_ = Image.new("RGB", (bredd, hojd), BAK)
    rita = ImageDraw.Draw(ark_)
    rita.text((luft, 12), rubrik, fill=TEXT, font=typsnitt(18))
    liten = typsnitt(14)
    for j, rad in enumerate(rader):
        for i, (fil, text) in enumerate(rad):
            x = luft + i * (sida + luft)
            y = rubrik_h + j * (sida + text_h + luft)
            ark_.paste(rund(fil, sida), (x, y))
            w = rita.textlength(text, font=liten)
            rita.text((x + (sida - w) / 2, y + sida + 5), text, fill=TEXT, font=liten)
    ark_.save(os.path.join(UT, namn), optimize=True)


lista = {}
with open(os.path.join(IN, "lista.txt"), encoding="utf-8") as f:
    for rad in f:
        grupp, fil, text = rad.rstrip("\n").split("\t")
        lista.setdefault(grupp, []).append((fil, text))

os.makedirs(UT, exist_ok=True)
u = lista["uttryck"]
ark("Alla uttryck i full styrka, ritade av ansikte.cpp", [u[0:4], u[4:8], u[8:11]], 220, "uttryck.png")
s = lista["styrka"]
ark("Styrka 30, 60 och 100 %", [s[i:i + 3] for i in range(0, len(s), 3)], 190, "styrka.png")
ark("Hoppa till (överst) och kisa nöjt (underst), tid efter reaktionen",
    [lista["hoppar"], lista["kisar"]], 170, "reaktioner.png")
h = lista["huvud"]
ark("Lutning av hela ansiktet (överst) och förskjutning av blicken (underst), utifrån",
    [h[0:5], h[5:10]], 190, "huvud.png")
