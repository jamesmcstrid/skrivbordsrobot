// Ritar bilder av ansiktet med den riktiga C++-koden, så att det går att se
// vad kortet kommer att visa. Skriver en PPM-fil per bild och en lista med
// namn i mappen som ges som argument. bilder.py sätter ihop dem till PNG.
//
// Varje bild ritas rad för rad med ansikte::ritaRader, som på kortet.

#include <cstdint>
#include <cstdio>
#include <string>

#include "ansikte.h"

namespace {

constexpr int B = ansikte::BREDD, H = ansikte::HOJD;
constexpr float DT = 1.0f / 30.0f;
uint16_t bild[B * H];
std::string mapp;
FILE *lista = nullptr;

void spara(const char *fil, const char *grupp, const char *text) {
  for (int y = 0; y < H; y += 20) ansikte::ritaRader(y, (H - y) < 20 ? (H - y) : 20, bild + y * B);
  std::string namn = mapp + "/" + fil + ".ppm";
  FILE *f = fopen(namn.c_str(), "wb");
  if (f == nullptr) return;
  fprintf(f, "P6\n%d %d\n255\n", B, H);
  for (int i = 0; i < B * H; ++i) {
    uint16_t c = bild[i];
    unsigned char rgb[3] = {(unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63),
                            (unsigned char)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  fprintf(lista, "%s\t%s\t%s\n", grupp, fil, text);
}

// Kör ansiktet i 30 bilder per sekund fram till tiden mal.
float kor(float t, float mal) {
  while (t + DT * 0.5f < mal) {
    t += DT;
    ansikte::steg(t, DT);
  }
  return t;
}

// Ett uttryck med en styrka, 1,1 sekunder efter bytet: formen har satt sig,
// ingen blinkning pågår, och en tår eller svettdroppe har hunnit komma.
void uttryck(int i, float styrka, bool tarar, bool svett, const char *fil, const char *grupp, const char *text) {
  ansikte::start(1000u + (uint32_t)i);
  ansikte::valj(i, 0.0f, false);
  ansikte::sattStyrka(styrka);
  ansikte::tarar(tarar);
  ansikte::svett(svett);
  kor(0.0f, 1.1f);
  spara(fil, grupp, text);
}

// Huvudets rörelse utifrån (B10): lutning av hela ansiktet och förskjutning
// av blicken, som rorelse ger dem. 1,1 sekunder efter start, som ovan.
void huvud(int i, bool tarar, float lut, float fx, float fy, const char *fil, const char *text) {
  ansikte::start(2000u + (uint32_t)i);
  ansikte::valj(i, 0.0f, false);
  ansikte::tarar(tarar);
  ansikte::lutning(true, lut);
  ansikte::blickForskjutning(fx, fy);
  kor(0.0f, 1.1f);
  spara(fil, "huvud", text);
}

}  // namespace

int main(int argc, char **argv) {
  mapp = argc > 1 ? argv[1] : ".";
  lista = fopen((mapp + "/lista.txt").c_str(), "w");
  if (lista == nullptr) return 1;
  ansikte::start(1u);   // namnen finns först efter start
  char fil[64], text[64];

  // Alla uttryck i full styrka. Tårar och svett som modellen slår på dem.
  for (int i = 0; i < ansikte::ANTAL_UTTRYCK; ++i) {
    snprintf(fil, sizeof(fil), "u%02d", i);
    uttryck(i, 1.0f, i == ansikte::GRATER, i == ansikte::SVETTAS, fil, "uttryck", ansikte::namn(i));
  }

  // Några uttryck i styrka 0,3, 0,6 och 1. Tårar som i modellen: Gråter får
  // tårar först när humöret är under -0,5, alltså från styrka 0,5.
  const int valda[] = {ansikte::NYFIKEN, ansikte::GLAD, ansikte::SKEPTISK, ansikte::TROTT, ansikte::GRATER};
  const float styrkor[] = {0.3f, 0.6f, 1.0f};
  for (int i : valda)
    for (float s : styrkor) {
      snprintf(fil, sizeof(fil), "s%02d-%d", i, (int)(s * 10.0f + 0.5f));
      snprintf(text, sizeof(text), "%s %d %%", ansikte::namn(i), (int)(s * 100.0f + 0.5f));
      uttryck(i, s, i == ansikte::GRATER && s > 0.5f, false, fil, "styrka", text);
    }

  // Hoppa till, från Vaken. Blicken far åt sidan som när en knuff kommer.
  {
    ansikte::start(31u);
    float t = kor(0.0f, 3.0f);   // den första blinkningen (2,4 s) är över
    const float t0 = t;
    ansikte::hoppaTill(t0, 0.7f);
    ansikte::tittaDit(t0, 16.0f, -2.0f, 0.07f, 0.9f);
    const int bilder[] = {0, 1, 3, 6, 12, 21, 24, 30};
    for (int n : bilder) {
      t = kor(t, t0 + (float)n * DT);
      snprintf(fil, sizeof(fil), "h%02d", n);
      snprintf(text, sizeof(text), "%d ms", (int)((float)n * DT * 1000.0f + 0.5f));
      if (n == 0) snprintf(text, sizeof(text), "före");
      spara(fil, "hoppar", text);
    }
  }

  // Kisa nöjt, från Vaken. Som efter en klapp.
  {
    ansikte::start(41u);
    float t = kor(0.0f, 3.0f);   // den första blinkningen (2,4 s) är över
    const float t0 = t;
    ansikte::kisaNojt(t0);
    const int bilder[] = {0, 3, 6, 18, 30, 38, 45};
    for (int n : bilder) {
      t = kor(t, t0 + (float)n * DT);
      snprintf(fil, sizeof(fil), "k%02d", n);
      snprintf(text, sizeof(text), "%d ms", (int)((float)n * DT * 1000.0f + 0.5f));
      if (n == 0) snprintf(text, sizeof(text), "före");
      spara(fil, "kisar", text);
    }
  }

  // Lutning och förskjutning. Plus är medurs och åt höger och nedåt.
  huvud(ansikte::VAKEN, false, -12.0f, 0.0f, 0.0f, "l0", "lutning −12°");
  huvud(ansikte::VAKEN, false, -6.0f, 0.0f, 0.0f, "l1", "lutning −6°");
  huvud(ansikte::VAKEN, false, 0.0f, 0.0f, 0.0f, "l2", "lutning 0°");
  huvud(ansikte::VAKEN, false, 6.0f, 0.0f, 0.0f, "l3", "lutning +6°");
  huvud(ansikte::VAKEN, false, 12.0f, 0.0f, 0.0f, "l4", "lutning +12°");
  huvud(ansikte::VAKEN, false, 0.0f, -16.0f, 0.0f, "f0", "förskjuten −16, 0");
  huvud(ansikte::VAKEN, false, 0.0f, 16.0f, 0.0f, "f1", "förskjuten +16, 0");
  huvud(ansikte::VAKEN, false, 0.0f, 0.0f, -10.0f, "f2", "förskjuten 0, −10");
  huvud(ansikte::NYFIKEN, false, 12.0f, 12.0f, -6.0f, "f3", "Nyfiken +12°, +12, −6");
  huvud(ansikte::GRATER, true, -8.0f, 0.0f, 0.0f, "f4", "Gråter −8°");

  fclose(lista);
  return 0;
}
