"""Kontroller för huvud.py: snittvolymer mot kortet, luft, innanför klotet, vikter och tyngdpunkt.

Kör: cad run hardware/skal/kontroll_huvud.py
Allt skrivs ut. Inget här är en del av modellen.
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import build123d as bd
from cad.build123d import leaves

import huvud as h

PLA = 1.24e-3   # g per mm3


def bb_overlap(a, b, m=0.0):
    A, B = a.bounding_box(), b.bounding_box()
    return (A.min.X - m < B.max.X and B.min.X - m < A.max.X and A.min.Y - m < B.max.Y and B.min.Y - m < A.max.Y
            and A.min.Z - m < B.max.Z and B.min.Z - m < A.max.Z)


def snitt(part, others, namn):
    tot, tr = 0.0, []
    for o in others:
        if not bb_overlap(part, o) or o.volume < 1e-4:
            continue
        try:
            if part.distance_to(o) > 1e-4:     # snabbt nej innan den dyra snittberäkningen
                continue
            v = (part & o).volume
        except Exception as e:      # noqa
            v = float("nan")
        if v > 1e-6 or v != v:
            tot += v
            tr.append((o.label, round(v, 4)))
    print(f"  snitt {namn}: {tot:.4f} mm3  {tr[:6]}")
    return tot


def min_avstand(part, others):
    best, who = 1e9, None
    for o in others:
        if o.volume < 1e-3:
            continue
        d = part.distance_to(o)
        if d < best:
            best, who = d, o
    return best, who


if __name__ == "__main__":
    ring, skal, axel, galler = h.frontring_v(), h.bakskal_v(), h.axel_v(), h.galler_v()
    servo, servo_s, kabel = h.servo_v(), h.servo_v(0.2), h.kabel_v()
    kort = [l for l in leaves(h.kort_tradet()) if l.volume > 1e-4]
    kort_c = bd.Compound(children=kort)         # ett enda föremål: en snittberäkning per del i stället för 400
    print("kortets delar:", len(kort), "volym", round(kort_c.volume, 1))

    print("\n1. SNITT MOT KORTET")
    for namn, p in (("frontring", ring), ("bakskal", skal), ("axel", axel), ("nackgaller", galler),
                    ("servo (lådor, utan spel)", servo), ("servo med 0,2 spel", servo_s)):
        snitt(p, [kort_c], namn)
    print("\n  snitt mot bygelkablarna (z -23 till J9):")
    for namn, p in (("frontring", ring), ("bakskal", skal), ("axel", axel), ("servo", servo), ("servo +0,2", servo_s)):
        snitt(p, [kabel], namn)
    print("  kabelvolym:", round(kabel.volume, 1))
    print("\n  snitt mellan delarna:")
    delar = {"frontring": ring, "bakskal": skal, "axel": axel, "nackgaller": galler, "servo": servo}
    nam = list(delar)
    for i, a in enumerate(nam):
        for b in nam[i + 1:]:
            if bb_overlap(delar[a], delar[b]):
                v = (delar[a] & delar[b]).volume
                print(f"  {a} / {b}: {v:.4f} mm3")
    print("\n  minsta avstånd (luft):")
    for namn, p in (("servo", servo), ("bakskal", skal), ("axel", axel)):
        print(f"  {namn} till kortet: {p.distance_to(kort_c):.3f} mm")
    # frontringen: glasets ficka har 0,15 mm spel med flit (provat), allt annat ska ha minst 0,3 mm
    utanfor = [l - h.zcyl(0, 0, h.GLAS_D / 2 + 0.05, -30.0, 5.0) for l in kort if l.bounding_box().max.Z > h.SKARV_Z]
    utanfor = [u for u in utanfor if u.volume > 1e-4]
    print(f"  frontring till kortet utanför glasets kant (r > {h.GLAS_D / 2 + 0.05:.2f}): {ring.distance_to(bd.Compound(children=utanfor)):.3f} mm")
    glas = h.zcyl(0, 0, h.GLAS_D / 2, -4.7, 0.0)
    print(f"  frontring till glasets cylinder Ø {h.GLAS_D}: {ring.distance_to(glas):.3f} mm (läppens underkant z {h.LAPP_BAK_Z}, fickans spel {h.GLAS_SPEL})")
    for namn, p in (("servo", servo), ("bakskal", skal), ("axel", axel), ("frontring", ring)):
        print(f"  {namn} till J9-kablarna: {p.distance_to(kabel):.3f} mm")
    # luft i z mellan servots framsida och kortets komponenter som ligger framför servon i x och y
    sb = servo.bounding_box()
    z_front = h.SV_FRAMSIDA_Z
    bast = (1e9, None)
    for l in kort:
        if l.volume < 1e-3:
            continue
        b = l.bounding_box()
        if b.max.X > sb.min.X and b.min.X < sb.max.X and b.max.Y > sb.min.Y and b.min.Y < sb.max.Y:
            luft = b.min.Z * -1 - (-z_front)    # b.min.Z är kortets djupaste punkt
            if luft < bast[0] * 1:
                pass
            gap = z_front - b.min.Z                 # z_front är mer negativ än komponentens baksida
            gap = b.min.Z - z_front
            if gap < bast[0]:
                bast = (gap, l.label)
    print(f"  minsta z-luft servon (framsida z {z_front}) till komponent som ligger framför servon i xy: "
          f"{bast[0]:.2f} mm ({bast[1]})")

    print("\n2. INNANFÖR KLOTET (centrum 0,0,-20), största avstånd från centrum")
    def maxr(shape):
        return max(math.dist((v.X, v.Y, v.Z), (0, 0, h.CY)) for v in shape.vertices())
    def maxr_bak(delar_):
        return max(math.dist((v.X, v.Y, v.Z), (0, 0, h.CY)) for l in delar_ for v in l.vertices() if v.Z <= h.SKARV_Z)
    gal = axel & (bd.Pos(0, 0, 0) * bd.Box(60, 100, 100, align=(bd.Align.MAX, bd.Align.CENTER, bd.Align.CENTER))).moved(bd.Pos(h.R_IN, 0, 0))
    print(f"  servo: {maxr(servo):.2f} mm (klotets insida {h.R_IN})")
    print(f"  kortets delar bakom z -8: {maxr_bak(kort):.2f} mm")
    print(f"  axeln inne i huvudet, x < {h.R_IN}: {maxr(gal):.2f} mm (den går ut genom lagerhålet)")
    print(f"  frontring: {maxr(ring):.2f} mm (hörnet på Ø 50-kanten, utanför klotets Ø 62; bygelns insida ligger 4 mm från klotet)")
    # skalets insida: bärarens armar, fästen och pelare ligger innanför ytterklotet
    print("  allt i bakskalet ligger innanför ytterklotet R 31:", maxr(skal) <= h.R_UT + 1e-6)

    print("\n5. VIKT (PLA 1,24 g/cm3) OCH TYNGDPUNKT")
    mass = {}
    for namn, p in delar.items():
        if namn == "servo":
            continue
        mass[namn] = (p.volume * PLA, p.center())
        print(f"  {namn}: {p.volume / 1000:.2f} cm3, {p.volume * PLA:.1f} g")
    kort_cm = (0, 0, -6.0)
    ls = [(m, c) for m, c in mass.values()] + [(14.0, bd.Vector(*kort_cm)), (14.0, servo.center())]
    # centrum för servon: lådornas tyngdpunkt, ungefär
    tot = sum(m for m, _ in ls)
    cg = [sum(m * (c.X, c.Y, c.Z)[i] for m, c in ls) / tot for i in range(3)]
    print(f"  totalt {tot:.1f} g (axel och galler med, utan skruvar och bygel)")
    print(f"  tyngdpunkt (x,y,z) = ({cg[0]:.2f}, {cg[1]:.2f}, {cg[2]:.2f}); lutaxeln är y 0, z {h.CY}")
    print(f"  moment kring lutaxeln (y,z-plan): tyngdpunktens y {cg[1]:.2f} mm, z-avstånd {cg[2] - h.CY:.2f} mm (+ är framåt)")
    mf = 0.0
    for namn, (m, c) in mass.items():
        mf += m * (c.Z - h.CY)
    mf += 14.0 * (kort_cm[2] - h.CY) + 14.0 * (servo.center().Z - h.CY)
    print(f"  gram-millimeter framåt om lutaxeln (z-led): {mf:.0f}; i y-led: "
          f"{sum(m * c.Y for m, c in mass.values()) + 14.0 * servo.center().Y:.0f}")
