"""Huvudet: frontring, bakskal, hålig axel och nackgaller (B20, B23, B28, B29, B34, B35).

Bygg:   cad run hardware/skal/huvud.py
Kolla:  cad model dfm <id> --process printing --technology fdm --build-volume 220x220x250
        (en gång per del: huvud_frontring, huvud_bakskal, huvud_axel, huvud_nackgaller)
Hela kontrollen (snitt mot kortet, luft, vikt): cad run hardware/skal/kontroll_huvud.py (tar flera minuter)

Koordinater (världsläget, "v-ramen"): nollpunkt i glasets mitt på glasets framsida, x åt höger sett
framifrån (= Los vänstra sida), y uppåt, z ut ur glaset. Kortet ligger på negativ z. Lutaxeln är
x-axeln genom (y 0, z -20). Klotet har centrum (0, 0, -20), Ø 62 ut och Ø 58 in.
Delarna ritas i v-ramen och vänds sedan till utskriftsriktning, så samma tal gäller överallt.
Mått: Waveshares STEP-modell (kortet), docs/matt.md (servot), testbit_v3.py (passningar).

KONSTRUKTIONSVAL (de öppna frågorna)
1. Frontringen skruvas FRÅN SIDAN (2026-12-12, B38). Förut höll tre pelare Ø 4,2 och 27 mm långa,
   med M2x8 från bakhuvudet. De gick av två gånger när skärmen sattes i: lagren ligger tvärs över en
   stående pelare, och pelarna gick bara tiondelar förbi kortets kant.
   Nu har ringen tre korta klackar (6 mm breda, r 21,3 till 25,7, 6 mm långa bakom skarven) vid
   90, -160 och -20 grader. Klackarna har ett radiellt hål Ø 1,7 i z -11,4, och en M2x6 går genom
   bakskalets vägg och gängar i klacken (4,3 mm gänga). Vinklarna är de enda lediga: nedtill sitter
   armarna, servots fästen och kortets USB-C, och rakt åt sidan sitter poddarna (svept var 5:e grad
   mot bakskalet, kortet och servot). Den ojämna delningen gör att ringen bara går i på ett sätt.
   Bakom glasmodulen (z < -3) får ringen gods inåt till r 21,3 vid klackarna, med 45 graders fas
   mot glasets ficka, så att klacken står på massiv plast. Bakskalets vägg förtjockas inåt till
   r 26,0 vid varje skruv (8,4 mm bred, så att den växer ihop med armarna intill i stället för att
   lämna slitsar). Skruvhuvudet ligger i en rund försänkning Ø 4,4 med plan botten i r 27,4.
   Ringens baksida vilar på bakskalets kant, så hålen ligger i linje när ringen är intryckt.
2. Bärarens tre armar växer ur bakskalets vägg. Varje arm är en lodrät kloss (z -8 till plattans
   undersida) där den ligger utanför kortet, med en 45 graders ramp upp mot en tunn platta (1,6 mm)
   som ligger mot distansens ovansida. Därför behövs inga stöd: klossen står på bädden, rampen är
   45 grader och plattan hänger bara cirka 4 mm fritt (en varning i kontrollen, med flit). Armarna
   går åt sidan, inte radiellt (det var för de pelare som fanns förut). Servots två fästen är lodräta plattor
   med 45 graders underkant som trycker mot flänsarnas ovansida (x). Servots egna skruvar går in i
   dem från flänsens undersida, snett från framsidan innan kortet sätts i. Hålen i fästena är
   förskjutna 0,25 mm bort från huset (flänshålet Ø 2,5 har 0,25 mm slack) så att väggen mot huset
   blir 1,25 mm.
3. Monteringsordning (B38): (a) servot i från framsidan, skruvas i de två fästena. (b) En bit
   enkelhäftande skumtejp (cirka 1 mm, 0,5 mm hoptryckt, antaget) på var och en av armarnas plattor.
   (c) Kortet läggs på armarna. Det skruvas inte. (d) Ringen läggs över glaset med klackarna i sina
   luckor och trycks ned tills den vilar på bakskalets kant. (e) Tre M2x6 från sidan. (f) Axeln trycks
   utifrån genom lagret tills hornet glider på servoaxeln, centrumskruven genom axeln. (g) Nackgallret.
4. KORTET KLÄMS, INGA SKRUVAR I DISTANSERNA. Alla tre armarnas plattor ligger 0,5 mm djupare än
   distansernas ovansida (z -11,40), och kortet kläms mellan ringens läpp (0,1 mm luft mot glaset) och
   skumtejpen. Förut skruvades övre och högra distansen genom nackhålet, snett med mejsel, och det var
   pilligt. Vänstra distansen ligger 3,05 mm framför servot och kunde aldrig skruvas.
5. Nackgallret trycks in UTIFRÅN i ett säte Ø 21,52 (Ø 21,4 plus 0,06 per sida) som öppnar bakåt.
   Det vilar mot en kant Ø 20 på insidan, 1,2 mm tjock (z -47,1 till -45,9), buren av en kon på
   insidan. Konens ände, kantens undersida, går ut till klotets insida (r 13,05), så att den sitter i
   väggen från första lagret. Förut började den som en ö i luften (2026-12-12). Undersidan är en plan
   ring 3 mm bred som hänger ut från väggen: en varning, inget fel.
   Gallrets utsida ligger i z -49,1, ungefär i klotets yta vid sätets kant. Nackhålet är Ø 20 genom
   kanten. En skåra 1,5 mm bred och 1 mm djup i sätets kant, nedtill mot halsen, ger plats för en
   liten mejsel att bända ut gallret. Nackhålet behövs inte längre för mejseln (B38), bara för högtalaren.
6. Frontringens läpp är 1,0 mm tjock (z 0,1 till 1,1, alltså 0,1 mm luft mot glaset) och 0,8 mm i
   kanten efter fasen 0,2. Urtagen nedtill ger minst 0,3 mm luft till flexfliken, kretskortets
   hörn och USB-C-kontakten. Glasets ficka har 0,15 mm spel, som provades. Vid flexfliken är
   ringens yttervägg förtjockad 0,3 mm (R 31,3 i stället för 31, 17 mm bred) för att väggen ska
   bli minst 0,8 mm. Det syns som ett knappt märkbart steg på ringens undersida.

KVAR, RITAS INTE: transportlåsets hål, högtalarens fäste, servokabelns väg, bygel, poddar, krage.
"""
import math
from pathlib import Path

