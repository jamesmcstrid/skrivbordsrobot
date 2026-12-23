"""Julskalet: ett tillfälligt skal för skärmkortet och en vanlig USB-C-kabel, utan servon (julen 2026).

Bygg:       cad run hardware/skal/julskal.py
Utskrift:   cad model dfm <id> --process printing --technology fdm --material pla --build-volume 220x220x250
Kontroller: cad run hardware/skal/kontroll_julskal.py

Tre delar: kroppen (framsida, väggar och en fot bakåt), hållaren (platt, skruvas i kortets tre distanser)
och bakluckan. Alla skruvar är M2x6, raka och bakifrån. Inga stöd, inga insatser, ingen skumtejp.

Koordinater som i huvud.py: nollpunkt i glasets mitt på glasets framsida, x åt höger sett framifrån,
y uppåt (USB-C nedåt), z ut ur glaset. Lo lutar LUTNING grader bakåt, så golvet är ett snett plan.
Delarna vänds till utskriftsriktning sist: kroppen med ansiktet ned, luckan med utsidan ned.

Provat förut (docs/matt.md): glasets spel 0,15 per sida, M2 direkt i plast hål 1,7, fritt hål 2,4.
Antaget: USB-kontakten är rak, högst 12,5 x 8 mm och når högst 35 mm under kortets uttag.
"""
import math
from pathlib import Path

import build123d as bd
from cad import model, step
from cad.build123d import leaves

HERE = Path(__file__).resolve().parent
STEP_KORT = HERE.parent / "skarmkort" / "waveshare-1-46-med-glas.stp"

# Kortet (hardware/skarmkort/README.md)
GLAS_R = 44.77 / 2
GLAS_SPEL = 0.15
DISTANSER = [(0.0, 17.75), (12.00, -14.95), (-11.54, -15.45)]
DISTANS_Z = -10.90
USB_Y, USB_Z = -23.0, -8.6
KONTAKT = (12.5, 35.0, 8.0)     # bredd, längd med knickskydd, tjocklek. Antaget

# Formen
R_TOPP = 33.0                   # hjässan, runt glasets mitt
HORN = (20.0, -46.0, 18.0)      # nedre hörnens mitt (x, y) och radie
GOLV_Y = -64.0                  # golvet under glasets plan
LUTNING = 10.0
FRAM_Z = 1.1
LAPP_Z = 0.15                   # läppens baksida: 0,15 mm luft mot glaset
OPPNING_R = 21.5
FRAMVAGG_Z = -1.9               # framsidan är 3,0 tjock
BAK_Z = -40.0                   # väggarnas bakkant, där luckan ligger
VAGG = 1.6
GOLV_T = 2.0
FAS = 2.5                       # framkantens fas, 45 grader mot bädden
FOT_Z = -76.0                   # foten sticker ut 34 mm bakom luckan
FOT_T = 3.0
FOT_B = 52.0
LUCKA_T = 2.4

# Skruvarna
GANGA, FRI = 1.7, 2.4
FASTE_VINKLAR = (90.0, -30.0, -150.0)
FASTE_R = 26.0
FASTE_INRE_R = 22.8             # glaset (r 22,4) ska förbi bakifrån
HALLARE_T = 2.6
LUCK_VINKLAR = (45.0, 135.0)
LUCK_R, LUCK_INRE_R = 28.0, 24.3
LUCK_NERE = (31.5, -44.0)
SLITS_B, SLITS_H = 9.0, 9.0     # kabelns öppning i luckans nederkant


def box_xyz(x0, x1, y0, y1, z0, z1):
    return bd.Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * bd.Box(x1 - x0, y1 - y0, z1 - z0)


def zcyl(x, y, r, z0, z1):
    return bd.Pos(x, y, (z0 + z1) / 2) * bd.Cylinder(r, z1 - z0)


def kontur(inat=0.0):
    """Äggets kontur, förskjuten inåt."""
    x, y, r = HORN
    kanter = [bd.Edge.make_circle(R_TOPP - inat)]
    kanter += [bd.Pos(s * x, y) * bd.Edge.make_circle(r - inat) for s in (-1, 1)]
    return bd.make_hull(kanter)


def pelare(inat, z0, z1):
    return bd.extrude(bd.Pos(0, 0, z0) * kontur(inat), amount=z1 - z0, dir=(0, 0, 1))


