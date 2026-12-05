"""Testbit v3: lutaxeln, tappen, presspassningar och kabelmått.

Bygg: cad run hardware/skal/testbit_v3.py
Kolla: cad model dfm <id> --process printing --technology fdm --build-volume 220x220x250

PLA, 0,2 mm lager, inga stöd. Varje del ligger som den verkliga delen ska printas:
provpoddarna stående med utsidan mot bädden (B28), axlarna liggande (B11), lagerväggen
stående med hålen vågräta som i bakskalet (B29), locken och gallren med utsidan nedåt.

Provanvisning: README.md i samma mapp. Testbit v2 (testbit.py) står kvar oförändrad.

DFM-kontrollen lämnar sex varningar med flit:
- Bron på 13 mm över lockets ficka i provpoddarna. Den riktiga podden får samma tak,
  så provet visar om skrivaren klarar det.
- De tre runda lagerhålen är vågräta och över 10 mm. De jämförs med det fjärde, droppformade.

Volym cirka 27,5 cm³. Grovt uppskattat 25 g PLA och 2 till 3 timmar. Ingen slicer har räknat.

Delar, 13 stycken:
- Bottenplatta med stående vägg. Väggen har tapphål och lagerhål, plattan har
  gallerhål och en mätkant för kablar. Det fasade hörnet visar var varje rad börjar.
- Tre provpoddar, märkta med 1, 2 och 3 skåror. Infällt lock undertill och insats uppifrån.
- Tre lock och tre gallerskivor, likadana inom varje sort. Ett nytt per hål.
- Tre håliga axlar, kortast är nummer 1.
"""
import math

import build123d as bd
from cad import model

# ---------------------------------------------------------------------------
# Uppmätt eller provat (docs/matt.md)
# ---------------------------------------------------------------------------
HORN_NAV_H = 4.0        # Hornets navhöjd
SKRUVHUVUD_D = 4.0      # Centrumskruvens huvud
M2_FRI = 2.4            # M2 går fritt först i 2,4 mm (testbit v2)
GLAS_SPEL = 0.15        # Glaset passar perfekt med 0,15 per sida (testbit v2), jämförelse

# ---------------------------------------------------------------------------
# Antaganden. Inget här är mätt. Källan står på varje rad.
# ---------------------------------------------------------------------------
HORN_NAV_D = 7.0        # matt.md: hornets bredd vid axeln 7,0. Antaget att navet är lika brett
HORN_BREDD_SPETS = 4.0  # matt.md: bredd vid spetsen
HORN_SPETS_R = 16.0     # matt.md: yttersta hålet 14,0 från mitten, plus cirka 2 till spetsen
HORN_KAP = 5.0          # granskning fråga 3 säger cirka 6. Kortare ger en smalare axel
AXEL_GODS = 1.2         # Tre väggar med 0,4 mm munstycke (formgivning antar 0,4)
AXEL_PLAN = 1.0         # Plan yta under axeln så att den ligger stilla på bädden (D-form, fråga 3)
VAGG = 4.0              # Huvudets vägg vid axel och tapp: minst 4 mm (granskning fråga 3)
AXELHOJD = 12.0         # Lutaxeln ligger 12 mm ovanför bakskalets kant mot bädden (B29)
PODD_D = 20.0           # B28
PODD_H = 10.0           # B28
LOCK_D = 13.0           # B28
LOCK_T = 2.0            # Lockets tjocklek och fickans djup. Inte bestämt
INSATS_DJUP = 5.0       # Som i v2. Insatserna är inte uppmätta, antas högst 4 mm långa
BRYGGLAGER = 0.4        # Två lager över lockets ficka, sticks hål på med skruven
GALLER_D = 22.0         # Nackgallrets öppning (formgivning). Var presspassningen sitter är inte ritat
GALLER_T = 2.0          # Bakskalets vägg (formgivning)
GALLER_HAL = 2.0        # 19 hål Ø 2 med 3,6 mm delning (formgivning)
GALLER_DELNING = 3.6

# ---------------------------------------------------------------------------
# Det som provas. Varje rad går från minst till störst, från det fasade hörnet.
# ---------------------------------------------------------------------------
PRESS_SPEL = (0.06, 0.13, 0.20)     # per sida, lock och galler. Poddar 1, 2, 3
INSATSHAL = (3.0, 3.2, 3.4)         # poddar 1, 2, 3
FICKA_SPEL = (0.0, 0.1, 0.2)        # hornets ficka per sida, axlar 1, 2, 3
BORR = (4.4, 4.6, 4.8)              # hålet genom axeln, axlar 1, 2, 3
AXEL_L = (12.0, 14.0, 16.0)         # längden märker axeln
LAGER_SPEL = (0.1, 0.2, 0.3)        # runda lagerhål per sida, sedan ett droppformat
DROPPE_SPEL = 0.2
TAPPHAL = (2.2, 2.4, 2.6)           # M2-spetsens hål i huvudets vägg
KABEL_TJOCK = (0.9, 1.1, 1.3, 1.5)          # servokabeln på högkant
KABEL_BRED = (2.8, 3.1, 3.4, 3.7, 4.0)      # servokabeln platt
STROM_D = (3.0, 3.4, 3.8, 4.2, 4.6, 5.0)    # strömkabelns ytterdiameter