import build123d as bd
from cad import model, step
from cad.build123d import leaves

HERE = Path(__file__).resolve().parent
STEP_KORT = HERE.parent / "skarmkort" / "waveshare-1-46-med-glas.stp"

# ---------------------------------------------------------------------------
# Uppmätt eller ur Waveshares modell (docs/matt.md, hardware/skarmkort/README.md)
# ---------------------------------------------------------------------------
GLAS_D = 44.77
GLAS_SPEL = 0.15
HORN_NAV_H = 4.0
HORN_NAV_D = 7.0        # antaget: navet lika brett som hornets bredd vid axeln
HORN_BREDD_SPETS = 4.0
HORN_SPETS_R = 16.0
HORN_KAP = 4.5          # B34
FICKA_SPEL = 0.0        # B34, provat i testbit v3
AXEL_GODS = 1.2
AXEL_PLAN = 1.0
SKRUVHUVUD_D = 4.0
BORR = 4.4              # hålet genom axeln, provat
PRESS_SPEL = 0.06       # lock och galler, provat
LAGER_SPEL = 0.1        # provat, runt hål
TAPPHAL = 2.6           # provat
M2_FRI = 2.4
SERVOSKRUV = 1.7        # servots egna skruvar i plast, provat
FAS_BADD = 0.4

DISTANSER = {"ovre": (0.0, 17.75), "vanster": (12.00, -14.95), "hoger": (-11.54, -15.45)}
DISTANS_OVERSIDA = -10.90
DISTANS_D = 3.5

# Servo (docs/matt.md). Axeln är x-axeln, långsidan nedåt, smala sidan mot kortet (B20)
SV_H = 23.8             # husets längd längs axeln (x)
SV_L = 22.9             # husets längd (y)
SV_B = 12.1             # husets bredd (z)
SV_FLANS_L = 32.1
SV_FLANS_T = 2.2
SV_BOTTEN_FLANS = 17.0
SV_SKRUV_CC = 27.0
SV_AXEL_FRAN_KORTSIDA = 6.4
SV_AXELTOPP = 32.0
SV_FRAMSIDA_Z = -13.95  # B20
SV_SPEL = 0.2           # per sida i facket