def under_golv(upp=0.0):
    """Allt under golvplanet, flyttat uppåt längs planets normal."""
    ram = bd.Pos(0, GOLV_Y, 0) * bd.Rot(X=LUTNING)
    return ram * (bd.Pos(0, upp, 0) * bd.Box(200, 80, 400, align=(bd.Align.CENTER, bd.Align.MAX, bd.Align.CENTER)))


def luck_klack(ram, inre):
    """Fäste för en luckskruv: växer ur väggen med 45 graders undersida. Lokalt x är utåt mot väggen."""
    profil = bd.Plane.XZ * bd.Polygon((inre, BAK_Z), (inre + 20, BAK_Z), (inre + 20, BAK_Z + 30),
                                      (inre, BAK_Z + 10), align=None)
    return ram * (bd.Pos(0, 3.5, 0) * bd.extrude(profil, amount=7.0))


def luck_ramar():
    ramar = [(bd.Rot(Z=v), LUCK_INRE_R) for v in LUCK_VINKLAR]
    ramar += [(bd.Pos(0, LUCK_NERE[1], 0) * bd.Rot(Z=v), LUCK_NERE[0] - 3.5) for v in (0.0, 180.0)]
    return ramar


def luck_hal():
    pkt = [(LUCK_R * math.cos(math.radians(v)), LUCK_R * math.sin(math.radians(v))) for v in LUCK_VINKLAR]
    return pkt + [(LUCK_NERE[0], LUCK_NERE[1]), (-LUCK_NERE[0], LUCK_NERE[1])]


def faste_hal():
    return [(FASTE_R * math.cos(math.radians(v)), FASTE_R * math.sin(math.radians(v))) for v in FASTE_VINKLAR]


def kropp_v():
    ytter = pelare(0, BAK_Z, FRAM_Z)
    ytter = bd.chamfer(ytter.faces().sort_by(bd.Axis.Z)[-1].edges(), FAS)
    kropp = ytter - under_golv()
    kropp -= pelare(VAGG, BAK_Z - 1, FRAMVAGG_Z) - under_golv(GOLV_T)

    # fästen för hållaren och luckan, begränsade till konturen
    fasten = [bd.Rot(Z=v) * box_xyz(FASTE_INRE_R, 45, -3.5, 3.5, DISTANS_Z, FRAMVAGG_Z + 0.01) for v in FASTE_VINKLAR]
    klackar = [luck_klack(r, i) for r, i in luck_ramar()]
    innanfor = pelare(VAGG / 2, BAK_Z, FRAMVAGG_Z + 0.01)
    for f in fasten + klackar:
        kropp += (f & innanfor) - under_golv(GOLV_T / 2)
    for x, y in faste_hal():
        kropp -= zcyl(x, y, GANGA / 2, DISTANS_Z - 0.1, FRAMVAGG_Z - 1.0)
    for x, y in luck_hal():
        kropp -= zcyl(x, y, GANGA / 2, BAK_Z - 0.1, BAK_Z + 7.0)

    # glaset in bakifrån mot läppen, med plats för flexkabeln nedtill (som i huvud.py)
    kropp -= zcyl(0, 0, GLAS_R + GLAS_SPEL, FRAMVAGG_Z - 0.1, LAPP_Z)
    kropp -= box_xyz(-11.0, 11.0, -25.0, -19.0, FRAMVAGG_Z - 0.1, LAPP_Z) & zcyl(0, 0, 23.0, -5, 1)
    kropp -= box_xyz(-7.6, 6.8, -25.0, -19.0, FRAMVAGG_Z - 0.1, -1.5) & zcyl(0, 0, 24.6, -5, 1)
    kropp -= zcyl(0, 0, OPPNING_R, LAPP_Z - 0.1, FRAM_Z + 1)
    kropp -= bd.Pos(0, 0, FRAM_Z - 0.2) * bd.Cone(OPPNING_R, OPPNING_R + 0.4, 0.4)

    # två knappar på magen, 0,6 djupa
    for y in (-35.0, -48.0):
        kropp -= zcyl(0, y, 3.5, FRAM_Z - 0.6, FRAM_Z + 1)

    # foten: golvet fortsätter bakåt så att Lo inte välter när någon petar på skärmen
    ram = bd.Pos(0, GOLV_Y, 0) * bd.Rot(X=LUTNING)
    fot = ram * box_xyz(-FOT_B / 2, FOT_B / 2, 0, FOT_T, FOT_Z, BAK_Z + 8.0)
    bakre = fot.edges().filter_by(lambda e: abs(e.length - FOT_T) < 1e-3).sort_by(bd.Axis.Z)[:2]
    kropp += bd.fillet(bakre, 12.0)
    # fas så att fotens extra tjocklek växer ur golvet i 45 grader
    kropp -= (ram * bd.Pos(0, FOT_T, BAK_Z + 8.0) * bd.Rot(X=45) * bd.Box(FOT_B + 1, 1.42, 1.42)) & pelare(VAGG, BAK_Z, FRAMVAGG_Z)
    kropp.label, kropp.color = "julskal_kropp", "#D9DDD6"
    return kropp


