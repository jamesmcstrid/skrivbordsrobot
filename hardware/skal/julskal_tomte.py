"""Tomtedelarna till julskalet: röd luva, vit kant, vit tofs och röd rock (julen 2026).

Bygg och kontrollera: cad run hardware/skal/julskal_tomte.py
Utskrift: cad model dfm <id> --process printing --technology fdm --material pla --build-volume 220x220x250

Kroppen i julskal.py är oförändrad. Alla delar är platta siluetter som printas liggande utan stöd.
Luvan skjuts in i kanten och tofsen på luvan med laxstjärtar (spel 0,15 per sida). Kanten och rocken
fästs på kroppen med dubbelhäftande tejp. Rocken är röd, och det vita ovanför den blir skägget.
Koordinater som i julskal.py: nollpunkt i glasets mitt, z ut ur glaset.
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import build123d as bd
from cad import model

import julskal as j

ROD, VIT = "#B3201F", "#F2F2EE"
SPEL = 0.15

KANT_IN_R = j.R_TOPP + 0.3
KANT_UT_R = KANT_IN_R + 5.5
KANT_VINKEL = 24.0              # kanten går från 24 till 156 grader, där hjässan är rund
KANT_Z = (-32.0, 1.5)
LUVA_Z = (-28.0, -3.0)
TOFS_Z = (-26.0, -1.5)
TOFS_TAPP_Z = -5.5              # tofsens och kantens spår är slutna framåt, så att skarvarna inte syns
TOFS = (36.0, 49.0, 9.0)
TOFS_VINKEL = -45.0             # luvans spets pekar snett nedåt höger
ROCK_T = 1.2
SKAGG_R = 25.5                  # lockarnas mitt, runt skärmen
LOCK_R = 5.0


def polar(r, v):
    return (r * math.cos(math.radians(v)), r * math.sin(math.radians(v)))


def skiva(yta, z, fas):
    s = bd.extrude(bd.Pos(0, 0, z[0]) * yta, amount=z[1] - z[0], dir=(0, 0, 1))
    if fas:
        s = bd.chamfer(s.faces().sort_by(bd.Axis.Z)[0].edges() + s.faces().sort_by(bd.Axis.Z)[-1].edges(), fas)
    return s


def laxstjart(hals, bred, djup, spel=0.0):
    """Tapp nedåt från y 0, bredast längst ned. Når 1 mm upp i delen den sitter på."""
    p = bd.Polygon((-hals / 2, 0), (hals / 2, 0), (bred / 2, -djup), (-bred / 2, -djup), align=None)
    p += bd.Pos(0, 0.5) * bd.Rectangle(hals, 1.0)
    return bd.offset(p, amount=spel, kind=bd.Kind.INTERSECTION) if spel else p


def tapp_kant(spel=0.0):
    return bd.Pos(0, KANT_UT_R - 0.4) * laxstjart(13.0, 16.0, 2.6, spel)


def tofs_ram():
    return bd.Pos(TOFS[0], TOFS[1]) * bd.Rot(Z=TOFS_VINKEL + 90)


def tapp_tofs(spel=0.0):
    return tofs_ram() * bd.Pos(0, TOFS[2] - 0.4) * laxstjart(4.5, 7.0, 6.0, spel)


def kant_v():
    ring = bd.Circle(KANT_UT_R) - bd.Circle(KANT_IN_R)
    ring &= bd.Polygon((0, 0), polar(90, KANT_VINKEL), (90, 90), (-90, 90), polar(90, 180 - KANT_VINKEL), align=None)
    for v in (KANT_VINKEL, 180 - KANT_VINKEL):      # runda ändar
        ring += bd.Pos(*polar((KANT_IN_R + KANT_UT_R) / 2, v)) * bd.Circle((KANT_UT_R - KANT_IN_R) / 2)
    k = skiva(ring, KANT_Z, 1.2) - skiva(tapp_kant(SPEL), (KANT_Z[0] - 1, LUVA_Z[1] + 0.3), 0)
    k.label, k.color = "tomte_kant", VIT
    return k


def luva_v():
    spets = tofs_ram()
    a, b = [((spets * bd.Pos(x, TOFS[2] - 0.6)).position.X, (spets * bd.Pos(x, TOFS[2] - 0.6)).position.Y)
            for x in (-4.5, 4.5)]
    over, under = (a, b) if a[1] > b[1] else (b, a)
    # konturen går ned innanför kanten och skärs sedan av mot den, så att hörnen blir trubbiga
    vb, hb = (-29.0, 18.0), (31.0, 18.0)
    yta = bd.make_face(bd.Wire([
        bd.Spline(vb, (-25.0, 42.0), (-9.0, 61.0), (10.0, 67.0), over),
        bd.Line(over, under),
        bd.Spline(under, (22.5, 43.0), (24.5, 33.0), hb),
        bd.Line(hb, vb),
    ]))
    l = skiva(yta, LUVA_Z, 0)
    # bara den långa ytterkanten fasas: kärnan klarar inte innerkurvan
    langa = [max((e for e in l.faces().sort_by(bd.Axis.Z)[z].edges()), key=lambda e: e.length) for z in (0, -1)]
    l = bd.chamfer(langa, 1.2)
    djup = (LUVA_Z[0] - 1, LUVA_Z[1] + 1)
    l -= skiva(bd.Circle(KANT_UT_R + 0.1), djup, 0) + skiva(tofs_ram() * bd.Circle(TOFS[2] + 0.1), djup, 0)
    l += skiva(tapp_kant(), LUVA_Z, 0) + skiva(tapp_tofs(), (LUVA_Z[0], TOFS_TAPP_Z), 0)
    l.label, l.color = "tomte_luva", ROD
    return l


def tofs_v():
    t = skiva(bd.Pos(TOFS[0], TOFS[1]) * bd.Circle(TOFS[2]), TOFS_Z, 1.5)
    t -= skiva(tapp_tofs(SPEL), (TOFS_Z[0] - 1, TOFS_TAPP_Z + 0.3), 0)
    t.label, t.color = "tomte_tofs", VIT
    return t


def rock_v():
    yta = j.kontur(j.FAS + 0.8) & (bd.Pos(0, -37.5) * bd.Rectangle(100, 47))      # y -61 till -14
    yta -= bd.Circle(SKAGG_R + 2.0)
    for i in range(9):
        yta -= bd.Pos(*polar(SKAGG_R, -90 + (i - 4) * 18.0)) * bd.Circle(LOCK_R)
    for y in (-35.0, -48.0):                                                      # kroppens två knappar syns vita
        yta -= bd.Pos(0, y) * bd.Circle(3.7)
    r = skiva(yta, (j.FRAM_Z, j.FRAM_Z + ROCK_T), 0)
    r.label, r.color = "tomte_rock", ROD
    return r


def pa_badden(d, fram_ned=False):
    if fram_ned:                    # kanten och tofsen: spåret öppnar uppåt, inget tak att brygga
        d = d.moved(bd.Rot(Y=180))
    return d.moved(bd.Pos(0, 0, -d.bounding_box().min.Z))


@model
def tomte_julskal():
    """Hopsatt med kropp, lucka och kort."""
    delar = [j.kropp_v(), j.lucka_v(), j.kort_v(), kant_v(), luva_v(), tofs_v(), rock_v()]
    delar[0].color = VIT
    delar[1].color = VIT
    return bd.Compound(children=delar, label="julskal_tomte").moved(bd.Rot(X=90 - j.LUTNING))


@model
def julskal_kant():
    return pa_badden(kant_v(), fram_ned=True)


@model
def julskal_luva():
    return pa_badden(luva_v())


@model
def julskal_tofs():
    return pa_badden(tofs_v(), fram_ned=True)


@model
def julskal_rock():
    return pa_badden(rock_v())


def kontroll():
    delar = {"kropp": j.kropp_v(), "lucka": j.lucka_v(), "kort": j.kort_v(),
             "kant": kant_v(), "luva": luva_v(), "tofs": tofs_v(), "rock": rock_v()}
    nya = ("kant", "luva", "tofs", "rock")
    fel = 0
    for n in nya:
        ok = len(delar[n].solids()) == 1 and delar[n].is_valid
        fel += not ok
        print(f"{'ok ' if ok else 'FEL'} {n}: {len(delar[n].solids())} bit, {delar[n].volume * 1.24e-3:.0f} g massivt")
    namn = list(delar)
    for i, a in enumerate(namn):
        for b in namn[i + 1:]:
            if b not in nya:
                continue
            s = delar[a] & delar[b]
            v = 0.0 if s is None else (s.volume if hasattr(s, "volume") else sum(x.volume for x in s))
            ok = v < 1e-3
            fel += not ok
            if not ok or {a, b} & {"luva"} or a == "kropp":
                print(f"{'ok ' if ok else 'FEL'} {a} mot {b}: snitt {v:.3f} mm3, avstånd {delar[a].distance_to(delar[b]):.2f} mm")
    # luvan ska bara nå kroppen genom kanten: en kontur som korsar sig själv ger avstånd nära 0 (hände 2026-12-23)
    for a, minst in (("kropp", 2.0), ("lucka", 2.0), ("kort", 10.0)):
        d = delar[a].distance_to(delar["luva"])
        fel += d < minst
        print(f"{'ok ' if d >= minst else 'FEL'} luvan minst {minst} mm från {a}: {d:.2f}")
    # vältning, räknat som i kontroll_julskal.py. 35 procent av massiv vikt för de tjocka delarna (antaget, gles fyllning)
    stall = bd.Rot(X=90 - j.LUTNING)
    andel = {"kropp": 1, "lucka": 1, "rock": 1, "kant": 0.35, "luva": 0.35, "tofs": 0.35}
    m = [(delar[n].volume * 1.24e-3 * a, delar[n].moved(stall).center()) for n, a in andel.items()]
    m += [(5.0, j.hallare_v().moved(stall).center()), (14.0, delar["kort"].moved(stall).bounding_box().center())]
    k = delar["kropp"].moved(stall)
    golv = k.bounding_box().min.Z
    bak = max(f.bounding_box().max.Y for f in k.faces().filter_by(bd.GeomType.PLANE)
              if f.normal_at().Z < -0.9999 and abs(f.center().Z - golv) < 1e-3)
    tot = sum(a for a, _ in m)
    ty = sum(a * c.Y for a, c in m) / tot
    topp = max(delar[n].moved(stall).bounding_box().max.Z for n in nya)
    print(f"totalt {tot:.0f} g, {topp - golv:.0f} mm hög, välter vid cirka {tot * (bak - ty) / -golv:.0f} g mitt på glaset")
    print("ALLT OK" if not fel else f"{fel} FEL")
    return fel


if __name__ == "__main__":
    for m in (julskal_kant, julskal_luva, julskal_tofs, julskal_rock, tomte_julskal):
        m()
    sys.exit(1 if kontroll() else 0)