# ---------------------------------------------------------------------------
# Val i den här filen (antaganden där det står så)
# ---------------------------------------------------------------------------
CY = -20.0              # lutaxelns z. Klotets centrum är (0, 0, CY)
R_UT = 31.0
R_IN = 29.0
SKARV_Z = -8.0          # frontringens baksida och bakskalets öppning
RING_FRAM_Z = 1.1       # läppen är 1,0 mm tjock (z 0,1 till 1,1) och står 1,1 över glaset
LAPP_BAK_Z = 0.1        # 0,1 mm luft mellan läppens undersida och glaset
RING_OPPNING_D = 43.0
RING_YTTER_R = 25.0     # Ø 50. Klotet har radie 25 vid z = -1,67
FOG_FAS = 0.3           # två fasor på 0,3 ger skuggfogen 0,6
SERVO_X0 = -8.4         # servots botten. Valt: 3,1 mm luft till J9-kablarna, och en skruvmejsel Ø 3,0 når högra distansens skruv förbi servot
POD_INNER_X = 34.5
POD_OUTER_X = 44.5
LOCK_INFALLT = 2.0
AXEL_UT_X = POD_OUTER_X - LOCK_INFALLT   # axelns yttre ände = lockets ficka
HORN_X = SERVO_X0 + SV_AXELTOPP - HORN_NAV_H   # hornets undersida. Antaget: navets topp i höjd med axeltoppen
LAGER_R = 13.4 / 2 + 0.2 / 2 + 0.0      # ersätts nedan av axelns radie + spel
VAGG_LAGER = 4.0
LAGER_INNER_X = 26.0    # lagrets insida, ger 4,2 mm vägg vid hålkanten
TAPP_INNER_X = -26.6
NACKE_D = 20.0          # synlig öppning, lappen (kanten) runt
GALLER_D = 21.4
GALLER_T = 2.0
GALLER_HAL = 2.0
GALLER_DELNING = 3.6
GALLER_SITS_Z = -49.1   # gallrets utsida, ungefär i klotets yta vid sätets kant (R 31 vid r 10,7 ger z -49,1)
KANT_TOPP_Z = GALLER_SITS_Z + GALLER_T   # -47,1: kantens ovansida, där gallret vilar
KRAGE_BAK_Z = KANT_TOPP_Z + 1.2          # -45,9: kantens undersida, 1,2 mm tjock
SKARA_B, SKARA_DJUP = 1.5, 1.0           # bänd-skåra i sätets kant, nedtill (mot halsen)
SKUM_T = 0.5            # enkelhäftande skumtejp på vänstra armens platta, hoptryckt. Antaget, inte mätt
# Ringen skruvas från sidan (2026-12-12, ersätter pelarna som gick av): tre korta klackar på ringen går in i
# bakskalet, och en M2x6 går radiellt genom bakskalets vägg in i varje klack
SKRUV_VINKLAR = (90.0, -160.0, -20.0)   # en rakt upp, två strax under vågrätt. Nedtill är det fullt av armar,
                                        # servots fästen och kortets USB-C. Rakt åt sidan sitter poddarna
KLACK_INRE_R = 21.3     # bakom glasmodulen (z < -3,0) är kortet högst r 20,8 vid klackarna
KLACK_YTTRE_R = 25.7    # 0,3 mm luft till bakskalets platta
KLACK_BREDD = 6.0
KLACK_SLUT_Z = -14.0    # klacken är 6 mm lång bakom skarven
SIDSKRUV_Z = -11.4      # skruvens höjd: försänkningen Ø 4,4 får 1,2 mm gods till skarven
PLATTA_INRE_R = 26.0    # bakskalets vägg förtjockas inåt runt skruven så att huvudet kan sänkas in
PLATTA_BREDD = 8.4      # så bred att plattan växer ihop med armarna intill (vid 7 blev det slitsar på 0,2 och 0,4 mm), 2 mm gods vid försänkningen
PLATTA_SLUT_Z = -14.6
FORS_D = 4.4            # försänkning för huvudet Ø 3,8, som förut
FORS_BOTTEN_R = 27.4    # försänkningens plana botten, 1,4 mm gods till plattans insida. M2x6 når r 21,4
RING_INRE_R = KLACK_INRE_R
GLASMODUL_BAK_Z = -3.0
MIC_X, MIC_Z = -14.2, -27.2


def r_klot(z, r=R_UT):
    return math.sqrt(r * r - (z - CY) ** 2)


# ---------------------------------------------------------------------------
# Hålig axel (B11, B34). Samma metod som testbit_v3.py
# ---------------------------------------------------------------------------
NERE = (bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)


def droppe(r, topp=None):
    s = math.sqrt(0.5)
    form = bd.Circle(r) + bd.Polygon((-r * s, r * s), (r * s, r * s), (0, r * math.sqrt(2)))
    if topp is not None:
        form &= bd.Pos(0, (topp - r) / 2) * bd.Rectangle(2 * r, topp + r)
    return form


