"""Testbit v2 för skrivarens toleranser: servofack, skruvhål, insatser och glasets fördjupning.

Bygg: cad run hardware/skal/testbit.py
Kolla: cad model dfm <id> --process printing --technology fdm --build-volume 220x220x250

Printas plant som den står, PLA, 0,2 mm lager, inga stöd. Servomåtten kommer från docs/matt.md.
Glasets mått kommer från Waveshares ritning och är inte kontrollerat. Insatserna är inte uppmätta.
Hålraderna går från minst till störst med början vid det fasade hörnet.
v2: kabelskåran borttagen, glasringen har 4 mm gods och är flyttad.
"""
import build123d as bd
from cad import model

# Servo, uppmätt (docs/matt.md)
SERVO_L = 22.9
SERVO_B = 12.1
SKRUV_CC = 27.0
SPEL = 0.2              # spel per sida i facket

TJOCKLEK = 6.0
SERVOSKRUV = 1.7        # M2 direkt i plasten, en insats får inte plats bredvid facket
# Kabelskåran är borttagen i v2: den överlappade höger servoskruvhål.
# En ny skåra ritas först när servots kabeluttag är mätt.

INSATSHAL = (3.0, 3.2, 3.4)
INSATSDJUP = 5.0
SKRUVHAL = (1.6, 1.7, 1.8, 2.2, 2.4)   # tre för gängning i plast, två fria

GLAS_D = 44.77          # Waveshares ritning
GLAS_SPEL = 0.15        # per sida
RING_GODS = 4.0         # radiellt gods runt glasets fördjupning


def hal(x, y, d, djup=TJOCKLEK):
    return bd.Pos(x, y, TJOCKLEK - djup / 2) * bd.Cylinder(d / 2, djup)


def servoplatta():
    platta = bd.Pos(0, 7, TJOCKLEK / 2) * bd.Box(36, 32, TJOCKLEK)
    # Fasat hörn uppe till vänster markerar var de minsta hålen börjar
    horn = platta.edges().filter_by(bd.Axis.Z).group_by(bd.Axis.X)[0].sort_by(bd.Axis.Y)[-1]
    platta = bd.chamfer(horn, 4)

    fack_l = SERVO_L + 2 * SPEL
    fack_b = SERVO_B + 2 * SPEL
    platta -= bd.Pos(0, 0, TJOCKLEK / 2) * bd.Box(fack_l, fack_b, TJOCKLEK)
    for x in (-SKRUV_CC / 2, SKRUV_CC / 2):
        assert abs(x) - fack_l / 2 - SERVOSKRUV / 2 >= 1.0
        platta -= hal(x, 0, SERVOSKRUV)

    for x, d in zip((-10, 0, 10), INSATSHAL):
        platta -= hal(x, 11.5, d, INSATSDJUP)
    for x, d in zip((-12, -6, 0, 7, 13), SKRUVHAL):
        platta -= hal(x, 18.5, d)

    platta.label = "servoplatta"
    return platta


def glasring():
    fordjupning = (GLAS_D + 2 * GLAS_SPEL) / 2
    ring = bd.Pos(0, 0, 2) * bd.Cylinder(fordjupning + RING_GODS, 4)
    ring -= bd.Pos(0, 0, 2) * bd.Cylinder(20, 4)
    ring -= bd.Pos(0, 0, 3) * bd.Cylinder(fordjupning, 2)
    ring.label = "glasring"
    return ring


@model
def testbit():
    platta = servoplatta()
    ring = bd.Pos(48, 7, 0) * glasring()
    assert len(platta.solids()) == 1 and len(ring.solids()) == 1
    assert platta.distance_to(ring) > 2
    return bd.Compound(children=[platta, ring], label="testbit")


if __name__ == "__main__":
    testbit()
