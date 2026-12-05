# Uppgifterna i hemligt.ini: Wi-Fi, kortets namn på nätet och lösenordet för
# uppdatering via nätet.
#
# PlatformIO kör skriptet före varje bygge (extra_scripts i platformio.ini).
# Det läser hemligt.ini i projektmappen, om filen finns, och gör två saker:
#
# 1. Skriver uppgifterna som C-strängar i
#    .pio/build/<miljö>/hemligt/hemligt-uppgifter.h, som src/nat.cpp tar med.
#    Uppgifterna står alltså aldrig på kompilatorns kommandorad, och tecken som
#    citattecken, dollar och procent i ett lösenord går bra.
# 2. Ger PlatformIO adressen och lösenordet när miljön laddar upp via nätet
#    (upload_protocol = espota).
#
# Finns inte filen byggs programmet ändå, med Wi-Fi avstängt.
#
# PlatformIO läser inte hemligt.ini själv. Filen har formen nyckel = värde,
# en per rad. Allt efter första likhetstecknet är värdet, utom mellanslag först
# och sist. Rader som börjar med ; eller # är kommentarer.
#
# För hand, utan PlatformIO, kontrollerar skriptet filen utan att visa värdena:
#
#   python3 verktyg/hemligt.py            (läser hemligt.ini i mappen du står i)
#   python3 verktyg/hemligt.py annan.ini
#
# Skriptets hem är firmware/lo sedan 2026-12-05. Den här filen är en kopia
# därifrån med samma kod. Ändra i firmware/lo och kopiera hit.

import os
import re
import sys

NYCKLAR = ("wifi_namn", "wifi_losenord", "kortets_namn", "kortets_adress", "ota_losenord")
HUVUDETS_NAMN = "hemligt-uppgifter.h"


class Fel(Exception):
    """Något i hemligt.ini är fel. Texten får aldrig innehålla ett värde ur filen."""


def las(text):
    """Tolkar filens text. Svarar en dict med alla nycklar, tomma om de saknas."""
    varden = {}
    for nr, rad in enumerate(text.splitlines(), 1):
        rad = rad.strip()
        if not rad or rad[0] in ";#":
            continue
        if rad.startswith("[") and rad.endswith("]"):
            continue
        if "=" not in rad:
            raise Fel("rad %d: väntade nyckel = värde" % nr)
        nyckel, varde = rad.split("=", 1)
        nyckel = nyckel.strip().lower()
        if nyckel not in NYCKLAR:
            raise Fel("rad %d: okänd nyckel. De som finns är: %s" % (nr, ", ".join(NYCKLAR)))
        if nyckel in varden:
            raise Fel("rad %d: %s står två gånger" % (nr, nyckel))
        varden[nyckel] = varde.strip()
    for nyckel in NYCKLAR:
        varden.setdefault(nyckel, "")
    return varden


def kontrollera(v):
    """Kastar Fel om något värde inte går att använda."""
    for nyckel in NYCKLAR:
        if any(ord(c) < 32 or ord(c) == 127 for c in v[nyckel]):
            raise Fel("%s innehåller ett styrtecken" % nyckel)
    if len(v["wifi_namn"].encode("utf-8")) > 32:
        raise Fel("wifi_namn är längre än 32 byte")
    langd = len(v["wifi_losenord"].encode("utf-8"))
    if 0 < langd < 8:
        raise Fel("wifi_losenord är kortare än 8 tecken")
    if langd > 64:
        raise Fel("wifi_losenord är längre än 64 tecken")
    if v["kortets_namn"] and not re.match(r"^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$", v["kortets_namn"]):
        raise Fel("kortets_namn får bara ha små bokstäver a till z, siffror och bindestreck, högst 32 tecken")
    if v["kortets_adress"] and not re.match(r"^[A-Za-z0-9.:-]{1,64}$", v["kortets_adress"]):
        raise Fel("kortets_adress ska vara en adress med siffror och punkter, eller ett namn")
    if v["ota_losenord"] and not re.match(r"^[A-Za-z0-9]{8,64}$", v["ota_losenord"]):
        raise Fel("ota_losenord ska vara 8 till 64 tecken, bara bokstäverna a till z och siffror")


def c_strang(text):
    """Texten som en C-sträng med citattecken. Allt utom vanliga tecken skrivs som oktala koder."""
    ut = ['"']
    for byte in text.encode("utf-8"):
        tecken = chr(byte)
        if 32 <= byte < 127 and tecken not in '"\\?':
            ut.append(tecken)
        else:
            ut.append("\\%03o" % byte)
    ut.append('"')
    return "".join(ut)


