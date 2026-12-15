// Prov på datorn: kör beteendemodellen i C++ efter ett förlopp på stdin och
// skriver tillståndet efter varje steg. modell-prov.js kör samma förlopp genom
// skissens JavaScript och jämför.
//
// Raderna in:
//   # namn     nytt förlopp: modellen nollställs och uttrycket är Vaken
//   t dt       tiden går dt sekunder, sedan väljs uttryck som i skissens tick
//   h namn     en händelse: klapp, peta, knuff, lyft, ner, skaka, valt, upp
//   r          börja om, som knappen i skissen (uttrycket står kvar)
//   n tal      natt, 0 till 1 (dygnet)
//   g tal      trygghet, -1 till 1 (minnet)

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "beteende.h"

using namespace beteende;

namespace {

const char *const ID[ANTAL_UTTRYCK] = {"vaken", "nyfiken", "glad", "forvanad", "skeptisk",
                                       "trott", "grater", "svettas", "sover"};
const char *const HID[ANTAL_HANDELSER] = {"klapp", "peta", "knuff", "lyft", "ner", "skaka", "valt",
                                          "upp",   "fraga", "svar", "klart", "bra", "illa", "vakna"};
const char *const REAKTION[] = {"", "kisar", "tittar", "hoppar"};

Uttryck mood = VAKEN;
Tal styrka = 1;

void skriv(const char *typ, const Svar *svar) {
  const Tillstand &s = tillstand();
  printf("%s %.17g %.17g %.17g %.17g %.17g %d %d %d %.17g %s %.17g %d %d %d %s", typ, (double)s.pigg,
         (double)s.humor, (double)s.oro, (double)s.nyfiken, (double)s.talamod, s.sover ? 1 : 0, s.lyft ? 1 : 0,
         s.valt ? 1 : 0, (double)s.tid, ID[mood], (double)styrka, tararNu(mood) ? 1 : 0, svettNu(mood) ? 1 : 0,
         s.vantar ? 1 : 0, visatNamn(mood));
  if (svar != nullptr) printf(" |%s|%s", REAKTION[svar->reaktion], svar->text);
  printf("\n");
}

}  // namespace

int main() {
  char rad[256];
  nollstall();
  while (fgets(rad, sizeof(rad), stdin) != nullptr) {
    rad[strcspn(rad, "\r\n")] = 0;
    if (rad[0] == '#') {
      nollstall();
      mood = VAKEN;
      styrka = 1;
      printf("%s\n", rad);
    } else if (rad[0] == 't') {
      double dt = strtod(rad + 2, nullptr);
      tiden((Tal)dt);
      Val v = valj(mood);
      mood = v.id;
      styrka = v.styrka;
      skriv("t", nullptr);
    } else if (rad[0] == 'h') {
      int h = -1;
      for (int i = 0; i < ANTAL_HANDELSER; ++i)
        if (strcmp(rad + 2, HID[i]) == 0) h = i;
      if (h < 0) {
        fprintf(stderr, "Okänd händelse: %s\n", rad + 2);
        return 2;
      }
      Svar svar = handelse((Handelse)h);
      skriv("h", &svar);
    } else if (rad[0] == 'r') {
      nollstall();
      skriv("r", nullptr);
    } else if (rad[0] == 'n') {
      sattNatt((Tal)strtod(rad + 2, nullptr));
      skriv("n", nullptr);
    } else if (rad[0] == 'g') {
      sattTrygg((Tal)strtod(rad + 2, nullptr));
      skriv("g", nullptr);
    }
  }
  return 0;
}
