#!/usr/bin/env python3
# Skickar ett bud till Lo över Wi-Fi (B40). Lo reagerar med ansiktet.
#
#   python3 verktyg/bud.py fraga     någon väntar på dig. Lo ser på dig och väntar
#   python3 verktyg/bud.py svar      du har svarat. Lo slutar vänta
#   python3 verktyg/bud.py klart     något blev klart. Lo kisar nöjt
#   python3 verktyg/bud.py bra       något gick bra. Lo blir glad
#   python3 verktyg/bud.py illa      något gick fel. Lo blir ledsen
#   python3 verktyg/bud.py slack     släck Lo, till exempel under ett möte
#   python3 verktyg/bud.py tand      tänd Lo igen, om det var ett bud som släckte
#
# Flera ord i samma anrop skickas i den ordning de står, högst tre:
#   python3 verktyg/bud.py svar klart
#
# Vart budet går, i den här ordningen:
#   1. --till <adress>
#   2. miljövariabeln LO_ADRESS
#   3. hemligt.ini i mappen ovanför verktyg/: kortets_adress, annars
#      kortets_namn med .local efter
#
# Skriptet är gjort för att köras av andra program, till exempel som hook i
# ett AI-verktyg. Därför skriver det ingenting, tar högst två sekunder och
# slutar alltid med 0, också när Lo inte går att nå. Med --visa berättar det
# på stderr vad som hände. Adressen visas aldrig.
#
# Budet är ett UDP-datagram, "lo1 <ord> <nummer>", till port 4210. Det skickas
# två gånger med samma nummer, och Lo räknar det en gång (src/bud.h). Lo
# jämför bara med det senaste budet, så med flera ord skickas varje ord två
# gånger innan nästa. Orden, porten och formen ska stämma med src/bud.h:
# test/bud-prov.py provar det.
#
# Bara Pythons standardbibliotek.

import os
import random
import socket
import sys
import threading
import time

PORT = 4210
ORD = ("fraga", "svar", "klart", "bra", "illa", "slack", "tand")
TID = 2.0          # sekunder, längsta tiden för hela skriptet
MELLAN = 0.06      # sekunder mellan de två kopiorna, och mellan två ord
FLEST = 3          # så många ord i ett anrop som mest


def datagram(ordet, nummer):
    """Budet som byte. Samma form som bud::tolka väntar sig."""
    return ("lo1 %s %d" % (ordet, nummer)).encode("ascii")


def adress_ur_fil(sokvag):
    """kortets_adress, annars kortets_namn med .local. Tom sträng om inget finns."""
    try:
        with open(sokvag, encoding="utf-8") as f:
            text = f.read()
    except OSError:
        return ""
    varden = {}
    for rad in text.splitlines():
        rad = rad.strip()
        if not rad or rad[0] in ";#" or "=" not in rad:
            continue
        nyckel, varde = rad.split("=", 1)
        varden[nyckel.strip().lower()] = varde.strip()
    if varden.get("kortets_adress"):
        return varden["kortets_adress"]
    if varden.get("kortets_namn"):
        return varden["kortets_namn"] + ".local"
    return ""


def valj_adress(till, miljo, fil):
    """Den första som finns av --till, LO_ADRESS och hemligt.ini. Svarar adressen och varifrån."""
    if till:
        return till, "--till"
    if miljo.get("LO_ADRESS"):
        return miljo["LO_ADRESS"], "LO_ADRESS"
    a = adress_ur_fil(fil)
    if a:
        return a, "hemligt.ini"
    return "", ""


def skicka(adress, datagrammen, resultat):
    """Slår upp adressen och skickar varje datagram två gånger. Skriver utfallet i resultat."""
    try:
        # Bara IPv4: Lo lyssnar på ett IPv4-uttag (src/bud-kort.cpp).
        info = socket.getaddrinfo(adress, PORT, family=socket.AF_INET, type=socket.SOCK_DGRAM)
        familj, typ, proto, _, mal = info[0]
        with socket.socket(familj, typ, proto) as s:
            for i, data in enumerate(datagrammen):
                if i:
                    time.sleep(MELLAN)
                s.sendto(data, mal)
                time.sleep(MELLAN)
                s.sendto(data, mal)
        resultat.append("skickat")
    except OSError as e:
        resultat.append("gick inte: %s" % e.__class__.__name__)


def main(argv, miljo):
    visa = "--visa" in argv
    torr = "--torr" in argv
    till = ""
    orden = []
    hoppa = False
    for i, a in enumerate(argv):
        if hoppa:
            hoppa = False
            continue
        if a == "--till":
            till = argv[i + 1] if i + 1 < len(argv) else ""
            hoppa = True
        elif a in ("--visa", "--torr"):
            continue
        else:
            orden.append(a)

    def sag(text):
        if visa:
            sys.stderr.write(text + "\n")

    if not orden or len(orden) > FLEST or any(o not in ORD for o in orden):
        sag("Okänt bud. Ge ett till %d av: %s." % (FLEST, ", ".join(ORD)))
        return 0
    datagrammen = [datagram(o, random.randrange(65536)) for o in orden]
    ordet = " och ".join(orden)
    if torr:   # för provet: skriv datagrammen och skicka inget
        for data in datagrammen:
            sys.stdout.write(data.decode("ascii") + "\n")
        return 0

    fil = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "hemligt.ini")
    adress, varifran = valj_adress(till, miljo, fil)
    if not adress:
        sag("Ingen adress: ge --till, sätt LO_ADRESS, eller fyll i kortets_namn i hemligt.ini.")
        return 0

    # Uppslagningen av ett namn kan ta lång tid när Lo är avstängd. Den görs
    # i en egen tråd, och skriptet väntar högst TID sekunder.
    resultat = []
    trad = threading.Thread(target=skicka, args=(adress, datagrammen, resultat), daemon=True)
    trad.start()
    trad.join(TID)
    if resultat:
        sag("Budet %s: %s (adressen ur %s)." % (ordet, resultat[0], varifran))
    else:
        sag("Budet %s: Lo svarade inte på namnet inom %.0f sekunder (adressen ur %s)." % (ordet, TID, varifran))
    return 0


if __name__ == "__main__":
    kod = 0
    try:
        kod = main(sys.argv[1:], os.environ)
    except Exception:   # ett bud får aldrig störa programmet som skickar det
        kod = 0
    sys.stdout.flush()
    sys.stderr.flush()
    os._exit(kod)   # vänta inte på en uppslagning som hänger
