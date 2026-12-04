// Prov på datorn för lätena (src/laten.cpp). Byggs med g++, se kor-prov.sh.
//
// Kontrollerar för varje läte, klangfärg och styrka:
//   - lätet börjar och slutar i noll, så att det inte knäpper
//   - inget prov klipps
//   - inget läte är längre än gränsen (600 ms)
//   - block av olika storlek ger exakt samma prov som ett prov i taget
//   - efter slutet kommer bara nollor
// Skriver proven som råfiler, som jamfor.js jämför med sidan, och WAV-filer att lyssna på.
//
// Användning: prov <utmapp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include "laten.h"

namespace {

const int STYRKOR[] = {100, 40, 15};

void skrivLE16(FILE *f, uint16_t v) { fputc(v & 0xFF, f); fputc(v >> 8, f); }
void skrivLE32(FILE *f, uint32_t v) { skrivLE16(f, v & 0xFFFF); skrivLE16(f, v >> 16); }

bool skrivWav(const std::string &fil, const std::vector<int16_t> &p) {
  FILE *f = fopen(fil.c_str(), "wb");
  if (!f) return false;
  uint32_t data = static_cast<uint32_t>(p.size() * 2);
  fwrite("RIFF", 1, 4, f); skrivLE32(f, 36 + data); fwrite("WAVE", 1, 4, f);
  fwrite("fmt ", 1, 4, f); skrivLE32(f, 16); skrivLE16(f, 1); skrivLE16(f, 1);
  skrivLE32(f, laten::SAMPLINGSTAKT); skrivLE32(f, laten::SAMPLINGSTAKT * 2); skrivLE16(f, 2); skrivLE16(f, 16);
  fwrite("data", 1, 4, f); skrivLE32(f, data);
  for (int16_t v : p) skrivLE16(f, static_cast<uint16_t>(v));
  fclose(f);
  return true;
}

bool skrivRa(const std::string &fil, const std::vector<int16_t> &p) {
  FILE *f = fopen(fil.c_str(), "wb");
  if (!f) return false;
  for (int16_t v : p) skrivLE16(f, static_cast<uint16_t>(v));
  fclose(f);
  return true;
}

}  // namespace

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Användning: prov <utmapp>\n");
    return 2;
  }
  std::string ut = argv[1];
  int fel = 0, kontroller = 0;
  auto kolla = [&](bool ok, const char *vad, const char *late, const char *klang, int styrka) {
    ++kontroller;
    if (!ok) {
      ++fel;
      printf("FEL: %s (%s, %s, %d %%)\n", vad, late, klang, styrka);
    }
  };

  printf("Läte          Klang   ms   topp vid 100 %%   största steg\n");
  for (int l = 0; l < laten::antalLaten(); ++l) {
    for (int k = 0; k < laten::antalKlanger(); ++k) {
      for (int st : STYRKOR) {
        const char *lid = laten::latetsId(l), *kid = laten::klangensId(k);
        int n = laten::langd(l);
        kolla(n > 0 && n <= laten::MAX_PROV, "längre än 600 ms", lid, kid, st);

        // Ett prov i taget.
        laten::Spelare s;
        laten::starta(s, l, k, st);
        std::vector<int16_t> hel(n);
        for (int i = 0; i < n; ++i) hel[i] = laten::prov(s);
        kolla(!laten::spelar(s), "spelar fortfarande efter sin längd", lid, kid, st);
        kolla(s.klippta == 0, "klipper", lid, kid, st);
        kolla(hel.front() == 0, "börjar inte i noll", lid, kid, st);
        kolla(hel.back() == 0, "slutar inte i noll", lid, kid, st);

        // Samma läte i block av olika storlek, så som kortet räknar det.
        laten::Spelare b;
        laten::starta(b, l, k, st);
        std::vector<int16_t> block(n + 700);
        const int storlek[] = {256, 1, 37, 240, 512, 3};
        int pos = 0, nr = 0, ljud = 0;
        while (pos < static_cast<int>(block.size())) {
          int m = storlek[nr++ % 6];
          if (pos + m > static_cast<int>(block.size())) m = static_cast<int>(block.size()) - pos;
          ljud += laten::fyll(b, &block[pos], m);
          pos += m;
        }
        kolla(ljud == n, "fyll räknar fel antal prov", lid, kid, st);
        kolla(memcmp(block.data(), hel.data(), n * sizeof(int16_t)) == 0, "block ger andra prov", lid, kid, st);
        bool nollor = true;
        for (size_t i = n; i < block.size(); ++i) nollor = nollor && block[i] == 0;
        kolla(nollor, "inte tyst efter slutet", lid, kid, st);

        int topp = 0, steg = 0;
        for (int i = 0; i < n; ++i) {
          topp = std::max(topp, std::abs(static_cast<int>(hel[i])));
          if (i > 0) steg = std::max(steg, std::abs(hel[i] - hel[i - 1]));
        }
        kolla(topp < 32767, "når full skala", lid, kid, st);

        std::string namn = std::string(lid) + "-" + kid + "-" + std::to_string(st);
        if (!skrivRa(ut + "/cpp/" + namn + ".raw", hel)) {
          printf("FEL: kunde inte skriva %s/cpp/%s.raw\n", ut.c_str(), namn.c_str());
          return 1;
        }
        if (st == 100) {
          skrivWav(ut + "/wav/" + std::string(lid) + "-" + kid + ".wav", hel);
          printf("%-12s  %-6s %4d  %5.1f %%          %5.1f %%\n", lid, kid, n * 1000 / laten::SAMPLINGSTAKT,
                 topp * 100.0 / 32768, steg * 100.0 / 32768);
        }
      }
    }
  }
  printf("\nC++: %d kontroller, %d fel.\n", kontroller, fel);
  return fel == 0 ? 0 : 1;
}
