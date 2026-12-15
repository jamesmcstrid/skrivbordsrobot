#!/usr/bin/env python3
# Prov av verktyg/bud.py (B40).
#
# 1. Datagrammen som bud.py bygger tolkas av samma kod som på kortet
#    (build/bud-prov --tolka), så att orden och formen stämmer med src/bud.h.
# 2. Porten är densamma i bud.py och src/bud.h.
# 3. Adressen väljs i rätt ordning: --till, LO_ADRESS, hemligt.ini.
# 4. Ett bud till en mottagare på den här datorn kommer fram, två gånger med
#    samma nummer.
# 5. Skriptet skriver ingenting, slutar med 0 och tar högst några sekunder,
#    också med fel ord, utan adress och med ett namn som inte finns.
#
# Alla adresser och uppgifter här är påhittade. Filerna skrivs i en tillfällig
# mapp utanför repot.
#
# Körs av Makefile: python3 bud-prov.py build/bud-prov

import importlib.util
import os
import re
import socket
import subprocess
import sys
import tempfile
import time

HAR = os.path.dirname(os.path.abspath(__file__))
VERKTYG = os.path.join(HAR, "..", "verktyg", "bud.py")
BUD_H = os.path.join(HAR, "..", "src", "bud.h")
BUD_CPP = os.path.join(HAR, "..", "src", "bud.cpp")

fel = 0
kontroller = 0


def kolla(villkor, text):
    global fel, kontroller
    kontroller += 1
    if not villkor:
        fel += 1
        print("  FEL: " + text)


def ladda():
    spec = importlib.util.spec_from_file_location("bud_verktyg", VERKTYG)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def kor(argument, miljo=None, tid=10):
    """Kör bud.py som ett eget program. Svarar slutkod, stdout, stderr och tiden."""
    env = dict(os.environ)
    env.pop("LO_ADRESS", None)
    if miljo:
        env.update(miljo)
    t0 = time.time()
    p = subprocess.run([sys.executable, VERKTYG] + argument, capture_output=True, env=env, timeout=tid)
    return p.returncode, p.stdout.decode("utf-8"), p.stderr.decode("utf-8"), time.time() - t0