PLATTA_T = GALLER_T
MIN_GODS = 1.2          # minsta gods mellan två prov
FAS_BADD = 0.4          # fas mot bädden på lock, galler och deras hål (formgivning: fas mot bädden)


def droppe(r, topp=None):
    """Hål för vågrät utskrift: cirkel med 45 graders tak, spetsen uppåt (lokal y)."""
    s = math.sqrt(0.5)
    form = bd.Circle(r) + bd.Polygon((-r * s, r * s), (r * s, r * s), (0, r * math.sqrt(2)))
    if topp is not None:
        form &= bd.Pos(0, (topp - r) / 2) * bd.Rectangle(2 * r, topp + r)
    return form


# ---------------------------------------------------------------------------
# Hålig axel (B11)
# ---------------------------------------------------------------------------
def horn_ficka(spel):
    """Navet och den kapade armen, armen nedåt så att armens ände blir golv och inte tak.
    Navets tak är droppformat. Tvärsnitt i axelns ände."""
    bredd_kap = HORN_NAV_D - (HORN_NAV_D - HORN_BREDD_SPETS) * HORN_KAP / HORN_SPETS_R
    arm = bd.Polygon((-HORN_NAV_D / 2, 0), (-bredd_kap / 2, -HORN_KAP),
                     (bredd_kap / 2, -HORN_KAP), (HORN_NAV_D / 2, 0))
    form = droppe(HORN_NAV_D / 2) + arm     # navet får tak i 45 grader, ingen bro
    if spel > 0:
        form = bd.offset(form, amount=spel, kind=bd.Kind.INTERSECTION)
    return form, bredd_kap


def axel_radie():
    _, bredd_kap = horn_ficka(0)
    horn = math.hypot(bredd_kap / 2, HORN_KAP) + max(FICKA_SPEL) + AXEL_GODS
    golv = HORN_KAP + max(FICKA_SPEL) + AXEL_GODS + AXEL_PLAN
    return math.ceil(max(horn, golv) * 10) / 10


AXEL_R = axel_radie()


def axel(nr):
    """Axeln ligger längs X med den plana ytan på bädden. Fickan i x = 0 är den inre änden."""
    langd, spel, borr = AXEL_L[nr], FICKA_SPEL[nr], BORR[nr]
    plan = bd.Plane(origin=(0, 0, AXEL_R - AXEL_PLAN), x_dir=(0, 1, 0), z_dir=(1, 0, 0))
    tvarsnitt = bd.Circle(AXEL_R) & bd.Pos(0, AXEL_PLAN / 2) * bd.Rectangle(
        2 * AXEL_R, 2 * AXEL_R - AXEL_PLAN)
    kropp = bd.extrude(plan * tvarsnitt, amount=langd)
    kropp = bd.chamfer(kropp.edges().filter_by(bd.GeomType.CIRCLE), 0.4)

    ficka, _ = horn_ficka(spel)
    fore = kropp.volume
    kropp -= bd.extrude(plan * ficka, amount=HORN_NAV_H + 0.1, dir=(1, 0, 0))
    assert fore - kropp.volume > 0.95 * ficka.area * (HORN_NAV_H + 0.1), "fickan saknas"
    kropp -= bd.extrude(plan * droppe(borr / 2), amount=langd, dir=(1, 0, 0))

    # Fickans arm ska ha gods kvar mot den plana ytan
    assert AXEL_R - AXEL_PLAN - (HORN_KAP + spel) >= MIN_GODS - 0.01
    assert AXEL_R - (HORN_NAV_D / 2 * math.sqrt(2) + spel) >= MIN_GODS
    assert borr / 2 > SKRUVHUVUD_D / 2
    kropp.label = f"axel_{nr + 1}"
    return kropp


# ---------------------------------------------------------------------------
# Provpodd (B11, B28), lock och galler (B28, B29)
# ---------------------------------------------------------------------------
NERE = (bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)


def hal_mot_badden(r, djup):
    """Runt hål från bädden, med fas i mynningen mot elefantfoten."""
    return (bd.Cylinder(r, djup, align=NERE)
            + bd.Cone(r + FAS_BADD, r, FAS_BADD, align=NERE))