def horn_ficka(spel):
    bredd_kap = HORN_NAV_D - (HORN_NAV_D - HORN_BREDD_SPETS) * HORN_KAP / HORN_SPETS_R
    arm = bd.Polygon((-HORN_NAV_D / 2, 0), (-bredd_kap / 2, -HORN_KAP),
                     (bredd_kap / 2, -HORN_KAP), (HORN_NAV_D / 2, 0))
    form = droppe(HORN_NAV_D / 2) + arm
    if spel > 0:
        form = bd.offset(form, amount=spel, kind=bd.Kind.INTERSECTION)
    return form, bredd_kap


def axel_radie():
    _, bredd_kap = horn_ficka(0)
    horn = math.hypot(bredd_kap / 2, HORN_KAP) + FICKA_SPEL + AXEL_GODS
    golv = HORN_KAP + FICKA_SPEL + AXEL_GODS + AXEL_PLAN
    return math.ceil(max(horn, golv) * 10) / 10


AXEL_R = axel_radie()
AXEL_LANGD = AXEL_UT_X - HORN_X
LAGER_HAL_R = AXEL_R + LAGER_SPEL


def axel_print():
    """Liggande längs x, den plana ytan på bädden. Fickan i x = 0 är den inre änden."""
    langd = AXEL_LANGD
    plan = bd.Plane(origin=(0, 0, AXEL_R - AXEL_PLAN), x_dir=(0, 1, 0), z_dir=(1, 0, 0))
    tv = bd.Circle(AXEL_R) & bd.Pos(0, AXEL_PLAN / 2) * bd.Rectangle(2 * AXEL_R, 2 * AXEL_R - AXEL_PLAN)
    kropp = bd.extrude(plan * tv, amount=langd)
    kropp = bd.chamfer(kropp.edges().filter_by(bd.GeomType.CIRCLE), 0.4)
    ficka, _ = horn_ficka(FICKA_SPEL)
    fore = kropp.volume
    kropp -= bd.extrude(plan * ficka, amount=HORN_NAV_H + 0.1, dir=(1, 0, 0))
    assert fore - kropp.volume > 0.95 * ficka.area * (HORN_NAV_H + 0.1), "fickan saknas"
    kropp -= bd.extrude(plan * droppe(BORR / 2), amount=langd, dir=(1, 0, 0))
    assert AXEL_R - AXEL_PLAN - (HORN_KAP + FICKA_SPEL) >= 1.2 - 0.01
    assert BORR / 2 > SKRUVHUVUD_D / 2
    kropp.label = "huvud_axel"
    kropp.color = "#5B4A3B"
    return kropp


def axel_v():
    """Axeln i v-ramen: längs +x från hornet, den plana ytan (och hornets arm) mot -y."""
    a = axel_print()
    # print: axelns centrum (y 0, z AXEL_R - AXEL_PLAN), x längs axeln. Rot X -90: (y,z) -> (z,-y)
    return a.moved(bd.Pos(HORN_X, -(AXEL_R - AXEL_PLAN), CY) * bd.Rot(X=-90))


# ---------------------------------------------------------------------------
# Nackgaller (B29)
# ---------------------------------------------------------------------------
def galler_print():
    s = bd.Cylinder(GALLER_D / 2, GALLER_T, align=NERE)
    s = bd.chamfer(s.edges().filter_by(bd.GeomType.CIRCLE).sort_by(bd.Axis.Z)[0], FAS_BADD)
    pkt = [(0, 0)]
    for i in range(6):
        v = math.radians(60 * i)
        pkt.append((GALLER_DELNING * math.cos(v), GALLER_DELNING * math.sin(v)))
        pkt.append((2 * GALLER_DELNING * math.cos(v), 2 * GALLER_DELNING * math.sin(v)))
        v2 = v + math.radians(30)
        r2 = GALLER_DELNING * math.sqrt(3)
        pkt.append((r2 * math.cos(v2), r2 * math.sin(v2)))
    assert len(pkt) == 19
    for x, y in pkt:
        s -= bd.Pos(x, y, 0) * (bd.Cylinder(GALLER_HAL / 2, GALLER_T, align=NERE)
                                 + bd.Cone(GALLER_HAL / 2 + 0.3, GALLER_HAL / 2, 0.3, align=NERE))
    s.label = "huvud_nackgaller"
    s.color = "#5B4A3B"
    return s


def galler_v():
    # utsidan (bädden) vänd bakåt, mot -z: z = GALLER_SITS_Z + z_tryck. Gallret ligger på kanten i z -47,1
    return galler_print().moved(bd.Pos(0, 0, GALLER_SITS_Z))