def hallare_v():
    z0, z1 = DISTANS_Z - HALLARE_T, DISTANS_Z
    h = zcyl(0, 0, 29.8, z0, z1) - zcyl(0, 0, 19.0, z0 - 1, z1 + 1)
    for x, y in DISTANSER:
        v = math.degrees(math.atan2(y, x))
        h += bd.Rot(Z=v) * box_xyz(math.hypot(x, y), 24, -3.5, 3.5, z0, z1) + zcyl(x, y, 3.5, z0, z1)
    h -= box_xyz(-8.4, 8.4, -40, -10, z0 - 1, z1 + 1)                   # USB-kontakten
    for v in LUCK_VINKLAR:                                              # förbi luckans fästen
        h -= bd.Rot(Z=v) * box_xyz(LUCK_INRE_R - 0.7, 45, -4.3, 4.3, z0 - 1, z1 + 1)
    for x, y in DISTANSER + faste_hal():
        h -= zcyl(x, y, FRI / 2, z0 - 1, z1 + 1)
    h.label, h.color = "julskal_hallare", "#5B4A3B"
    return h


def lucka_v():
    z0, z1 = BAK_Z - LUCKA_T, BAK_Z
    ytter = pelare(0, z0, z1)
    ytter = bd.chamfer(ytter.faces().sort_by(bd.Axis.Z)[0].edges(), 1.2)
    l = ytter - under_golv(FOT_T + 0.3)
    golv = GOLV_Y + math.tan(math.radians(LUTNING)) * -BAK_Z + FOT_T
    l -= box_xyz(-SLITS_B / 2, SLITS_B / 2, golv - 10, golv + SLITS_H - SLITS_B / 2, z0 - 1, z1 + 1)
    l -= zcyl(0, golv + SLITS_H - SLITS_B / 2, SLITS_B / 2, z0 - 1, z1 + 1)
    for x, y in luck_hal():
        l -= zcyl(x, y, FRI / 2, z0 - 1, z1 + 1)
    for i in range(-2, 3):                                              # luft, fem lodräta spår
        l -= bd.extrude(bd.Pos(i * 6.0, 2.0, z0 - 1) * bd.SlotOverall(22.0 - 4 * abs(i), 2.4, rotation=90),
                        amount=LUCKA_T + 2, dir=(0, 0, 1))
    l.label, l.color = "julskal_lucka", "#5B4A3B"
    return l


def kontakt_v():
    b, l, t = KONTAKT
    k = box_xyz(-b / 2, b / 2, USB_Y - 0.3 - l, USB_Y - 0.3, USB_Z - t / 2, USB_Z + t / 2)
    k.label, k.color = "usb_kontakt", "#303030"
    return k


def kort_v():
    kort = [k for k in leaves(step.read(str(STEP_KORT))) if k.volume > 1e-4]
    for k in kort:
        k.color = "#1C1C1E"
    return bd.Compound(children=kort, label="kort")


@model
def julskal():
    """Hopsatt, som Lo står på bordet."""
    delar = bd.Compound(children=[kropp_v(), hallare_v(), lucka_v(), kontakt_v(), kort_v()], label="julskal")
    return delar.moved(bd.Rot(X=90 - LUTNING))


@model
def julskal_kropp():
    return kropp_v().moved(bd.Pos(0, 0, FRAM_Z) * bd.Rot(X=180))


@model
def julskal_hallare():
    return hallare_v().moved(bd.Pos(0, 0, -(DISTANS_Z - HALLARE_T)))


@model
def julskal_lucka():
    return lucka_v().moved(bd.Pos(0, 0, -(BAK_Z - LUCKA_T)))


if __name__ == "__main__":
    julskal_kropp()
    julskal_hallare()
    julskal_lucka()
    julskal()