def skiva(r, t):
    """Lock eller gallerskiva, utsidan mot bädden, fasad mot bädden."""
    s = bd.Cylinder(r, t, align=NERE)
    return bd.chamfer(s.edges().filter_by(bd.GeomType.CIRCLE).sort_by(bd.Axis.Z)[0], FAS_BADD)


def provpodd(nr):
    """Stående, utsidan mot bädden. Lockets ficka nedtill, insatsen uppifrån."""
    spel, insats = PRESS_SPEL[nr], INSATSHAL[nr]
    podd = bd.Cylinder(PODD_D / 2, PODD_H, align=NERE)
    podd = bd.chamfer(podd.edges().filter_by(bd.GeomType.CIRCLE).sort_by(bd.Axis.Z)[0], FAS_BADD)
    lock_r = LOCK_D / 2 + spel
    podd -= hal_mot_badden(lock_r, LOCK_T)
    fri_botten = LOCK_T + BRYGGLAGER
    podd -= bd.Pos(0, 0, fri_botten) * bd.Cylinder(M2_FRI / 2, PODD_H - fri_botten, align=NERE)
    podd -= bd.Pos(0, 0, PODD_H - INSATS_DJUP) * bd.Cylinder(insats / 2, INSATS_DJUP, align=NERE)
    # Märkning: nr + 1 lodräta skåror bak
    for i in range(nr + 1):
        x = (i - nr / 2) * 2.4
        y = math.sqrt((PODD_D / 2) ** 2 - x ** 2)
        podd -= bd.Pos(x, y, PODD_H / 2) * bd.Box(1.0, 1.6, PODD_H)
    assert PODD_D / 2 - lock_r - 0.8 >= MIN_GODS     # gods mellan ficka och skåra
    assert PODD_H - INSATS_DJUP - fri_botten >= 2.0   # fritt hål mellan bro och insats
    podd.label = f"provpodd_{nr + 1}"
    return podd


def lock():
    return skiva(LOCK_D / 2, LOCK_T)


def gallerskiva():
    s = skiva(GALLER_D / 2, GALLER_T)
    punkter = [(0, 0)]
    for i in range(6):
        v = math.radians(60 * i)
        punkter.append((GALLER_DELNING * math.cos(v), GALLER_DELNING * math.sin(v)))
        punkter.append((2 * GALLER_DELNING * math.cos(v), 2 * GALLER_DELNING * math.sin(v)))
        v2 = v + math.radians(30)
        r2 = GALLER_DELNING * math.sqrt(3)
        punkter.append((r2 * math.cos(v2), r2 * math.sin(v2)))
    assert len(punkter) == 19
    for x, y in punkter:
        s -= bd.Pos(x, y, 0) * bd.Cylinder(GALLER_HAL / 2, GALLER_T, align=NERE)
    return s


# ---------------------------------------------------------------------------
# Bottenplatta: lagervägg bak, mätkam fram, gallerhål mellan
# ---------------------------------------------------------------------------
FAS = 4.0               # det fasade hörnet, som i v2
VAGG_H = 23.0
KANT = 4.0              # gods mot ändarna
KAM_T = 2.0             # mätkammens tjocklek
DROPPE_TOPP = 0.8       # droppens tak kapas så att bron blir under 5 mm


def vagg_hal():
    """(x, radie, form, namn) för väggens hål, från vänster."""
    hal = []
    x = KANT + max(TAPPHAL) / 2 + 1.0
    for d in TAPPHAL:
        hal.append((x, d / 2, bd.Circle(d / 2), f"tapp {d}"))
        x += 5.0
    lager_r = [AXEL_R + s for s in LAGER_SPEL] + [AXEL_R + DROPPE_SPEL]
    x += -5.0 + max(TAPPHAL) / 2 + 3.0 + lager_r[0]
    for i, r in enumerate(lager_r):
        if i < len(LAGER_SPEL):
            hal.append((x, r, bd.Circle(r), f"lager {LAGER_SPEL[i]}"))
        else:
            hal.append((x, r, droppe(r, topp=r + DROPPE_TOPP), f"droppe {DROPPE_SPEL}"))
        x += 2 * max(lager_r) + 3.0
    return hal


def skaror():
    """(x_mitt, bredd, djup, rund) för mätkammen, från vänster."""
    ut = []
    x = FAS + 3.0
    for grupp, djup_rak, rund in ((KABEL_TJOCK, 3.0, False), (KABEL_BRED, 4.0, False),
                                  (STROM_D, None, True)):
        for b in grupp:
            djup = b + 1.0 if rund else djup_rak
            ut.append((x + b / 2, b, djup, rund))
            x += b + 2.5
        x += 3.0
    return ut


def fasa_overst_vanster(box):
    kant = box.edges().filter_by(bd.Axis.Y).group_by(bd.Axis.X)[0].sort_by(bd.Axis.Z)[-1]
    return bd.chamfer(kant, FAS)