# ---------------------------------------------------------------------------
# Frontring (B23, B29)
# ---------------------------------------------------------------------------



def _klot(r):
    return bd.Pos(0, 0, CY) * bd.Sphere(r)


def _box_z(z0, z1, half=80.0):
    return bd.Pos(0, 0, (z0 + z1) / 2) * bd.Box(2 * half, 2 * half, z1 - z0)


def frontring_v():
    z_ring = CY + math.sqrt(R_UT ** 2 - RING_YTTER_R ** 2)        # -1,67
    ytter = bd.Pos(0, 0, (z_ring + RING_FRAM_Z) / 2) * bd.Cylinder(RING_YTTER_R, RING_FRAM_Z - z_ring)
    ytter += _klot(R_UT) & _box_z(SKARV_Z, z_ring)
    # lokal förtjockning 0,3 mm (R 31,3 i stället för 31) bredvid flexfliken, så att väggen vid urtaget blir minst 0,8 mm
    ytter += (bd.Pos(0, 0, CY) * bd.Sphere(R_UT + 0.3)) & box_xyz(-9.0, 8.2, -32.0, -19.0, -4.6, z_ring)
    ring = ytter
    pocket_r = GLAS_D / 2 + GLAS_SPEL
    ring -= bd.Pos(0, 0, (RING_FRAM_Z + 1 + SKARV_Z) / 2) * bd.Cylinder(RING_OPPNING_D / 2, RING_FRAM_Z + 1 - SKARV_Z)
    ring -= bd.Pos(0, 0, (LAPP_BAK_Z + SKARV_Z - 1) / 2) * bd.Cylinder(pocket_r, LAPP_BAK_Z - SKARV_Z + 1)
    # urtag för kortets undre kant, minst 0,3 mm luft. Flexfliken (x -7,02 till 6,2, y till -23,12, z -3,8 till -2,07)
    # når r 24,16 i hörnen. Därför är ringens vägg där förtjockad 0,3 mm utåt (se nedan).
    tak0, rh, c = -2.06, 24.20, 0.3        # flexfliken: överkant z, största radie (hörnen), minsta luft
    ring -= box_xyz(-7.42, 6.6, -25.0, -19.0, SKARV_Z - 0.1, tak0 + c) & zcyl(0, 0, rh + c, SKARV_Z - 0.2, tak0 + c + 0.1)
    # kretskortets hörn och USB-C-kontakten når r 24,0 (glasmodulens kant till z -2,6)
    ring -= box_xyz(-10.5, 10.5, -25.0, -19.0, SKARV_Z - 0.1, -2.3) & zcyl(0, 0, 24.4, SKARV_Z - 0.2, -2.2)
    # glasmodulen bular ut till r 22,5 vid flexfliken: extra luft i fickan där (r 23,0)
    ring -= box_xyz(-11.0, 11.0, -25.0, -19.0, -2.6, LAPP_BAK_Z) & zcyl(0, 0, 23.0, -2.7, LAPP_BAK_Z + 0.1)
    # fasor: framsidans ytterkant 0,3 och öppningens kant 0,2 (formgivning), skarvens ytterkant 0,3
    def kant_vid(z, r):
        return [e for e in ring.edges().filter_by(bd.GeomType.CIRCLE)
                if abs(e.center().Z - z) < 1e-3 and abs(e.radius - r) < 0.05]
    r_skarv = r_klot(SKARV_Z)
    ring = bd.chamfer(kant_vid(RING_FRAM_Z, RING_YTTER_R), 0.3)
    ring = bd.chamfer(kant_vid(RING_FRAM_Z, RING_OPPNING_D / 2), 0.2)
    ring = bd.chamfer(kant_vid(SKARV_Z, r_skarv), FOG_FAS)
    # tre klackar för skruvarna från sidan. Bakom glasmodulen får ringen gods inåt runt skruven, med 45 graders fas mot glasets
    # ficka så att det printas utan stöd (ringen ligger med framsidan ned)
    fas_h = pocket_r - RING_INRE_R
    fri = (zcyl(0, 0, pocket_r, GLASMODUL_BAK_Z - 0.001, 5.0)
           + bd.Pos(0, 0, GLASMODUL_BAK_Z - fas_h / 2) * bd.Cone(RING_INRE_R, pocket_r, fas_h)
           + zcyl(0, 0, RING_INRE_R, SKARV_Z - 1.0, GLASMODUL_BAK_Z - fas_h + 0.001))
    for a in SKRUV_VINKLAR:
        # godset framför klacken, innanför skarven
        ring += (bd.Rot(Z=a) * box_xyz(KLACK_INRE_R - 1.0, R_UT, -KLACK_BREDD / 2, KLACK_BREDD / 2,
                                       SKARV_Z, GLASMODUL_BAK_Z) - fri) & _klot(R_UT)
        # klacken bakom skarven, med ett radiellt hål Ø 1,7 som skruven gängar i
        ring += bd.Rot(Z=a) * box_xyz(KLACK_INRE_R, KLACK_YTTRE_R, -KLACK_BREDD / 2, KLACK_BREDD / 2,
                                      KLACK_SLUT_Z, SKARV_Z + 0.01)
        ring -= bd.Rot(Z=a) * xcyl(0, SIDSKRUV_Z, SERVOSKRUV / 2, KLACK_INRE_R - 1.0, KLACK_YTTRE_R + 1.0)
    ring.label = "huvud_frontring"
    ring.color = "#D3D8D2"
    return ring


