# Prov av verktyg/hemligt.py på datorn.
#
# Del 1: filen tolkas och kontrolleras, och felen visar aldrig ett värde.
# Del 2: C-strängarna i hemligt-uppgifter.h. Ett litet C++-program byggs med
#        huvudet och skriver tillbaka värdena byte för byte.
# Del 3: skriptet som PlatformIO kör, med en låtsad byggmiljö: utan fil, med
#        fil, och uppladdning via nätet.
#
# Alla uppgifter här är påhittade. Filerna skrivs i en tillfällig mapp utanför
# repot, som tas bort efteråt.
#
# Kör: python3 hemligt-prov.py <kompilator>   (make gör det)

import importlib.util
import io
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import types
from contextlib import redirect_stdout, redirect_stderr

sys.dont_write_bytecode = True   # ingen __pycache__ i verktyg/

HAR = os.path.dirname(os.path.abspath(__file__))
SKRIPT = os.path.join(HAR, "..", "verktyg", "hemligt.py")
MALL = os.path.join(HAR, "..", "hemligt-mall.ini")

fel = 0
kontroller = 0


def kolla(villkor, text):
    global fel, kontroller
    kontroller += 1
    if not villkor:
        fel += 1
        print("  FEL: " + text)


def rubrik(text, fore):
    print("  %-4s %s" % ("ok" if fel == fore else "FEL", text))


def ladda():
    spec = importlib.util.spec_from_file_location("hemligt", SKRIPT)
    modul = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(modul)
    return modul


h = ladda()

# Påhittade värden med tecken som är svåra i C och i skal.
WIFI = 'Nät "hemma" \\ ?? 100%'
LOSEN = "låtsas$lösen'ord?!"
OTA = "Prov1234abcd"


def text(**v):
    return "".join("%s = %s\n" % (k, v[k]) for k in v)


def del1():
    print("Del 1: filen tolkas och kontrolleras")
    fore = fel
    with open(MALL, encoding="utf-8-sig") as f:
        v = h.las(f.read())
    kolla(all(v[k] == "" for k in h.NYCKLAR), "mallen ska bara ha tomma värden")
    h.kontrollera(v)
    rubrik("mallen går att läsa, alla %d nycklar finns och är tomma" % len(h.NYCKLAR), fore)

    fore = fel
    v = h.las("; kommentar\n# också kommentar\n[skydd]\n\n  WIFI_NAMN  =  %s  \nwifi_losenord=%s\n"
              "ota_losenord = %s\nkortets_namn = lo-prov\n" % (WIFI, LOSEN, OTA))
    kolla(v["wifi_namn"] == WIFI, "wifi_namn ska vara läst utan mellanslag runt")
    kolla(v["wifi_losenord"] == LOSEN, "wifi_losenord")
    kolla(v["ota_losenord"] == OTA and v["kortets_namn"] == "lo-prov", "ota_losenord och kortets_namn")
    kolla(v["kortets_adress"] == "", "en nyckel som saknas ska bli tom")
    kolla(h.las("wifi_losenord = a=b=c\n")["wifi_losenord"] == "a=b=c", "allt efter första likhetstecknet är värdet")
    h.kontrollera(v)
    rubrik("kommentarer, avsnitt, stora bokstäver i nyckeln och likhetstecken i värdet", fore)

    fore = fel
    fall = [
        ("okänd nyckel", "wifi_namm = %s\n" % WIFI, WIFI),
        ("två gånger", "ota_losenord = %s\nota_losenord = %s\n" % (OTA, OTA), OTA),
        ("utan likhetstecken", "%s\n" % LOSEN, LOSEN),
        ("för kort lösenord", text(wifi_losenord="kort7ab"), "kort7ab"),
        ("för långt lösenord", text(wifi_losenord="x" * 65), "x" * 65),
        ("för långt nätnamn", text(wifi_namn="n" * 33), "n" * 33),
        ("ota med skiljetecken", text(ota_losenord="Prov1234$"), "Prov1234$"),
        ("ota för kort", text(ota_losenord="Prov123"), "Prov123"),
        ("namn med stor bokstav", text(kortets_namn="Lo-prov"), "Lo-prov"),
        ("namn som slutar med bindestreck", text(kortets_namn="lo-"), "lo-"),
        ("adress med mellanslag i", "kortets_adress = 192.0. 2.9\n", "192.0. 2.9"),
        ("styrtecken", "wifi_namn = a\tb\n", "a\tb"),
    ]
    for namn, inne, hemligt in fall:
        try:
            h.kontrollera(h.las(inne))
            kolla(False, "%s ska ge fel" % namn)
        except h.Fel as e:
            kolla(hemligt not in str(e), "%s: felet visar värdet" % namn)
    rubrik("%d sorters fel upptäcks, och inget fel visar värdet" % len(fall), fore)

    fore = fel
    kolla(h.adress(h.las(text(kortets_namn="lo-prov"))) == "lo-prov.local", "namnet ska få .local")
    kolla(h.adress(h.las(text(kortets_namn="lo-prov", kortets_adress="192.0.2.9"))) == "192.0.2.9",
          "adressen ska gå före namnet")
    kolla(h.adress(h.las("")) == "", "utan namn och adress ingen adress")
    rubrik("adressen vid uppladdning: adressen före namn.local", fore)