def bottenplatta():
    hal = vagg_hal()
    kam = skaror()
    langd = max(hal[-1][0] + hal[-1][1] + KANT, kam[-1][0] + kam[-1][1] / 2 + KANT)
    max_skara = max(s[2] for s in kam)
    kam_h = PLATTA_T + max_skara + 2.0

    galler_r = GALLER_D / 2 + max(PRESS_SPEL)
    galler_y = KAM_T + 3.0 + galler_r
    djup = galler_y + galler_r + 3.0 + VAGG

    platta = bd.Box(langd, djup, PLATTA_T, align=bd.Align.MIN)
    vagg = fasa_overst_vanster(bd.Box(langd, VAGG, VAGG_H, align=bd.Align.MIN))
    kamv = fasa_overst_vanster(bd.Box(langd, KAM_T, kam_h, align=bd.Align.MIN))
    del_ = platta + bd.Pos(0, djup - VAGG, 0) * vagg + kamv

    # Hålen genom väggen, vågräta längs Y
    for x, _, form, _ in hal:
        plan = bd.Plane(origin=(x, djup, AXELHOJD), x_dir=(1, 0, 0), z_dir=(0, -1, 0))
        del_ -= bd.extrude(plan * form, amount=VAGG)
    for (x1, r1, _, n1), (x2, r2, _, n2) in zip(hal, hal[1:]):
        assert x2 - x1 - r1 - r2 >= MIN_GODS * 2, (n1, n2)
    assert hal[0][0] - hal[0][1] >= KANT - 0.01
    assert AXELHOJD - max(h[1] for h in hal) - PLATTA_T >= MIN_GODS
    assert VAGG_H - (AXELHOJD + AXEL_R + DROPPE_SPEL + DROPPE_TOPP) >= MIN_GODS * 1.5

    # Gallerhålen genom plattan
    for i, s in enumerate(PRESS_SPEL):
        gx = KANT + galler_r + i * (2 * galler_r + 4.0)
        del_ -= bd.Pos(gx, galler_y, 0) * hal_mot_badden(GALLER_D / 2 + s, PLATTA_T)
    assert gx + galler_r <= langd - KANT, (gx, langd)

    # Mätkammen: skåror uppifrån, lodräta som skårorna i bygeln och plattan
    for x, b, d, rund in kam:
        plan = bd.Plane(origin=(x, KAM_T, kam_h), x_dir=(1, 0, 0), z_dir=(0, -1, 0))
        if rund:
            rak = d - b / 2
            form = (bd.Pos(0, -rak / 2 + 0.5) * bd.Rectangle(b, rak + 1.0)
                    + bd.Pos(0, -rak) * bd.Circle(b / 2))
        else:
            form = bd.Pos(0, -d / 2 + 0.5) * bd.Rectangle(b, d + 1.0)
        del_ -= bd.extrude(plan * form, amount=KAM_T)
    for (x1, b1, *_), (x2, b2, *_) in zip(kam, kam[1:]):
        assert x2 - x1 - (b1 + b2) / 2 >= 2.0
    assert kam[0][0] - kam[0][1] / 2 >= FAS + 1.0

    del_.label = "bottenplatta"
    return del_


@model
def testbit_v3():
    platta = bottenplatta()
    delar = [platta]

    # Lösa delar framför plattan, minst 4 mm isär
    y1 = -4.0 - PODD_D / 2
    for i in range(3):
        delar.append(bd.Pos(PODD_D / 2 + i * (PODD_D + 4.0), y1, 0) * provpodd(i))
    y2 = y1 - PODD_D / 2 - 4.0 - GALLER_D / 2
    for i in range(3):
        g = bd.Pos(GALLER_D / 2 + i * (GALLER_D + 4.0), y2, 0) * gallerskiva()
        g.label = f"galler_{i + 1}"
        delar.append(g)
    y3 = y2 - GALLER_D / 2 - 4.0 - AXEL_R
    for i in range(3):
        lk = bd.Pos(LOCK_D / 2 + i * (LOCK_D + 4.0), y3, 0) * lock()
        lk.label = f"lock_{i + 1}"
        delar.append(lk)
    xa = 3 * (LOCK_D + 4.0) + 2.0
    for i in range(3):
        delar.append(bd.Pos(xa, y3, 0) * axel(i))
        xa += AXEL_L[i] + 4.0

    for d in delar:
        assert len(d.solids()) == 1, d.label
    for i, a in enumerate(delar):
        for b in delar[i + 1:]:
            assert a.distance_to(b) >= 3.0, (a.label, b.label)
    return bd.Compound(children=delar, label="testbit_v3")


if __name__ == "__main__":
    testbit_v3()
