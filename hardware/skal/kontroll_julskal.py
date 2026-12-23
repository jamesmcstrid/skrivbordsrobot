"""Kontroller för julskal.py: krockar, luft, montering bakifrån, svävande lager, vikt och vältning.

Kör: cad run hardware/skal/kontroll_julskal.py
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import build123d as bd

import julskal as j

PLA = 1.24e-3
fel = []


def kolla(namn, ok, text):
    print(f"  {'ok ' if ok else 'FEL'} {namn}: {text}")
    if not ok:
        fel.append(namn)


def volym(a, b):
    s = a & b
    if s is None:
        return 0.0
    return s.volume if hasattr(s, "volume") else sum(x.volume for x in s)


def oar(del_, lager=0.2, steg=0.6):
    """Bitar i ett lager utan något under sig i lagret före (utskriftsläge)."""
    hojd = del_.bounding_box().max.Z
    funna, fore, z = [], None, lager / 2
    while z < hojd:
        snitt = bd.section(del_, section_by=bd.Plane.XY.offset(z))
        ytor = [f.moved(bd.Pos(0, 0, -z)) for f in snitt.faces()]
        if fore is not None:
            for f in ytor:
                if all(f.distance_to(g) > 1e-3 for g in fore):
                    funna.append((round(z, 2), round(f.area, 2)))
        fore, z = ytor, z + lager
    return funna


if __name__ == "__main__":
    kropp, hall, lucka, kont, kort = j.kropp_v(), j.hallare_v(), j.lucka_v(), j.kontakt_v(), j.kort_v()
    delar = {"kropp": kropp, "hållare": hall, "lucka": lucka}

    print("1. KROCKAR OCH LUFT")
    for n, d in delar.items():
        kolla(f"{n} en enda bit", len(d.solids()) == 1, f"{len(d.solids())} bit")
        v = volym(d, kort)
        kolla(f"{n} mot kortet", v < 1e-3, f"snitt {v:.4f} mm3, avstånd {d.distance_to(kort):.2f} mm")
        v = volym(d, kont)
        kolla(f"{n} mot USB-kontakten", v < 1e-3, f"snitt {v:.4f} mm3, avstånd {d.distance_to(kont):.2f} mm")
    for a, b in (("kropp", "hållare"), ("kropp", "lucka"), ("hållare", "lucka")):
        v = volym(delar[a], delar[b])
        kolla(f"{a} mot {b}", v < 1e-3, f"snitt {v:.4f} mm3")
    v = volym(hall.moved(bd.Pos(0, 0, 1.0)), kort)
    kolla("kontrollen hittar ett planterat fel", v > 0.1, f"hållaren 1 mm in i kortet ger {v:.2f} mm3")

    print("2. MONTERING RAKT BAKIFRÅN")
    vag = j.zcyl(0, 0, j.GLAS_R + 0.05, j.BAK_Z - 5, -0.2)
    v = volym(kropp, vag)
    kolla("glaset förbi fästena", v < 1e-3, f"snitt {v:.4f} mm3")
    usb = j.box_xyz(-7.1, 6.3, -23.2, -10, j.BAK_Z - 5, -2.0)
    v = volym(kropp, usb)
    kolla("flexkabeln och USB-uttaget förbi", v < 1e-3, f"snitt {v:.4f} mm3")
    yta = hall.faces().sort_by(bd.Axis.Z)[-1]
    v = volym(kropp, bd.extrude(yta, amount=30, dir=(0, 0, -1)))
    kolla("hållaren förbi luckans fästen", v < 1e-3, f"snitt {v:.4f} mm3")
    for x, y in j.DISTANSER + j.faste_hal():
        v = volym(kropp, j.zcyl(x, y, 2.5, j.BAK_Z - 20, j.DISTANS_Z - 0.01))
        kolla(f"mejsel Ø 5 rakt in vid ({x:.1f}, {y:.1f})", v < 1e-3, f"snitt {v:.4f} mm3")

    print("3. SKRUVARNA, M2x6")
    print(f"  distanserna {6 - j.HALLARE_T:.1f} mm gänga (4,7 finns), fästena {6 - j.HALLARE_T:.1f}, luckan {6 - j.LUCKA_T:.1f}")

    print("4. SVÄVANDE BITAR I UTSKRIFTEN")
    tryck = {"kropp": kropp.moved(bd.Pos(0, 0, j.FRAM_Z) * bd.Rot(X=180)),
             "hållare": hall.moved(bd.Pos(0, 0, -(j.DISTANS_Z - j.HALLARE_T))),
             "lucka": lucka.moved(bd.Pos(0, 0, -(j.BAK_Z - j.LUCKA_T)))}
    for n, d in tryck.items():
        kolla(n, abs(d.bounding_box().min.Z) < 1e-6, "står på bädden")
        o = oar(d)
        kolla(n, not o, f"öar: {o[:5]}")

    print("5. VIKT OCH VÄLTNING (tyngdpunkt i stående läge, y bakåt, z upp)")
    stall = bd.Rot(X=90 - j.LUTNING)
    m = [(d.volume * PLA, d.moved(stall).center()) for d in delar.values()]
    m.append((14.0, kort.moved(stall).bounding_box().center()))
    for (n, d) in delar.items():
        print(f"  {n}: {d.volume / 1000:.1f} cm3, {d.volume * PLA:.0f} g massivt")
    golv = kropp.moved(stall).bounding_box()
    under = [f for f in kropp.moved(stall).faces().filter_by(bd.GeomType.PLANE)
             if f.normal_at().Z < -0.9999 and abs(f.center().Z - golv.min.Z) < 1e-3]
    fram, bak = min(f.bounding_box().min.Y for f in under), max(f.bounding_box().max.Y for f in under)
    kolla("golvytan", sum(f.area for f in under) > 2000, f"{sum(f.area for f in under):.0f} mm2 plant, från y {fram:.0f} till {bak:.0f}")
    tot = sum(a for a, _ in m)
    ty = sum(a * c.Y for a, c in m) / tot
    glas_h = -golv.min.Z
    print(f"  totalt {tot:.0f} g, hela Lo {golv.size.Z:.0f} mm hög, glasets mitt {glas_h:.0f} mm över bordet")
    kolla("står själv", fram + 5 < ty < bak - 5, f"tyngdpunkt y {ty:.0f}")
    for extra in (0, 150):
        mo = tot * (bak - ty) + extra * (bak - 25)
        print(f"  med {extra} g i botten välter ett tryck mitt på glaset vid cirka {mo / glas_h:.0f} g")
    print("ALLT OK" if not fel else f"FEL: {fel}")
    sys.exit(1 if fel else 0)