def del2(cxx, mapp):
    print("Del 2: C-strängarna i hemligt-uppgifter.h")
    fore = fel
    varden = {"wifi_namn": WIFI, "wifi_losenord": LOSEN, "kortets_namn": "lo-prov",
              "kortets_adress": "", "ota_losenord": OTA}
    huvud = h.huvud(varden, True)
    for rad in huvud.splitlines():
        if rad.startswith("#define HEMLIGT_") and '"' in rad:
            strangen = rad.split(" ", 2)[2]
            kolla(all(32 <= ord(c) < 127 for c in strangen), "C-strängen ska bara ha vanliga tecken: " + rad[:30])
            kolla("??" not in strangen, "två frågetecken i rad kan bli en trigraf")
    with open(os.path.join(mapp, "hemligt-uppgifter.h"), "w", encoding="utf-8") as f:
        f.write(huvud)
    with open(os.path.join(mapp, "las.cpp"), "w", encoding="utf-8") as f:
        f.write('#include <stdio.h>\n#include "hemligt-uppgifter.h"\n'
                'static void skriv(const char *s) { for (; *s; ++s) printf("%02x", (unsigned char)*s); printf("\\n"); }\n'
                'int main() { printf("%d\\n", HEMLIGT_FINNS); skriv(HEMLIGT_WIFI_NAMN); skriv(HEMLIGT_WIFI_LOSENORD);\n'
                ' skriv(HEMLIGT_KORTETS_NAMN); skriv(HEMLIGT_OTA_LOSENORD); return 0; }\n')
    program = os.path.join(mapp, "las")
    subprocess.run(shlex.split(cxx) + ["-std=c++17", "-Wall", "-Wextra", "-Wtrigraphs", "-Werror",
                                       os.path.join(mapp, "las.cpp"), "-o", program], check=True)
    ut = subprocess.run([program], check=True, capture_output=True, text=True).stdout.split("\n")
    kolla(ut[0] == "1", "HEMLIGT_FINNS ska vara 1")
    for i, nyckel in enumerate(["wifi_namn", "wifi_losenord", "kortets_namn", "ota_losenord"]):
        kolla(bytes.fromhex(ut[i + 1]).decode("utf-8") == varden[nyckel], "%s kom inte tillbaka lika" % nyckel)
    kolla("HEMLIGT_FINNS 0" in h.huvud(h.las(""), False), "utan fil ska HEMLIGT_FINNS vara 0")
    rubrik("citattecken, bakstreck, frågetecken, procent, dollar och å ä ö kommer tillbaka lika ur C++", fore)


class Miljo:
    """Det lilla av PlatformIO:s byggmiljö som skriptet använder."""

    def __init__(self, projekt, bygg, protokoll="", port=""):
        self.v = {"PROJECT_DIR": projekt, "BUILD_DIR": bygg, "UPLOAD_PROTOCOL": protokoll, "UPLOAD_PORT": port}
        self.cpppath = []
        self.flaggor = []
        self.avslut = None

    def subst(self, s):
        return self.v.get(s.lstrip("$"), "")

    def Append(self, CPPPATH=None, UPLOAD_FLAGS=None):
        self.cpppath += CPPPATH or []
        self.flaggor += UPLOAD_FLAGS or []

    def Replace(self, UPLOAD_PORT=None):
        self.v["UPLOAD_PORT"] = UPLOAD_PORT

    def Exit(self, kod):
        self.avslut = kod


def kor(miljo, mal=()):
    scons = types.ModuleType("SCons")
    script = types.ModuleType("SCons.Script")
    script.COMMAND_LINE_TARGETS = list(mal)
    sys.modules["SCons"], sys.modules["SCons.Script"] = scons, script
    ut, err = io.StringIO(), io.StringIO()
    try:
        with redirect_stdout(ut), redirect_stderr(err):
            h.for_platformio(miljo)
    finally:
        del sys.modules["SCons"], sys.modules["SCons.Script"]
    return ut.getvalue() + err.getvalue()


