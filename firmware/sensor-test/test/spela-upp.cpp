// Spelar upp en inspelad logg genom sinnen på datorn.
//
//   bygg/spela-upp [--lage] [namn=värde ...] < logg.txt
//
// Datarader: tid_ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,pek,px,py,servo
// (servo får saknas och räknas då som 0).
//
// Loggen är det som seriell monitor visade: datarader i CSV och rader som
// börjar med #. Datarader läses, allt annat hoppas över. Modulen får samma
// prov i samma ordning som på kortet: först pekytan, sedan sensorn.
//
// namn=värde byter en tröskel, till exempel knuffAcc=0.06. Så går det att
// pröva nya trösklar på en gammal inspelning.
//
// Utdata, en rad per sak:
//   i,<namn>,<värde>                      inställningarna som användes
//   h,<tid_ms>,<händelse>                 varje händelse
//   l,<tid_ms>,<stöt g>,<vrid grader/s>,<vinkel>,<redo>   varje prov, med --lage

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/sinnen.h"

namespace {

struct Falt {
  const char *namn;
  float *f;
  int *i;
};

#define F(x) {#x, &s.x, nullptr}

int kor(int argc, char **argv) {
  sinnen::Installningar s;
  Falt falt[] = {
      F(klappForst), F(klappSteg), F(darrRadie), F(dragSteg), F(pekTau), F(petaMaxAvstand), F(petaMaxTid),
      F(slappTid), F(tauSnabb), F(tauLangsam), F(tauBias), F(stillaAcc), F(stillaGyro), F(aktivAcc),
      F(aktivGyro), F(skurTyst), F(knuffStillaFore), F(knuffMaxTid), F(knuffAcc), F(pekSparr), F(lyftTid),
      F(lyftVrid), F(lyftAcc), F(lyftMaxVinkel), F(nerTid), F(valtVinkel), F(valtTid), F(uppVinkel), F(uppTid),
      F(uppLarTid), F(skakaAcc), F(skakaGyro), {"skakaVandningar", nullptr, &s.skakaVandningar},
      F(skakaFonster), F(skakaMinSpann), F(skakaPaus), F(servoEfter), F(uppX), F(uppY), F(uppZ),
  };
  const int antalFalt = sizeof(falt) / sizeof(falt[0]);

  bool lage = false;
  for (int a = 1; a < argc; ++a) {
    if (strcmp(argv[a], "--lage") == 0) {
      lage = true;
      continue;
    }
    const char *lika = strchr(argv[a], '=');
    bool hittad = false;
    if (lika) {
      for (int k = 0; k < antalFalt; ++k) {
        if (strlen(falt[k].namn) == static_cast<size_t>(lika - argv[a]) &&
            strncmp(falt[k].namn, argv[a], lika - argv[a]) == 0) {
          if (falt[k].f) *falt[k].f = static_cast<float>(atof(lika + 1));
          else *falt[k].i = atoi(lika + 1);
          hittad = true;
        }
      }
    }
    if (!hittad) {
      fprintf(stderr, "Okänt argument: %s\n", argv[a]);
      return 2;
    }
  }
  for (int k = 0; k < antalFalt; ++k) {
    if (falt[k].f) printf("i,%s,%g\n", falt[k].namn, *falt[k].f);
    else printf("i,%s,%d\n", falt[k].namn, *falt[k].i);
  }

  sinnen::Sinnen sinne(s);
  char rad[512];
  long rader = 0;
  while (fgets(rad, sizeof(rad), stdin)) {
    if (rad[0] < '0' || rad[0] > '9') continue;   // #-rader, rubriker och annat
    unsigned long tid;
    float ax, ay, az, gx, gy, gz;
    int pek;
    unsigned px, py;
    int servo = 0;   // sista kolumnen. Saknas den rör sig inga servon
    int n = sscanf(rad, "%lu,%f,%f,%f,%f,%f,%f,%d,%u,%u,%d", &tid, &ax, &ay, &az, &gx, &gy, &gz, &pek, &px, &py, &servo);
    if (n < 10) continue;
    ++rader;
    uint32_t t = static_cast<uint32_t>(tid);
    sinne.pek({pek != 0, static_cast<float>(px), static_cast<float>(py), t});
    sinne.sensor({ax, ay, az, gx, gy, gz, t}, servo != 0);
    if (lage) {
      sinnen::Lage l = sinne.lage();
      printf("l,%lu,%.4f,%.2f,%.1f,%d\n", tid, l.stot, l.vrid, l.vinkel, l.redo ? 1 : 0);
    }
    sinnen::Handelse h;
    uint32_t ht;
    while (sinne.nasta(&h, &ht)) printf("h,%lu,%s\n", (unsigned long)ht, sinnen::namn(h));
  }
  fprintf(stderr, "%ld datarader lästa.\n", rader);
  return 0;
}

}  // namespace

int main(int argc, char **argv) { return kor(argc, argv); }