def main():
    tolk = os.path.abspath(sys.argv[1])  # hel sökväg, annars hittar Windows inte build/bud-prov
    bud = ladda()

    print("Del 1: datagrammen mot tolkningen på kortet")
    kod = open(BUD_CPP, encoding="utf-8").read()
    m = re.search(r'ORD\[ANTAL\] = \{([^}]*)\}', kod)
    ord_i_c = [o for o in re.findall(r'"([a-z]*)"', m.group(1)) if o]
    kolla(list(bud.ORD) == ord_i_c, "orden i bud.py (%s) är inte orden i bud.cpp (%s)" % (", ".join(bud.ORD), ", ".join(ord_i_c)))
    for ordet in bud.ORD:
        for nummer in (0, 7, 65535):
            d = bud.datagram(ordet, nummer)
            svar = subprocess.run([tolk, "--tolka"], input=d, capture_output=True).stdout.decode("ascii").strip()
            kolla(svar == "%s %d" % (ordet, nummer), "datagrammet %r tolkades som %r" % (d, svar))
        kod_, ut, err, _ = kor(["--torr", ordet])
        svar = subprocess.run([tolk, "--tolka"], input=ut.encode("ascii"), capture_output=True).stdout.decode("ascii").strip()
        kolla(kod_ == 0 and svar.split(" ")[0] == ordet and err == "", "bud.py --torr %s gav %r, tolkat som %r" % (ordet, ut, svar))

    print("Del 2: porten")
    m = re.search(r"constexpr uint16_t PORT = (\d+);", open(BUD_H, encoding="utf-8").read())
    kolla(m is not None and int(m.group(1)) == bud.PORT, "porten i bud.py är inte porten i bud.h")

    print("Del 3: adressen")
    with tempfile.TemporaryDirectory() as mapp:
        fil = os.path.join(mapp, "hemligt.ini")
        saknas = os.path.join(mapp, "finns-inte.ini")
        open(fil, "w", encoding="utf-8").write("; påhittat\nwifi_namn = natet\nkortets_namn = provkort\nkortets_adress =\nota_losenord = abc12345\n")
        kolla(bud.valj_adress("192.0.2.7", {"LO_ADRESS": "192.0.2.8"}, fil) == ("192.0.2.7", "--till"), "--till gick inte först")
        kolla(bud.valj_adress("", {"LO_ADRESS": "192.0.2.8"}, fil) == ("192.0.2.8", "LO_ADRESS"), "LO_ADRESS gick inte före filen")
        kolla(bud.valj_adress("", {}, fil) == ("provkort.local", "hemligt.ini"), "kortets_namn blev inte namnet med .local")
        open(fil, "w", encoding="utf-8").write("kortets_namn = provkort\nkortets_adress = 192.0.2.9\n")
        kolla(bud.valj_adress("", {}, fil) == ("192.0.2.9", "hemligt.ini"), "kortets_adress gick inte före kortets_namn")
        kolla(bud.valj_adress("", {}, saknas) == ("", ""), "utan fil fanns ändå en adress")
        open(fil, "w", encoding="utf-8").write("wifi_namn = natet\n")
        kolla(bud.valj_adress("", {}, fil) == ("", ""), "en fil utan namn och adress gav en adress")

    print("Del 4: ett bud till en mottagare på den här datorn")
    kom = []
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.bind(("127.0.0.1", bud.PORT))
        s.settimeout(3.0)
    except OSError:
        s = None
        print("  Port %d är upptagen på den här datorn: delen hoppas över." % bud.PORT)
    if s is not None:
        kod_, ut, err, tid = kor(["klart", "--till", "127.0.0.1"])
        try:
            kom.append(s.recvfrom(256)[0])
            kom.append(s.recvfrom(256)[0])
        except OSError:
            pass
        s.close()
        kolla(len(kom) == 2 and kom[0] == kom[1], "budet kom inte fram två gånger med samma innehåll: %r" % kom)
        if kom:
            svar = subprocess.run([tolk, "--tolka"], input=kom[0], capture_output=True).stdout.decode("ascii").strip()
            kolla(svar.split(" ")[0] == "klart" and len(svar.split(" ")) == 2, "det som kom fram tolkades som %r" % svar)
        kolla(kod_ == 0 and ut == "" and err == "", "bud.py skrev något eller slutade inte med 0: %d %r %r" % (kod_, ut, err))
        kolla(tid < 3.0, "bud.py tog %.1f s" % tid)

        # Två ord i ett anrop: varje ord två gånger innan nästa, så att Lo räknar vart och ett en gång.
        kom = []
        try:
            s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            s.bind(("127.0.0.1", bud.PORT))
            s.settimeout(3.0)
            kod_, ut, err, tid = kor(["svar", "klart", "--till", "127.0.0.1"])
            for _ in range(4):
                kom.append(s.recvfrom(256)[0])
        except OSError:
            pass
        s.close()
        tolkat = [subprocess.run([tolk, "--tolka"], input=d, capture_output=True).stdout.decode("ascii").strip() for d in kom]
        kolla(len(kom) == 4 and kom[0] == kom[1] and kom[2] == kom[3] and [x.split(" ")[0] for x in tolkat] == ["svar", "svar", "klart", "klart"],
              "två ord kom inte fram som svar, svar, klart, klart: %r" % tolkat)
        kolla(kod_ == 0 and ut == "" and err == "" and tid < 3.0, "två ord: bud.py skrev något, slutade inte med 0 eller tog %.1f s" % tid)

    print("Del 5: tyst, slutar med 0 och hänger inte")
    fall = [
        (["klart", "--till", "127.0.0.1"], "ett vanligt bud"),
        (["hej"], "ett okänt ord"),
        ([], "inget ord"),
        (["klart", "bra", "--till", "127.0.0.1"], "två ord"),
        (["klart", "bra", "illa", "svar"], "fyra ord"),
        (["klart", "hej"], "ett ord som finns och ett som inte finns"),
        (["klart", "--till"], "--till utan adress"),
        (["klart", "--till", "finns-inte.invalid"], "ett namn som inte finns"),
        (["klart", "--till", "256.1.1.1"], "en omöjlig adress"),
    ]
    for argument, namn in fall:
        kod_, ut, err, tid = kor(argument)
        kolla(kod_ == 0 and ut == "" and err == "", "%s: slutkod %d, stdout %r, stderr %r" % (namn, kod_, ut, err))
        kolla(tid < 4.0, "%s: tog %.1f s" % (namn, tid))
    kod_, ut, err, tid = kor(["hej", "--visa"])
    kolla(kod_ == 0 and ut == "" and "Okänt bud" in err, "--visa berättade inte om ett okänt ord")
    kod_, ut, err, tid = kor(["svar", "klart", "--torr"])
    rader = ut.strip().split("\n")
    kolla(kod_ == 0 and len(rader) == 2 and rader[0].startswith("lo1 svar ") and rader[1].startswith("lo1 klart "), "--torr med två ord gav %r" % ut)
    kod_, ut, err, tid = kor(["klart", "hej", "--torr"])
    kolla(kod_ == 0 and ut == "", "ett okänt ord bland flera skickade ändå något: %r" % ut)
    kod_, ut, err, tid = kor(["klart", "--visa", "--till", "192.0.2.77"])
    kolla(kod_ == 0 and ut == "" and "192.0.2.77" not in err and "klart" in err, "--visa visade adressen eller sa inget: %r" % err)

    if fel == 0:
        print("\nbud.py: alla prov godkända, %d kontroller." % kontroller)
    else:
        print("\nbud.py: %d FEL av %d kontroller." % (fel, kontroller))
    return 0 if fel == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