def frontring_print():
    # framsidan (z = RING_FRAM_Z) mot bädden: z_print = RING_FRAM_Z - z, y vänds
    return frontring_v().moved(bd.Pos(0, 0, RING_FRAM_Z) * bd.Rot(X=180))


# ---------------------------------------------------------------------------
# Bakskal (B20, B29)
# ---------------------------------------------------------------------------
def xcyl(y, z, r, x0, x1):
    return bd.Pos((x0 + x1) / 2, y, z) * bd.Rot(Y=90) * bd.Cylinder(r, x1 - x0)


def zcyl(x, y, r, z0, z1):
    return bd.Pos(x, y, (z0 + z1) / 2) * bd.Cylinder(r, z1 - z0)


def _prisma_xz(punkter, y0, y1):
    """Polygon i (x, z), utdragen i y från y0 till y1."""
    f = bd.Plane.XZ * bd.Polygon(*punkter)
    s = bd.extrude(f, amount=abs(y1 - y0) / 2, both=True)
    return bd.Pos(0, (y0 + y1) / 2, 0) * s


def _tarar(r, x0, x1, tipp=1):
    """Droppformad kloss runt lutaxeln (y 0, z CY) längs x från x0 till x1. Spetsen mot bädden (+z)."""
    s = math.sqrt(0.5) * r
    pts = [(-s, CY + s), (0, CY + r * math.sqrt(2)), (s, CY + s)]
    f = bd.Plane.YZ * (bd.Pos(0, CY) * bd.Circle(r) + bd.Polygon(*pts))
    k = bd.extrude(f, amount=abs(x1 - x0), both=True)       # utdragen åt båda hållen, kapas nedan
    k &= bd.Pos(abs(x1 - x0) / 2, 0, 0) * bd.Box(abs(x1 - x0), 100, 100)
    return bd.Pos(min(x0, x1), 0, 0) * k


