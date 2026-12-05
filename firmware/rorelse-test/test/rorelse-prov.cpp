// Prov på datorn: kör servo och rorelse efter ett förlopp på stdin och skriver
// tillståndet efter varje rad. rorelse-prov.js kör samma förlopp genom blocket
// RORELSE i docs/beteende-skiss.html och jämför.
//
// Raderna in:
//   # namn                       nytt förlopp: båda modulerna nollställs
//   s dt bx by ut st re ho be va ett steg: rorelse::steg och sedan servo::steg.
//                                bx by blick, ut uttryck, st styrka, re reaktion,
//                                ho hoppar, be beröring, va vält (0 eller 1)
//   x dt                         bara servo::steg (servona utan rorelse)
//   g axel grader fart           servo::gaTill
//   h axel 0|1                   servo::hall
//   l axel                       servo::slapp
//   m axel grader                servo::matt
//   k axel mittUs usPerGrad rikt servo::kalibrera
//   f fart                       servo::sattMinFart
//   a 0|1                        servo::sattSlappIVila
//   n                            servo::nodstopp
//   o                            servo::aterstall

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rorelse.h"
#include "servo.h"

using servo::Tal;

namespace {

void skrivAxlar() {
  for (int i = 0; i < 2; ++i) {
    servo::Lage l = servo::lage(i);
    printf(" %.17g %.17g %.17g %d %d %d %d %.17g", (double)l.vinkel, (double)l.fart, (double)l.mal, l.puls ? 1 : 0,
           l.ror ? 1 : 0, l.hall ? 1 : 0, l.steg, (double)l.us);
  }
}

void skrivUt(const rorelse::Ut &u) {
  printf(" %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %d", (double)u.ogaX, (double)u.ogaY,
         (double)u.flyttX, (double)u.flyttY, (double)u.sned, (double)u.vridVill, (double)u.lutVill,
         (double)u.vridMal, (double)u.lutMal, u.nyttMal ? 1 : 0);
}

// Läser n tal efter radens bokstav.
int tal(const char *rad, double *v, int n) {
  const char *p = rad + 1;
  int k = 0;
  while (k < n) {
    char *slut;
    double d = strtod(p, &slut);
    if (slut == p) break;
    v[k++] = d;
    p = slut;
  }
  return k;
}

}  // namespace

int main() {
  static char rad[512];
  servo::nollstall();
  rorelse::nollstall();
  while (fgets(rad, sizeof(rad), stdin) != nullptr) {
    rad[strcspn(rad, "\r\n")] = 0;
    double v[10] = {0};
    char c = rad[0];
    if (c == '#') {
      servo::nollstall();
      rorelse::nollstall();
      printf("%s\n", rad);
      continue;
    }
    int svar = 0;
    if (c == 's') {
      if (tal(rad, v, 9) != 9) return 2;
      rorelse::In inn;
      inn.blickX = (Tal)v[1];
      inn.blickY = (Tal)v[2];
      inn.uttryck = (int)v[3];
      inn.styrka = (Tal)v[4];
      inn.reaktion = (int)v[5];
      inn.hoppar = v[6] != 0;
      inn.beroring = v[7] != 0;
      inn.valt = v[8] != 0;
      rorelse::Ut u = rorelse::steg((Tal)v[0], inn);
      servo::steg((Tal)v[0]);
      printf("s");
      skrivAxlar();
      skrivUt(u);
      printf("\n");
      continue;
    }
    if (c == 'x') {
      tal(rad, v, 1);
      servo::steg((Tal)v[0]);
    } else if (c == 'g') {
      tal(rad, v, 3);
      svar = servo::gaTill((int)v[0], (Tal)v[1], (Tal)v[2]);
    } else if (c == 'h') {
      tal(rad, v, 2);
      servo::hall((int)v[0], v[1] != 0);
    } else if (c == 'l') {
      tal(rad, v, 1);
      servo::slapp((int)v[0]);
    } else if (c == 'm') {
      tal(rad, v, 2);
      servo::matt((int)v[0], (Tal)v[1]);
    } else if (c == 'k') {
      tal(rad, v, 4);
      svar = servo::kalibrera((int)v[0], (Tal)v[1], (Tal)v[2], (int)v[3]) ? 1 : 0;
    } else if (c == 'f') {
      tal(rad, v, 1);
      servo::sattMinFart((Tal)v[0]);
    } else if (c == 'a') {
      tal(rad, v, 1);
      servo::sattSlappIVila(v[0] != 0);
    } else if (c == 'n') {
      servo::nodstopp();
    } else if (c == 'o') {
      servo::aterstall();
    } else {
      fprintf(stderr, "Okänd rad: %s\n", rad);
      return 2;
    }
    printf("%c %d %d", c, svar, servo::stoppad() ? 1 : 0);
    skrivAxlar();
    printf("\n");
  }
  return 0;
}
