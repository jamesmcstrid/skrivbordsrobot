// Prov av dygn på datorn: hur mycket natt det är, och när Lo vaknar till av
// sig själv (B41).
//
// Del 1: natten över dygnet, också med en natt som börjar efter midnatt.
// Del 2: utan klocka är allt som förut.
// Del 3: trettio dygn med en Lo som somnar om 84 sekunder efter varje
//        väckning, som i modellen. När vaknar den till?
// Del 4: klockan kommer och går, och Lo som hålls vaken.
//
// Bygg och kör: make dygn (i den här mappen).

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

#include <cmath>
#include <vector>

#include "../src/dygn.h"

using dygn::Installningar;
using dygn::Rytm;

namespace {

int fel = 0;
long kontroller = 0;

void kolla(bool villkor, const char *format, ...) __attribute__((format(printf, 2, 3)));

void kolla(bool villkor, const char *format, ...) {
  ++kontroller;
  if (villkor) return;
  ++fel;
  if (fel > 20) return;
  va_list ap;
  va_start(ap, format);
  printf("  FEL: ");
  vprintf(format, ap);
  printf("\n");
  va_end(ap);
}

bool nara(float a, float b, float tol = 1e-4f) { return std::fabs(a - b) <= tol; }

void natten() {
  printf("Del 1: natten över dygnet\n");
  Installningar s;
  struct {
    float timme, natt;
  } vantat[] = {{12.0f, 0.0f}, {19.0f, 0.0f}, {21.99f, 0.0f}, {22.0f, 0.0f},  {22.25f, 0.25f}, {22.5f, 0.5f},
                {23.0f, 1.0f}, {23.99f, 1.0f}, {0.0f, 1.0f},  {3.0f, 1.0f},   {6.49f, 1.0f},   {6.5f, 1.0f},
                {6.75f, 0.5f}, {7.0f, 0.0f},   {7.01f, 0.0f}, {24.0f, 1.0f},  {-1.0f, 1.0f},   {36.0f, 0.0f}};
  for (auto &v : vantat) kolla(nara(dygn::natt(s, v.timme), v.natt, 2e-3f), "klockan %.2f: natt %.3f, väntat %.3f", v.timme, dygn::natt(s, v.timme), v.natt);

  // Inga hopp: på en minut ändras natten högst så mycket som den brantaste rampen ger.
  float storst = 0.0f, summa = 0.0f;
  for (int m = 0; m < 24 * 60; ++m) {
    float a = dygn::natt(s, m / 60.0f), b = dygn::natt(s, (m + 1) / 60.0f);
    if (std::fabs(b - a) > storst) storst = std::fabs(b - a);
    summa += a;
    kolla(a >= 0.0f && a <= 1.0f, "natten utanför 0 till 1 klockan %.2f", m / 60.0f);
  }
  kolla(storst <= 1.0f / 30.0f + 1e-4f, "natten hoppar %.3f på en minut", storst);
  // Full natt 7,5 timmar och två ramper: 7,5 + 0,5 + 0,25 timmar räknat som yta.
  kolla(nara(summa / 60.0f, 8.25f, 0.02f), "nattens yta är %.2f timmar, väntat 8,25", summa / 60.0f);

  // En natt som börjar efter midnatt: 01 till 09.
  Installningar sen;
  sen.nattFran = 1.0f;
  sen.nattTill = 9.0f;
  kolla(nara(dygn::natt(sen, 23.9f), 0.0f) && nara(dygn::natt(sen, 0.5f), 0.5f) && nara(dygn::natt(sen, 1.0f), 1.0f) &&
            nara(dygn::natt(sen, 8.99f), 1.0f) && nara(dygn::natt(sen, 9.25f), 0.5f) && nara(dygn::natt(sen, 9.6f), 0.0f),
        "en natt från 01 till 09 räknas fel");
  // Utan ramper blir natten av eller på.
  Installningar tvar;
  tvar.skymning = 0.0f;
  tvar.gryning = 0.0f;
  kolla(nara(dygn::natt(tvar, 22.99f), 0.0f) && nara(dygn::natt(tvar, 23.0f), 1.0f) && nara(dygn::natt(tvar, 6.49f), 1.0f) &&
            nara(dygn::natt(tvar, 6.5f), 0.0f),
        "en natt utan ramper räknas fel");
}

void utanKlocka() {
  printf("Del 2: utan klocka\n");
  Rytm r;
  r.start(7);
  int vackningar = 0;
  for (int i = 0; i < 48 * 3600; ++i)
    if (r.bild(1.0f, -1.0f, true)) ++vackningar;
  kolla(vackningar == 0 && r.natt() == 0.0f && !r.klockanGar() && r.kvar() < 0.0f,
        "utan klocka: %d väckningar på två dygn, natt %.2f", vackningar, r.natt());
}

// En Lo som sover, väcks, är vaken i vaken sekunder och somnar om.
struct Dygn {
  std::vector<float> vackningar;   // klockslag i timmar, alla dygn
  std::vector<int> dag;            // vilket dygn
  std::vector<bool> morgon;        // Rytm::morgon() vid väckningen
};

Dygn kor(uint32_t fro, int dygnAntal, float vaken, const Installningar &s = Installningar()) {
  Rytm r(s);
  r.start(fro);
  Dygn d;
  float vakenKvar = 0.0f;
  for (int n = 0; n < dygnAntal; ++n) {
    for (int sek = 0; sek < 86400; ++sek) {
      bool sover = vakenKvar <= 0.0f;
      if (!sover) vakenKvar -= 1.0f;
      if (r.bild(1.0f, static_cast<float>(sek), sover)) {
        d.vackningar.push_back(sek / 3600.0f);
        d.dag.push_back(n);
        d.morgon.push_back(r.morgon());
        vakenKvar = vaken;
      }
    }
  }
  return d;
}

void trettioDygn() {
  printf("Del 3: trettio dygn\n");
  Installningar s;
  const int DYGN = 30;
  Dygn d = kor(20261214u, DYGN, 84.0f);

  int natt = 0, dag = 0, kvall = 0;
  float minstMellan = 1e9f;
  std::vector<int> morgon(DYGN, 0);
  std::vector<float> forsta(DYGN, -1.0f);
  for (size_t i = 0; i < d.vackningar.size(); ++i) {
    float h = d.vackningar[i];
    if (dygn::natt(s, h) >= s.nattGrans) ++natt;
    else if (h >= s.kvallFran) ++kvall;
    else ++dag;
    if (i > 0 && d.dag[i] == d.dag[i - 1] && (h - d.vackningar[i - 1]) * 3600.0f < minstMellan)
      minstMellan = (h - d.vackningar[i - 1]) * 3600.0f;
    if (h >= 6.0f && forsta[d.dag[i]] < 0.0f) forsta[d.dag[i]] = h;
  }
  kolla(natt == 0, "%d väckningar på natten", natt);
  // Dag: 06.45 till 19.00, 12,25 timmar. Kväll: 19.00 till 22.30, 3,5 timmar.
  float dagPerDygn = static_cast<float>(dag) / DYGN, kvallPerDygn = static_cast<float>(kvall) / DYGN;
  float dagMellan = 12.25f * 60.0f / dagPerDygn, kvallMellan = 3.5f * 60.0f / kvallPerDygn;
  // Medlet blir nära inställningen: fördelningen är kapad i båda ändar, och tiden Lo är vaken kommer till.
  float dagVantat = s.dagMellan / 60.0f, kvallVantat = s.kvallMellan / 60.0f;
  kolla(dagMellan > dagVantat * 0.85f && dagMellan < dagVantat * 1.4f, "på dagen vaknar Lo till var %.0f:e minut, inställt %.0f", dagMellan, dagVantat);
  kolla(kvallMellan > kvallVantat * 0.7f && kvallMellan < kvallVantat * 1.7f, "på kvällen vaknar Lo till var %.0f:e minut, inställt %.0f", kvallMellan, kvallVantat);
  kolla(kvallMellan > dagMellan * 1.3f, "kvällen är inte glesare än dagen");
  // Minst mellanMin mellan två väckningar, plus tiden Lo var vaken.
  kolla(minstMellan >= s.mellanMin + 84.0f - 1.5f, "två väckningar kom med %.0f s emellan", minstMellan);
  // Varje morgon utom den första (då det inte var natt i bilden före): första väckningen inom tio minuter efter 06.45.
  int morgnar = 0;
  for (int n = 1; n < DYGN; ++n)
    if (forsta[n] >= 6.75f - 0.001f && forsta[n] <= 6.75f + s.morgonInom / 3600.0f + 0.001f) ++morgnar;
  kolla(morgnar == DYGN - 1, "%d av %d morgnar började med en väckning mellan 06.45 och 06.55", morgnar, DYGN - 1);
  // Rytmen säger själv vilken väckning som är morgonens: den första varje dygn och ingen annan.
  // Provet börjar vid midnatt, så också det första dygnet har en natt före sin morgon.
  int markta = 0, felMarkta = 0;
  std::vector<bool> sedd(DYGN, false);
  for (size_t i = 0; i < d.vackningar.size(); ++i) {
    bool forstaIdag = d.vackningar[i] >= 6.0f && !sedd[d.dag[i]];
    if (d.vackningar[i] >= 6.0f) sedd[d.dag[i]] = true;
    if (d.morgon[i]) ++markta;
    if (d.morgon[i] != forstaIdag) ++felMarkta;
  }
  kolla(markta == DYGN && felMarkta == 0, "%d väckningar märkta som morgon, väntat %d, %d fel märkta", markta, DYGN, felMarkta);
  printf("  %zu väckningar på %d dygn: %.1f per dag (var %.0f:e minut), %.1f per kväll (var %.0f:e minut), %d på natten.\n"
         "  Tätast %.0f s. Första väckningen varje morgon mellan 06.45 och 06.55.\n",
         d.vackningar.size(), DYGN, dagPerDygn, dagMellan, kvallPerDygn, kvallMellan, natt, minstMellan);

  // Ett annat frö ger andra tider, samma frö ger samma.
  Dygn a = kor(1, 3, 84.0f), b = kor(2, 3, 84.0f), c = kor(1, 3, 84.0f);
  kolla(a.vackningar == c.vackningar, "samma frö gav olika väckningar");
  kolla(a.vackningar != b.vackningar, "två frön gav samma väckningar");
}

void kantfall() {
  printf("Del 4: klockan kommer och går\n");
  {
    // Klockan blir ställd mitt på dagen medan Lo sover: väckningen kommer, tidigast efter mellanMin.
    Rytm r;
    r.start(3);
    for (int i = 0; i < 3600; ++i) kolla(!r.bild(1.0f, -1.0f, true), "väckning utan klocka");
    int forst = -1;
    for (int i = 0; i < 4 * 3600 && forst < 0; ++i)
      if (r.bild(1.0f, 12.0f * 3600.0f + i, true)) forst = i;
    kolla(forst >= 300 - 1 && forst <= 5400, "första väckningen efter att klockan ställts kom efter %d s", forst);
    // Klockan försvinner: väckningen som väntade tas bort.
    r.bild(1.0f, 13.0f * 3600.0f, true);
    kolla(r.kvar() > 0.0f, "ingen väckning väntade");
    r.bild(1.0f, -1.0f, true);
    kolla(r.kvar() < 0.0f && r.natt() == 0.0f && !r.klockanGar(), "väckningen låg kvar när klockan försvann");
  }
  {
    // En vaken Lo väcks inte, och väntan börjar om när den somnar.
    Rytm r;
    r.start(5);
    int n = 0;
    for (int i = 0; i < 6 * 3600; ++i)
      if (r.bild(1.0f, 9.0f * 3600.0f + i, false)) ++n;
    kolla(n == 0 && r.kvar() < 0.0f, "en vaken Lo väcktes %d gånger", n);
    r.bild(1.0f, 15.0f * 3600.0f, true);
    kolla(r.kvar() >= 300.0f - 1.0f, "väntan efter att Lo somnat var %.0f s", r.kvar());
  }
  {
    // På natten väntar ingen väckning, hur länge Lo än sover, och klockan får hoppa.
    Rytm r;
    r.start(9);
    int n = 0;
    for (int i = 0; i < 100000; ++i)
      if (r.bild(0.033f, std::fmod(23.5f * 3600.0f + i * 0.21f, 86400.0f), true) && dygn::natt(r.installningar(), std::fmod(23.5f + i * 0.21f / 3600.0f, 24.0f)) >= 0.5f) ++n;
    kolla(n == 0, "%d väckningar på natten", n);
    kolla(!r.bild(0.033f, 2.0f * 3600.0f, true) && r.kvar() < 0.0f && r.natt() == 1.0f, "en väckning väntade klockan två på natten");
    // Negativ dt och klockslag över ett dygn skadar inte.
    r.bild(-5.0f, 90000.0f, true);
    kolla(r.natt() >= 0.0f && r.natt() <= 1.0f, "natten utanför 0 till 1 efter ett klockslag över ett dygn");
  }
  {
    // I bildtakt, 30 bilder per sekund: samma sak som med steg om en sekund.
    Rytm r;
    r.start(11);
    int n = 0;
    double t = 10.0 * 3600.0;
    for (long i = 0; i < 30L * 3600L * 4L; ++i) {
      t += 1.0 / 30.0;
      if (r.bild(1.0f / 30.0f, static_cast<float>(t), true)) ++n;
    }
    kolla(n >= 3 && n <= 30, "fyra timmar i bildtakt med en Lo som somnar om direkt: %d väckningar", n);
  }
}

}  // namespace

int main() {
  natten();
  utanKlocka();
  trettioDygn();
  kantfall();
  if (fel == 0) printf("\ndygn: alla prov godkända, %ld kontroller.\n", kontroller);
  else printf("\ndygn: %d FEL av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