def arm(centrum, riktning_grader, bredd, plattans_topp=DISTANS_OVERSIDA - 0.0, langd=22.0):
    """Bärarens arm: lodrät kloss med 45 graders ramp upp mot en tunn platta (z -10,9 till -12,5) mot distansen."""
    cx, cy = centrum
    h_arm = abs(plattans_topp - 1.6 - SKARV_Z)
    prisma = bd.Pos(0, 0, SKARV_Z) * bd.Box(langd, bredd, h_arm, align=(bd.Align.MIN, bd.Align.CENTER, bd.Align.MAX))
    pad = bd.Pos(0, 0, SKARV_Z) * bd.Cylinder(bredd / 2, h_arm, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
    k = bd.Pos(cx, cy, 0) * (bd.Rot(Z=riktning_grader) * (prisma + pad))
    # tomrummet under plattan: 45 graders kon
    r_in = math.hypot(cx, cy) + DISTANS_D / 2 + 0.15       # ramp börjar utanför distansens kant
    hojd = SKARV_Z - plattans_topp
    void = bd.Pos(0, 0, (plattans_topp + SKARV_Z) / 2) * bd.Cone(r_in, r_in + hojd, hojd)
    k -= void
    return k


def bakskal_v():
    ut = _klot(R_UT) & _box_z(-60, SKARV_Z)
    kav = _klot(R_IN) & _box_z(-60, SKARV_Z + 0.5)
    skal = ut - kav

    plus = []
    # --- bärarens armar. Inga skruvar i kortet: alla tre plattorna ligger SKUM_T djupare för skumtejp, och
    # kortet kläms mellan ringens läpp och tejpen när ringen skruvas fast
    plus.append(arm(DISTANSER["ovre"], 170.0, 4.8, plattans_topp=DISTANS_OVERSIDA - SKUM_T))
    plus.append(arm(DISTANSER["vanster"], 0.0, 3.5, plattans_topp=DISTANS_OVERSIDA - SKUM_T))
    plus.append(arm(DISTANSER["hoger"], 180.0, 4.8, plattans_topp=DISTANS_OVERSIDA - SKUM_T))

    # --- servots fästen: två plattor från vänster vägg med 45 graders underkant, tryck mot flänsarnas ovansida
    x_fl_top = SERVO_X0 + SV_BOTTEN_FLANS + SV_FLANS_T       # 9,7
    y_mitt = (SV_AXEL_FRAN_KORTSIDA - (SV_L - SV_AXEL_FRAN_KORTSIDA)) / 2   # -5,05
    y_hal = (y_mitt + SV_SKRUV_CC / 2, y_mitt - SV_SKRUV_CC / 2)           # 8,45 och -18,55
    y_hus_ovre = SV_AXEL_FRAN_KORTSIDA + SV_SPEL                           # 6,6
    y_hus_nedre = -(SV_L - SV_AXEL_FRAN_KORTSIDA) - SV_SPEL                # -16,7
    z_topp = CY - 2.7
    ramp_x = 19.0
    def fastet(y0, y1):
        pts = [(x_fl_top, SKARV_Z - (ramp_x - x_fl_top)), (x_fl_top, z_topp), (31, z_topp), (31, SKARV_Z),
               (ramp_x, SKARV_Z)]
        return _prisma_xz(pts, y0, y1)
    # övre fästet: smalt vid huset (x < 16,5), sedan 0,6 mm tunnare mot axeln (axeln Ø 13,4 vid x > 18)
    fram = bd.Pos(13.0, 0, 0) * bd.Box(7.0, 80, 80)          # x 9,5 till 16,5: huset sitter bredvid fästet
    bak = bd.Pos(16.5 + 20, 0, 0) * bd.Box(40, 80, 80)       # därefter 0,6 mm tunnare mot axeln
    plus.append(fastet(y_hus_ovre, 11.2) & fram)
    plus.append(fastet(AXEL_R + 0.5, 11.2) & bak)
    plus.append(fastet(y_hus_nedre - 5.5, y_hus_nedre))

    # --- lagret (+x, vår "vänstra sida") och tapphålets klack (-x)
    plus.append(_tarar(LAGER_HAL_R + VAGG_LAGER, LAGER_INNER_X, 33.0))
    plus.append(_tarar(TAPPHAL / 2 + 3.3, -33.0, TAPP_INNER_X))

    # --- plattor för ringens skruvar: väggen förtjockas inåt runt skruven. Står på bädden vid skarven
    for a in SKRUV_VINKLAR:
        plus.append(bd.Rot(Z=a) * box_xyz(PLATTA_INRE_R, R_UT + 1, -PLATTA_BREDD / 2, PLATTA_BREDD / 2,
                                          PLATTA_SLUT_Z, SKARV_Z))

    # --- krage runt nackhålet (hålls av 45 graders kon)
    # kragen bär kanten: 45 graders kon som vidgas bakåt. Kantens undersida (z -45,9) går ut till klotets
    # insida (r 13,05 där), så att den sitter i väggen redan i första lagret. Förut var den r 10 till 11,2
    # och började som en ö i luften (slicern varnade, 2026-12-12). Nu är undersidan en plan ring, 3 mm bred
    r_kant = r_klot(KRAGE_BAK_Z, R_IN) + 0.25
    plus.append(bd.Pos(0, 0, KRAGE_BAK_Z - 2.0) * bd.Cone(r_kant + 4.0, r_kant, 4.0))

    for p in plus:
        skal += p & ut

    # ---------------- hål ----------------
    skal -= xcyl(0, CY, LAGER_HAL_R, 22.0, 34.0)
    skal -= xcyl(0, CY, TAPPHAL / 2, -34.0, -22.0)
    for yh, riktning in zip(y_hal, (1.0, -1.0)):   # servots egna skruvar, Ø 1,7, 5,4 mm in i fästets ändyta
        yh += 0.25 * riktning    # 0,25 mm bort från huset: väggen mot huset blir 1,25 mm (flänshålet Ø 2,5 har 0,25 mm slack)
        skal -= xcyl(yh, CY, SERVOSKRUV / 2, x_fl_top, x_fl_top + 5.4)
    for a in SKRUV_VINKLAR:               # ringens skruv från sidan: fritt hål och rund försänkning med plan botten
        skal -= bd.Rot(Z=a) * xcyl(0, SIDSKRUV_Z, M2_FRI / 2, PLATTA_INRE_R - 1.0, FORS_BOTTEN_R + 0.01)
        skal -= bd.Rot(Z=a) * xcyl(0, SIDSKRUV_Z, FORS_D / 2, FORS_BOTTEN_R, R_UT + 3.0)
    # nackhålet: kanten Ø 20 sitter på insidan (z -47,1 till -45,9), sätet Ø 21,52 öppnar bakåt och gallret trycks in utifrån
    skal -= zcyl(0, 0, NACKE_D / 2, KANT_TOPP_Z - 0.1, KRAGE_BAK_Z + 3.0)
    skal -= zcyl(0, 0, GALLER_D / 2 + PRESS_SPEL, -55.0, KANT_TOPP_Z)
    skal -= box_xyz(-SKARA_B / 2, SKARA_B / 2, -(GALLER_D / 2 + PRESS_SPEL + SKARA_DJUP), -5.0, -55.0, KANT_TOPP_Z)   # bänd-skåra nedtill
    skal -= bd.Pos(MIC_X, -30, MIC_Z) * bd.Rot(X=90) * bd.Cylinder(1.0, 20)        # mikrofonhål Ø 2
    skal.label = "huvud_bakskal"
    skal.color = "#D3D8D2"
    return skal


def bakskal_print():
    return bakskal_v().moved(bd.Pos(0, 0, SKARV_Z) * bd.Rot(X=180))


# ---------------------------------------------------------------------------
# Kortet, servot och bygelkablarna, bara för kontroll och bild
# ---------------------------------------------------------------------------
J9_KABEL = ((-17.02, -11.52), (-6.10, 6.33), (-23.0, -12.95))   # bygelkablarna rakt bakåt från J9


def box_xyz(x0, x1, y0, y1, z0, z1):
    return bd.Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * bd.Box(x1 - x0, y1 - y0, z1 - z0)


def servo_v(spel=0.0):
    """MG90S som lådor: hus, flänsar, axel, horn. Med spel > 0 blir lådorna större åt alla håll."""
    x0 = SERVO_X0
    y_top = SV_AXEL_FRAN_KORTSIDA
    y_bot = -(SV_L - SV_AXEL_FRAN_KORTSIDA)
    z0, z1 = SV_FRAMSIDA_Z - SV_B, SV_FRAMSIDA_Z
    hus = box_xyz(x0 - spel, x0 + SV_H + spel, y_bot - spel, y_top + spel, z0 - spel, z1 + spel)
    ym = (y_top + y_bot) / 2
    fl = box_xyz(x0 + SV_BOTTEN_FLANS - spel, x0 + SV_BOTTEN_FLANS + SV_FLANS_T + spel,
                 ym - SV_FLANS_L / 2 - spel, ym + SV_FLANS_L / 2 + spel, z0 - spel, z1 + spel)
    axel_ = xcyl(0, CY, 2.5 + spel, x0 + SV_H - 0.1, x0 + SV_AXELTOPP)
    nav = xcyl(0, CY, HORN_NAV_D / 2 + spel, HORN_X, x0 + SV_AXELTOPP)
    arm_ = box_xyz(HORN_X, HORN_X + 1.5, -HORN_KAP - spel, 0, CY - 3 - spel, CY + 3 + spel)
    s = hus + fl + axel_ + nav + arm_
    s.label = "servo"
    s.color = "#3B6EA5"
    return s


def kort_tradet():
    return step.read(str(STEP_KORT))


def kabel_v():
    k = box_xyz(*J9_KABEL[0], *J9_KABEL[1], *J9_KABEL[2])
    k.label = "j9_kablar"
    k.color = "#E6423A"
    return k


@model
def huvud():
    """Hela huvudet i v-ramen, med kortet och servot. Axeln är ritad där hornet sitter."""
    delar = [frontring_v(), bakskal_v(), axel_v(), galler_v(), servo_v()]
    kort = list(leaves(kort_tradet()))
    for k in kort:
        k.color = "#2F7D4F"
    delar += [bd.Compound(children=kort, label="kort")]
    return bd.Compound(children=delar, label="huvud")


# ---------------------------------------------------------------------------
@model
def huvud_frontring():
    return frontring_print()


@model
def huvud_bakskal():
    return bakskal_print()


@model
def huvud_axel():
    return axel_print()


@model
def huvud_nackgaller():
    return galler_print()


if __name__ == "__main__":
    huvud()
    huvud_frontring()
    huvud_bakskal()
    huvud_axel()
    huvud_nackgaller()
