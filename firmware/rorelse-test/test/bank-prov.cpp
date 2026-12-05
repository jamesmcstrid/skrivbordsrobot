// Prov på datorn: bänkprogrammets kommandon (modulen bank), utan kort.
//
// Det som provas:
//   1. Varje kommando i hjälpen gör det det ska, och loggen skriver vinkel och puls.
//   2. Uttrycken, reaktionerna och blickens förlopp går igenom och tar slut.
//   3. Vält stoppar pulsen direkt, och mätt läge ger första pulsen där servot står.
//   4. Slumpad text i hundratusentals rader: pulsen hamnar aldrig utanför
//      mjukvarugränsen, och bank::puls() är alltid den valda axelns puls.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "bank.h"
#include "rorelse.h"
#include "servo.h"

using servo::Tal;

namespace {

int fel = 0;
std::vector<std::string> logg;
bool tyst = false;

void skriv(const char *rad) {
  logg.push_back(rad);
  if (!tyst && getenv("BANK_LOGG") != nullptr) printf("    | %s\n", rad);
}

void kolla(bool ok, const char *text) {
  printf("%s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}

int hittar(const char *bit, size_t fran = 0) {
  int n = 0;
  for (size_t i = fran; i < logg.size(); ++i)
    if (logg[i].find(bit) != std::string::npos) ++n;
  return n;
}

void sek(double s) {
  int n = (int)(s / 0.02 + 0.5);
  for (int i = 0; i < n; ++i) bank::steg((Tal)0.02);
}

unsigned int fro = 20261205u;
double slump() {   // mulberry32
  fro += 0x6D2B79F5u;
  unsigned int t = (fro ^ (fro >> 15)) * (1u | fro);
  t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}

// Hur långt utanför mjukvarugränsen pulsen ligger, i steg. 0 är inom eller ingen puls.
int utanfor() {
  int a = bank::vald(), p = bank::puls();
  if (p != servo::lage(a).steg) return 100000;
  if (p == 0) return 0;
  Tal mitt, skala;
  int rikt;
  servo::kalibrering(a, &mitt, &skala, &rikt);
  double x = (double)mitt + rikt * (double)skala * (double)servo::K.mjukMin[a];
  double y = (double)mitt + rikt * (double)skala * (double)servo::K.mjukMax[a];
  double lag = x < y ? x : y, hog = x < y ? y : x;
  int sl = (int)std::ceil(lag * 16384 / 20000 - 1e-3), sh = (int)std::floor(hog * 16384 / 20000 + 1e-3);
  return p < sl ? sl - p : p > sh ? p - sh : 0;
}

}  // namespace

int main() {
  char text[240];
  printf("Bänkprogrammet (modulen bank).\n");

  bank::start(skriv);
  kolla(hittar("Rörelsetest på bänken") == 1 && bank::puls() == 0 && bank::vald() == servo::VRID,
        "Start: hjälpen skrivs, vridningen är vald och servot har ingen puls.");

  // 1. Gå till en vinkel. Loggen skriver vinkel och puls var 0,1 s.
  size_t fore = logg.size();
  bank::rad("30");
  sek(2.5);
  int rader = hittar("puls ", fore);
  kolla(hittar("Puls på.", fore) == 1 && hittar("Framme.", fore) == 1 && hittar("Släppt.", fore) == 1 && rader >= 10,
        "30: puls på, rörelsen loggas, framme, släppt efter 0,3 s.");
  snprintf(text, sizeof(text), "Loggraden: \"%s\"", logg[fore + 3].c_str());
  kolla(logg[fore + 3].find("vrid") != std::string::npos && logg[fore + 3].find(" us") != std::string::npos, text);

  fore = logg.size();
  bank::rad("g 0 10");
  sek(4);
  kolla(std::fabs((double)servo::lage(servo::VRID).vinkel) < 1e-6 && hittar("Framme.", fore) == 1,
        "g 0 10: tillbaka till 0 med 10 grader per sekund.");
  bank::rad("g 5 3");
  kolla(hittar("för långsamt") == 1, "g 5 3: under 10 grader per sekund görs inte, och loggen säger det.");
  bank::rad("90");
  kolla(hittar("begränsat") == 1 && servo::lage(servo::VRID).mal == servo::K.mjukMax[servo::VRID],
        "90: begränsas till mjukvarugränsen 45, och loggen säger det.");
  sek(3);

  // Lutningen.
  bank::rad("L");
  kolla(bank::vald() == servo::LUT && hittar("Servot spelar lut") == 1, "L: servot spelar lutningen.");
  bank::rad("m 3");
  int vantat = servo::stegFor(servo::LUT, 3);
  bank::rad("t");
  bank::steg((Tal)0.02);
  kolla(bank::puls() == vantat, "m 3 och t: första pulsen ligger på 3 grader, där servot står.");
  sek(3);
  kolla(bank::puls() == vantat && servo::lage(servo::LUT).hall, "t: pulsen ligger kvar efter 3 s.");
  bank::rad("s");
  sek(1);
  kolla(bank::puls() == 0, "s: pulsen tas bort.");

  // Vält.
  bank::rad("15");
  sek(0.2);
  bank::rad("n");
  bank::steg((Tal)0.02);
  bool stopp = bank::puls() == 0;
  bank::rad("10");
  bool nekat = hittar("stoppat") == 1;
  bank::rad("n");
  kolla(stopp && nekat && !servo::stoppad(), "n: pulsen bort direkt, kommandon nekas, n igen och Lo står.");

  // Släpp i vila av, lägsta fart, kalibrering.
  bank::rad("a");
  bank::rad("12");
  sek(3);
  bool kvar = bank::puls() != 0;
  bank::rad("a");
  bank::rad("s");
  sek(1);
  kolla(kvar && bank::puls() == 0, "a: med släpp i vila av ligger pulsen kvar tills s.");
  bank::rad("f 4");
  kolla(std::fabs((double)servo::minFart() - 4) < 1e-6, "f 4: lägsta farten är 4.");
  bank::rad("f 10");
  bank::rad("k 1500 10 -1");
  Tal mitt, skala;
  int rikt;
  servo::kalibrering(servo::LUT, &mitt, &skala, &rikt);
  bank::rad("k 300 10 1");
  kolla(mitt == 1500 && rikt == -1 && hittar("Nekat") == 1, "k: en rimlig kalibrering tas emot, en orimlig nekas.");
  bank::rad("k 1545 10.5556 1");

  // 2. Uttrycken, reaktionerna och blicken.
  bank::rad("v");
  int klara = 0;
  for (int id = 0; id < rorelse::ANTAL_UTTRYCK; ++id) {
    char rad[32];
    snprintf(rad, sizeof(rad), "u %s", rorelse::uttrycksnamn(id));
    fore = logg.size();
    bank::rad(rad);
    sek(17);
    if (hittar("Programmet är klart.", fore) == 1) ++klara;
  }
  snprintf(text, sizeof(text), "u: alla %d uttryck spelas och tar slut efter 16 s.", klara);
  kolla(klara == rorelse::ANTAL_UTTRYCK, text);
  bank::rad("L");
  fore = logg.size();
  bank::rad("u skeptisk");
  sek(3);
  Tal lut = servo::lage(servo::LUT).vinkel;
  sek(14);
  snprintf(text, sizeof(text), "u skeptisk på lutningen: huvudet sänks till %.1f grader (6) och går tillbaka.", (double)lut);
  kolla(std::fabs((double)lut - 6) < 0.01 && hittar("blick", fore) > 5, text);
  bank::rad("u bortrest");
  kolla(hittar("Okänt uttryck") == 1, "u med ett okänt namn nekas.");

  const char *reak[] = {"r hoppar", "r tittar", "r kisar"};
  klara = 0;
  for (int i = 0; i < 3; ++i) {
    fore = logg.size();
    bank::rad(reak[i]);
    sek(9);
    if (hittar("Programmet är klart.", fore) == 1) ++klara;
  }
  kolla(klara == 3, "r: hoppar, tittar och kisar spelas och tar slut.");

  bank::rad("v");
  fore = logg.size();
  bank::rad("b");
  sek(1.5);
  // Ögonen ska stå på 20 direkt och flyttas tillbaka när huvudet vrider.
  int medBlick = hittar("blick 20.0 0.0", fore);
  sek(36);
  kolla(medBlick >= 5 && hittar("Blicken 18", fore) == 1 && hittar("för litet", fore) == 1 && hittar("Programmet är klart.", fore) == 1,
        "b: blickens förlopp loggar blick, ögon och vinkel, och tar slut efter 36 s.");
  bank::rad("x");
  bank::rad("hej");
  kolla(hittar("Förstod inte") >= 1, "Okänd text besvaras med en hänvisning till h.");

  // 4. Slumpad text.
  tyst = true;
  const char *ord[] = {"v", "l", "g", "u", "r", "b", "s", "t", "m", "n", "a", "f", "k", "p", "x", "h", "?",
                       "nyfiken", "hoppar", "sover", "-", "+", ".", "e", "nan", "inf", "1e30", "-1e30", " ", "  "};
  long rader2 = 0, pulser = 0;
  int varst = 0;
  bank::start(skriv);
  for (long n = 0; n < 300000; ++n) {
    if (slump() < 0.1) {
      std::string r;
      int delar = 1 + (int)(slump() * 4);
      for (int d = 0; d < delar; ++d) {
        double u = slump();
        if (u < 0.5) r += ord[(int)(slump() * 30)];
        else if (u < 0.9) {
          char tal[32];
          snprintf(tal, sizeof(tal), "%.3f", (slump() - 0.5) * 400);
          r += tal;
        } else r += (char)(32 + (int)(slump() * 95));
        if (slump() < 0.7) r += ' ';
      }
      bank::rad(r.c_str());
      ++rader2;
    }
    bank::steg(slump() < 0.95 ? (Tal)0.02 : (Tal)(slump() * 0.3));
    int u = utanfor();
    if (u > varst) varst = u;
    if (bank::puls() != 0) ++pulser;
    if (logg.size() > 100000) logg.clear();
  }
  tyst = false;
  snprintf(text, sizeof(text), "Slumpad text: %ld rader, %ld steg med puls. Längst utanför mjukvarugränsen: %d steg.", rader2, pulser, varst);
  kolla(rader2 > 25000 && pulser > 10000 && varst == 0, text);

  printf("%s\n", fel == 0 ? "Alla prov gick igenom." : "Prov gick inte igenom.");
  return fel == 0 ? 0 : 1;
}