def huvud(v, finns):
    """Innehållet i hemligt-uppgifter.h."""
    rader = [
        "// Skapad av verktyg/hemligt.py ur hemligt.ini. Ändra inte här.",
        "// Filen ligger under .pio och checkas aldrig in.",
        "#pragma once",
        "#define HEMLIGT_FINNS %d" % (1 if finns else 0),
        "#define HEMLIGT_WIFI_NAMN %s" % c_strang(v["wifi_namn"]),
        "#define HEMLIGT_WIFI_LOSENORD %s" % c_strang(v["wifi_losenord"]),
        "#define HEMLIGT_KORTETS_NAMN %s" % c_strang(v["kortets_namn"]),
        "#define HEMLIGT_OTA_LOSENORD %s" % c_strang(v["ota_losenord"]),
    ]
    return "\n".join(rader) + "\n"


def adress(v):
    """Det som pekar ut kortet vid uppladdning: adressen, annars namnet med .local."""
    if v["kortets_adress"]:
        return v["kortets_adress"]
    if v["kortets_namn"]:
        return v["kortets_namn"] + ".local"
    return ""


def las_fil(sokvag):
    """Svarar (värden, finns). Saknas filen är alla värden tomma."""
    if not os.path.isfile(sokvag):
        return las(""), False
    with open(sokvag, encoding="utf-8-sig") as f:
        v = las(f.read())
    kontrollera(v)
    return v, True


def skriv_om_andrad(sokvag, text):
    """Skriver filen bara om innehållet har ändrats, så att inget byggs om i onödan."""
    if os.path.isfile(sokvag):
        with open(sokvag, encoding="utf-8") as f:
            if f.read() == text:
                return False
    os.makedirs(os.path.dirname(sokvag), exist_ok=True)
    with open(sokvag, "w", encoding="utf-8") as f:
        f.write(text)
    return True


def for_platformio(env):
    try:
        from SCons.Script import COMMAND_LINE_TARGETS
    except ImportError:
        COMMAND_LINE_TARGETS = []

    fil = os.path.join(env.subst("$PROJECT_DIR"), "hemligt.ini")
    try:
        v, finns = las_fil(fil)
    except Fel as fel:
        sys.stderr.write("\nFEL i hemligt.ini: %s\n\n" % fel)
        env.Exit(1)
        return

    mapp = os.path.join(env.subst("$BUILD_DIR"), "hemligt")
    skriv_om_andrad(os.path.join(mapp, HUVUDETS_NAMN), huvud(v, finns))
    env.Append(CPPPATH=[mapp])

    if not finns:
        print("hemligt.ini finns inte. Programmet byggs med Wi-Fi avstängt.")
    elif not v["wifi_namn"]:
        print("hemligt.ini: wifi_namn är tomt. Programmet byggs med Wi-Fi avstängt.")
    else:
        print("hemligt.ini: Wi-Fi-uppgifterna är med i bygget.")

    if env.subst("$UPLOAD_PROTOCOL") != "espota":
        return
    # Uppladdning via nätet. En adress given på kommandoraden (--upload-port) går före filen.
    mal = env.subst("$UPLOAD_PORT") or adress(v)
    if mal and v["ota_losenord"]:
        env.Replace(UPLOAD_PORT=mal)
        env.Append(UPLOAD_FLAGS=["--auth=" + v["ota_losenord"]])
    elif "upload" in COMMAND_LINE_TARGETS:
        sys.stderr.write(
            "\nFEL: uppladdning via nätet behöver kortets_namn eller kortets_adress, "
            "och ota_losenord, i hemligt.ini.\n\n"
        )
        env.Exit(1)


def for_hand(argument):
    fil = argument[0] if argument else "hemligt.ini"
    if not os.path.isfile(fil):
        print("%s finns inte. Programmet byggs då med Wi-Fi avstängt." % fil)
        return 1
    try:
        v, _ = las_fil(fil)
    except Fel as fel:
        print("FEL i %s: %s" % (fil, fel))
        return 1
    for nyckel in NYCKLAR:
        print("%-15s %s" % (nyckel, "ifyllt" if v[nyckel] else "tomt"))
    if not v["wifi_namn"]:
        print("wifi_namn är tomt: Wi-Fi står av.")
    if not v["ota_losenord"]:
        print("ota_losenord är tomt: uppdatering via nätet står av.")
    if not adress(v):
        print("kortets_namn och kortets_adress är tomma: uppladdning via nätet vet inte vart den ska.")
    print("Filen går att läsa. Värdena visas inte.")
    return 0


try:
    Import("env")  # noqa: F821. Finns bara när PlatformIO kör skriptet
except NameError:
    env = None

if env is not None:
    for_platformio(env)
elif __name__ == "__main__":
    sys.exit(for_hand(sys.argv[1:]))