def del3(mapp):
    print("Del 3: skriptet i PlatformIO, med en låtsad byggmiljö")
    projekt = os.path.join(mapp, "projekt")
    bygg = os.path.join(projekt, ".pio", "build", "ota")
    os.makedirs(bygg)
    huvudfil = os.path.join(bygg, "hemligt", "hemligt-uppgifter.h")

    fore = fel
    m = Miljo(projekt, bygg)
    logg = kor(m)
    with open(huvudfil, encoding="utf-8") as f:
        kolla("#define HEMLIGT_FINNS 0" in f.read(), "utan fil ska huvudet säga att den saknas")
    kolla(m.cpppath == [os.path.dirname(huvudfil)], "huvudets mapp ska läggas till i sökvägen")
    kolla("Wi-Fi avstängt" in logg and m.avslut is None, "loggen ska säga att Wi-Fi står av, och bygget gå vidare")
    m = Miljo(projekt, bygg, "espota")
    kor(m)
    kolla(m.flaggor == [] and m.avslut is None, "bygge via nätet utan fil ska gå, utan lösenord")
    m = Miljo(projekt, bygg, "espota")
    kor(m, ["upload"])
    kolla(m.avslut == 1, "uppladdning via nätet utan fil ska stoppas")
    rubrik("utan hemligt.ini: bygget går med Wi-Fi av, uppladdning via nätet stoppas", fore)

    fore = fel
    with open(os.path.join(projekt, "hemligt.ini"), "w", encoding="utf-8") as f:
        f.write(text(wifi_namn=WIFI, wifi_losenord=LOSEN, kortets_namn="lo-prov", ota_losenord=OTA))
    m = Miljo(projekt, bygg)
    logg = kor(m)
    with open(huvudfil, encoding="utf-8") as f:
        innehall = f.read()
    kolla("#define HEMLIGT_FINNS 1" in innehall, "med fil ska huvudet säga att den finns")
    kolla(m.flaggor == [] and m.v["UPLOAD_PORT"] == "", "flashning via USB ska inte få adress eller lösenord")
    kolla(all(s not in logg for s in (WIFI, LOSEN, OTA)), "loggen får inte visa värdena")
    tid = os.path.getmtime(huvudfil)
    os.utime(huvudfil, (tid - 100, tid - 100))
    kor(Miljo(projekt, bygg))
    kolla(os.path.getmtime(huvudfil) == tid - 100, "oförändrade uppgifter ska inte skriva om huvudet")
    m = Miljo(projekt, bygg, "espota")
    logg = kor(m, ["upload"])
    kolla(m.v["UPLOAD_PORT"] == "lo-prov.local", "uppladdning via nätet ska gå till namn.local")
    kolla(m.flaggor == ["--auth=" + OTA], "lösenordet ska ges till espota")
    kolla(OTA not in logg, "loggen får inte visa lösenordet")
    m = Miljo(projekt, bygg, "espota", "192.0.2.9")
    kor(m, ["upload"])
    kolla(m.v["UPLOAD_PORT"] == "192.0.2.9", "en adress på kommandoraden ska gå före filen")
    rubrik("med hemligt.ini: huvudet skrivs, adress och lösenord bara vid uppladdning via nätet", fore)

    fore = fel
    with open(os.path.join(projekt, "hemligt.ini"), "w", encoding="utf-8") as f:
        f.write(text(wifi_losenord="kort7ab"))
    m = Miljo(projekt, bygg)
    logg = kor(m)
    kolla(m.avslut == 1 and "kort7ab" not in logg, "en felaktig fil ska stoppa bygget utan att visa värdet")
    ut = io.StringIO()
    with redirect_stdout(ut):
        kod = h.for_hand([os.path.join(projekt, "saknas.ini")])
    kolla(kod == 1 and "Wi-Fi avstängt" in ut.getvalue(), "för hand: saknad fil")
    with open(os.path.join(projekt, "hemligt.ini"), "w", encoding="utf-8") as f:
        f.write(text(wifi_namn=WIFI, wifi_losenord=LOSEN, ota_losenord=OTA))
    ut = io.StringIO()
    with redirect_stdout(ut):
        kod = h.for_hand([os.path.join(projekt, "hemligt.ini")])
    kolla(kod == 0 and all(s not in ut.getvalue() for s in (WIFI, LOSEN, OTA)), "för hand: inga värden visas")
    kolla("vet inte vart" in ut.getvalue(), "för hand: saknat namn och adress ska nämnas")
    rubrik("felaktig fil stoppar bygget, kontrollen för hand visar aldrig värdena", fore)


def main():
    cxx = sys.argv[1] if len(sys.argv) > 1 else "g++"
    mapp = tempfile.mkdtemp(prefix="hemligt-prov-")
    try:
        del1()
        del2(cxx, mapp)
        del3(mapp)
    finally:
        shutil.rmtree(mapp)
    if fel:
        print("hemligt: %d fel av %d kontroller." % (fel, kontroller))
        return 1
    print("hemligt: alla prov godkända, %d kontroller." % kontroller)
    return 0


sys.exit(main())
