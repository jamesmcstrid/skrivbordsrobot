// Prov på datorn för skärmbilden (src/visare.cpp). Byggs och körs med make.
//
// Kontrollerar att bågen sitter där den ska, att bilden som ritas rad för rad
// alltid blir densamma som en bild ritad från början, och att bilden sätts
// ihop rätt ur nivån och jämförelsen.
//
// Användning: bild-prov [utmapp]. Med en utmapp skrivs också bilder som PPM.

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "ljudniva.h"
#include "visare.h"

namespace {

using visare::BREDD;
using visare::HOJD;
using visare::STEG;

int kontroller = 0, fel = 0;

void kolla(bool ok, const char *format, ...) {
  ++kontroller;
  if (ok) return;
  ++fel;
  va_list ap;
  va_start(ap, format);
  printf("  FEL: ");
  vprintf(format, ap);
  printf("\n");
  va_end(ap);
}

struct Slump {
  uint64_t s;
  explicit Slump(uint64_t fro) : s(fro * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
  uint32_t nasta() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return static_cast<uint32_t>(s >> 16);
  }
  int mellan(int a, int b) { return a + static_cast<int>(nasta() % static_cast<uint32_t>(b - a + 1)); }
};

std::vector<uint16_t> helBild() {
  std::vector<uint16_t> b(static_cast<size_t>(BREDD) * HOJD, 0x1234);
  visare::ritaRader(0, HOJD, b.data());
  return b;
}

uint16_t punkt(const std::vector<uint16_t> &b, int x, int y) { return b[static_cast<size_t>(y) * BREDD + x]; }

double radie(int x, int y) { return std::hypot(x - 205.5, y - 205.5); }

// Hämtar alla ändrade rader i band om högst 20 och ritar dem i skärmen, som
// kortet gör. Svarar med antalet ritade rader, eller -1 om banden är fel.
int ritaAndrade(std::vector<uint16_t> &skarm) {
  static uint16_t band[BREDD * 20];
  int y0 = 0, rader = 0, forraSlut = 0, antal = 0;
  int vantade = visare::andradeRader();
  while (visare::nastaBand(20, &y0, &rader)) {
    if (rader < 1 || rader > 20 || y0 < forraSlut || y0 + rader > HOJD) return -1;
    forraSlut = y0 + rader;
    visare::ritaRader(y0, rader, band);
    memcpy(skarm.data() + static_cast<size_t>(y0) * BREDD, band, static_cast<size_t>(rader) * BREDD * sizeof(uint16_t));
    antal += rader;
  }
  if (antal != vantade || visare::andradeRader() != 0) return -1;
  return antal;
}

bool skrivPpm(const std::string &fil, const std::vector<uint16_t> &b) {
  FILE *f = fopen(fil.c_str(), "wb");
  if (!f) return false;
  fprintf(f, "P6\n%d %d\n255\n", BREDD, HOJD);
  for (uint16_t p : b) {
    // RGB565 till åtta bitar per färg.
    int r = (p >> 11) & 31, g = (p >> 5) & 63, bl = p & 31;
    fputc(r * 255 / 31, f);
    fputc(g * 255 / 63, f);
    fputc(bl * 255 / 31, f);
  }
  fclose(f);
  return true;
}

visare::Bild bild(int niva, int topp, int medel, int referens, int mitt, int ihalig, int prickar, int spar) {
  visare::Bild b;
  b.niva = static_cast<int16_t>(niva);
  b.topp = static_cast<int16_t>(topp);
  b.medel = static_cast<int16_t>(medel);
  b.referens = static_cast<int16_t>(referens);
  b.mitt = static_cast<uint8_t>(mitt);
  b.ihalig = static_cast<uint8_t>(ihalig);
  b.prickar = static_cast<uint8_t>(prickar);
  b.spar = static_cast<uint8_t>(spar);
  return b;
}

// ---------------------------------------------------------------------------

void provSkala() {
  printf("Skalan\n");
  kolla(visare::stegForDb(-90.0f) == 0 && visare::stegForDb(-45.0f) == 180 && visare::stegForDb(0.0f) == STEG, "ändar och mitt");
  kolla(visare::stegForDb(-120.0f) == 0 && visare::stegForDb(12.0f) == STEG, "utanför skalan");
  kolla(visare::stegForDb(std::nanf("")) == 0, "inte ett tal");
  kolla(visare::stegForDb(-60.0f) == 120 && visare::stegForDb(-59.9f) == 120 && visare::stegForDb(-59.8f) == 121, "avrundning");
  bool vaxer = true;
  for (int i = -1300; i < 100; ++i) vaxer = vaxer && visare::stegForDb(i * 0.1f) <= visare::stegForDb((i + 1) * 0.1f);
  kolla(vaxer, "skalan växer med nivån");
}

void provVinkel() {
  printf("Stegen längs bågen\n");
  // Mot atan2 i dubbel precision, för alla bildpunkter mellan radie 132 och 196.
  const double PI = 3.14159265358979323846;
  int punkter = 0, olika = 0;
  double storst = 0.0;
  for (int y = 0; y < HOJD; ++y) {
    for (int x = 0; x < BREDD; ++x) {
      double r = radie(x, y);
      if (r < 132.0 || r > 196.0) continue;
      double medurs = std::atan2(x - 205.5, -(y - 205.5)) * 180.0 / PI;
      if (medurs < 0) medurs += 360.0;
      double s = medurs - 210.0;
      if (s < 0) s += 360.0;
      int vantat = s >= 300.0 ? -1 : static_cast<int>(s * STEG / 300.0);
      int fick = visare::stegForPunkt(x, y);
      ++punkter;
      if (fick == vantat) continue;
      ++olika;
      // Hur långt från en stegkant punkten ligger, i grader.
      double kant = std::fabs(s * STEG / 300.0 - std::round(s * STEG / 300.0)) * 300.0 / STEG;
      if (kant > storst) storst = kant;
    }
  }
  kolla(storst < 0.002 && olika < punkter / 500, "%d av %d punkter i ett annat steg, som mest %.5f grader från kanten", olika, punkter,
        storst);
  printf("  %d bildpunkter jämförda med atan2: %d hamnar i steget bredvid, alla inom %.5f grader från en stegkant.\n", punkter, olika,
         storst);

  // Kända lägen: klockan 9 är 60 grader in på bågen, klockan 12 är 150 och klockan 3 är 240.
  kolla(visare::stegForPunkt(23, 205) == 72 && visare::stegForPunkt(23, 206) == 71, "klockan 9: steg %d och %d",
        visare::stegForPunkt(23, 205), visare::stegForPunkt(23, 206));
  kolla(visare::stegForPunkt(205, 23) == 179 && visare::stegForPunkt(206, 23) == 180, "klockan 12: steg %d och %d",
        visare::stegForPunkt(205, 23), visare::stegForPunkt(206, 23));
  kolla(visare::stegForPunkt(388, 205) == 287 && visare::stegForPunkt(388, 206) == 288, "klockan 3: steg %d och %d",
        visare::stegForPunkt(388, 205), visare::stegForPunkt(388, 206));
  kolla(visare::stegForPunkt(205, 388) == -1 && visare::stegForPunkt(206, 388) == -1, "klockan 6 ligger i öppningen");
  // Klockan 7 är bågens början: 91 bildpunkter åt vänster och 157,6 nedåt på radien 182.
  kolla(visare::stegForPunkt(113, 362) == 0 && visare::stegForPunkt(116, 364) == -1, "klockan 7: steg %d och %d",
        visare::stegForPunkt(113, 362), visare::stegForPunkt(116, 364));
  kolla(visare::stegForPunkt(298, 362) == STEG - 1 && visare::stegForPunkt(295, 364) == -1, "klockan 5: steg %d och %d",
        visare::stegForPunkt(298, 362), visare::stegForPunkt(295, 364));
}

void provBagen() {
  printf("Bågen\n");
  visare::start();
  visare::visa(bild(180, -1, -1, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));   // -45 dB: tänd till klockan 12
  auto b = helBild();
  kolla(punkt(b, 23, 205) == visare::FARG_TAND, "klockan 9 är tänd vid -45 dB");
  kolla(punkt(b, 205, 23) == visare::FARG_TAND && punkt(b, 206, 23) == visare::FARG_SPAR, "bågen slutar vid klockan 12");
  kolla(punkt(b, 388, 205) == visare::FARG_SPAR, "klockan 3 är släckt vid -45 dB");
  kolla(punkt(b, 205, 388) == visare::SVART, "öppningen nedtill är svart");
  kolla(punkt(b, 205, 205) == visare::FARG_MITT_INGEN, "mitten är mörkgrå utan referens");
  kolla(punkt(b, 0, 0) == visare::SVART && punkt(b, 411, 411) == visare::SVART && punkt(b, 205, 2) == visare::SVART, "utanför bågen är svart");

  // Inget ritas utanför radien 196, och ingen punkt lämnas oritad.
  bool inom = true, allaRitade = true;
  for (int y = 0; y < HOJD; ++y)
    for (int x = 0; x < BREDD; ++x) {
      if (radie(x, y) > 196.01 && punkt(b, x, y) != visare::SVART) inom = false;
      if (punkt(b, x, y) == 0x1234) allaRitade = false;
    }
  kolla(inom, "inget ritas utanför radien 196");
  kolla(allaRitade, "alla bildpunkter ritas");

  // Den tända delen växer med nivån, och det som är tänt förblir tänt.
  int forra = -1;
  bool vaxer = true, delmangd = true;
  std::vector<uint16_t> forraBild;
  for (int niva = 0; niva <= STEG; niva += 8) {
    visare::visa(bild(niva, -1, -1, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));
    auto nu = helBild();
    int tanda = 0;
    for (size_t i = 0; i < nu.size(); ++i) {
      if (nu[i] == visare::FARG_TAND) ++tanda;
      if (!forraBild.empty() && forraBild[i] == visare::FARG_TAND && nu[i] != visare::FARG_TAND) delmangd = false;
    }
    if (tanda <= forra) vaxer = false;
    if (niva == 0) kolla(tanda == 0, "ingenting tänt vid steg 0");
    forra = tanda;
    forraBild = nu;
  }
  bool ingetSpar = true;
  for (uint16_t p : forraBild) ingetSpar = ingetSpar && p != visare::FARG_SPAR;
  kolla(vaxer && delmangd, "den tända delen växer med nivån");
  kolla(ingetSpar, "hela bågen är tänd vid 0 dB");

  // Strecken: ljust vid -90, -60, -30 och 0 dB, svagare däremellan.
  visare::visa(bild(0, -1, -1, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));
  b = helBild();
  // -50 dB ligger 133,3 grader in på bågen och -60 dB ligger 100 grader in. Strecken sitter på radien 152 till 162.
  kolla(punkt(b, 160, 55) == visare::FARG_STRECK, "svagt streck vid -50 dB: %04x", punkt(b, 160, 55));
  kolla(punkt(b, 85, 104) == visare::FARG_STRECK_STORT, "ljust streck vid -60 dB: %04x", punkt(b, 85, 104));
  kolla(punkt(b, 48, 205) == visare::SVART && punkt(b, 205, 48) == visare::SVART, "inget streck vid klockan 9 (-72 dB) eller 12 (-45 dB)");
  int ljusa = 0, svaga = 0;
  for (uint16_t p : b) {
    if (p == visare::FARG_STRECK_STORT) ++ljusa;
    if (p == visare::FARG_STRECK) ++svaga;
  }
  kolla(ljusa > 100 && svaga > 150 && svaga > ljusa, "fyra ljusa och sex svaga streck: %d och %d bildpunkter", ljusa, svaga);

  // Markörer och mitt.
  visare::visa(bild(100, 180, 72, 288, visare::LAGRE, 0, 4, visare::KLIPPER));
  b = helBild();
  kolla(punkt(b, 205, 23) == visare::FARG_TOPP, "toppvärdets streck på bågen vid klockan 12");
  kolla(punkt(b, 50, 205) == visare::FARG_MEDEL, "medelvärdets markör vid klockan 9");
  kolla(punkt(b, 66, 205) == visare::SVART, "medelvärdets markör är kort");
  kolla(punkt(b, 361, 206) == visare::FARG_REFERENS && punkt(b, 345, 206) == visare::FARG_REFERENS, "referensens markör vid klockan 3 är längre");
  kolla(punkt(b, 388, 205) == visare::FARG_SPAR_KLIPPER && punkt(b, 23, 206) == visare::FARG_TAND_KLIPPER,
        "spåret och den tända delen är röda när ljudet klipper");
  kolla(punkt(b, 205, 205) == visare::FARG_LAGRE, "mitten är gul");
  kolla(punkt(b, 253, 122) == visare::FARG_LAGRE && punkt(b, 288, 253) == visare::FARG_LAGRE, "prickarna klockan 1 och 4 är tända");
  kolla(punkt(b, 253, 288) == visare::FARG_PRICK_SLACKT && punkt(b, 205, 110) == visare::FARG_PRICK_SLACKT,
        "prickarna klockan 5 och 12 är släckta");
  visare::visa(bild(100, 180, 72, 288, visare::HOGRE, 1, 12, visare::INGA_DATA));
  b = helBild();
  kolla(punkt(b, 205, 205) == visare::SVART && punkt(b, 205, 150) == visare::FARG_HOGRE, "ihålig mitt");
  kolla(punkt(b, 205, 110) == visare::FARG_HOGRE, "tolv prickar tänder den sista");
  kolla(punkt(b, 388, 205) == visare::FARG_SPAR_INGA_DATA, "spåret är lila utan data");
}

void provRadForRad() {
  printf("Rad för rad mot hel bild\n");
  visare::start();
  std::vector<uint16_t> skarm(static_cast<size_t>(BREDD) * HOJD, 0xDEAD);
  visare::allaRader();
  visare::visa(bild(0, -1, -1, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));
  kolla(visare::andradeRader() == HOJD, "första bilden ritar alla rader");
  kolla(ritaAndrade(skarm) == HOJD && skarm == helBild(), "första bilden stämmer");
  visare::visa(bild(0, -1, -1, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));
  kolla(visare::andradeRader() == 0, "samma bild igen ändrar inga rader");

  Slump slump(7);
  visare::Bild b = bild(150, 160, 150, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT);
  const int BILDER = 4000;
  long rader = 0;
  int flest = 0, olika = 0, bandfel = 0;
  for (int i = 0; i < BILDER; ++i) {
    // Nivån vandrar, som ljud gör. Ibland hoppar den, och ibland ändras resten.
    int val = slump.mellan(0, 99);
    if (val < 70) b.niva = static_cast<int16_t>(b.niva + slump.mellan(-3, 3));
    else if (val < 75) b.niva = static_cast<int16_t>(slump.mellan(-5, STEG + 5));
    if (val % 3 == 0) b.topp = static_cast<int16_t>(slump.mellan(0, 9) == 0 ? -1 : b.niva + slump.mellan(0, 30));
    if (val % 7 == 0) b.medel = static_cast<int16_t>(slump.mellan(0, 9) == 0 ? -1 : b.niva + slump.mellan(-4, 4));
    if (val >= 75 && val < 80) b.referens = static_cast<int16_t>(slump.mellan(-1, STEG));
    if (val >= 80 && val < 85) b.mitt = static_cast<uint8_t>(slump.mellan(0, 6));
    if (val >= 85 && val < 90) b.prickar = static_cast<uint8_t>(slump.mellan(0, 14));
    if (val >= 90 && val < 93) b.ihalig = static_cast<uint8_t>(slump.mellan(0, 1));
    if (val >= 93 && val < 95) b.spar = static_cast<uint8_t>(slump.mellan(0, 2));
    if (b.niva < -10) b.niva = -10;
    if (b.niva > STEG + 10) b.niva = STEG + 10;

    visare::visa(b);
    // Var tionde gång kommer en bild till innan den förra hunnit ritas.
    if (i % 10 == 9) {
      b.niva = static_cast<int16_t>(b.niva + slump.mellan(-40, 40));
      visare::visa(b);
    }
    int n = ritaAndrade(skarm);
    if (n < 0) ++bandfel;
    else {
      rader += n;
      if (n > flest) flest = n;
    }
    if (skarm != helBild()) ++olika;
  }
  kolla(bandfel == 0, "banden är högst 20 rader, i ordning och inom skärmen (%d fel)", bandfel);
  kolla(olika == 0, "%d av %d bilder skiljer sig från en bild ritad från början", olika, BILDER);
  printf("  %d bilder i följd: alla lika med en bild ritad från början. I snitt %.1f rader per bild, som mest %d.\n", BILDER,
         static_cast<double>(rader) / BILDER, flest);

  // Stadigt ljud: nivån darrar ett steg upp och ner kring samma läge.
  for (int lage : {72, 180, 250}) {
    long r = 0;
    for (int i = 0; i < 200; ++i) {
      visare::visa(bild(lage + (i % 2), lage + 6, lage, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT));
      int n = ritaAndrade(skarm);
      if (i > 0) r += n;
    }
    printf("  Nivån darrar ett steg kring steg %d (%.0f dB): %.1f rader per bild.\n", lage, -90.0 + lage * 0.25, r / 199.0);
  }
}

void provBildAv() {
  printf("Bilden ur nivån och jämförelsen\n");
  ljudniva::Niva n{};
  n.nu = n.jamn = n.topp = n.sekund = ljudniva::GOLV_DB;
  ljudniva::Jamforelse j;
  ljudniva::start(j);

  visare::Bild b = visare::bildAv(n, j, false);
  kolla(b.niva == 0 && b.topp == -1 && b.medel == -1 && b.referens == -1 && b.mitt == visare::INGEN_REFERENS && b.prickar == 0 &&
            b.spar == visare::VANLIGT,
        "före första fönstret: tom bild");

  n.fonster = 10;
  n.jamn = -45.0f;
  n.topp = -40.0f;
  b = visare::bildAv(n, j, false);
  kolla(b.niva == 180 && b.topp == 200 && b.medel == -1, "nivå och toppvärde, men inget medelvärde före första sekunden");

  n.sekunder = 1;
  n.sekund = -46.0f;
  b = visare::bildAv(n, j, false);
  kolla(b.medel == 176 && b.spar == visare::VANLIGT, "medelvärdets markör");
  n.klippta = 3;
  kolla(visare::bildAv(n, j, false).spar == visare::KLIPPER, "klippta prov ger rött spår");
  n.ingaData = true;
  kolla(visare::bildAv(n, j, false).spar == visare::INGA_DATA, "inga data går före klippt");
  n.klippta = 0;
  n.ingaData = false;

  ljudniva::borjaMata(j);
  kolla(visare::bildAv(n, j, false).mitt == visare::MATER_SVAG && visare::bildAv(n, j, true).mitt == visare::MATER_STARK,
        "mitten växlar medan referensen mäts");
  for (int i = 0; i < ljudniva::HOPPA_SEKUNDER + ljudniva::JAMFOR_SEKUNDER; ++i) ljudniva::nySekund(j, -46.0f);
  b = visare::bildAv(n, j, true);
  kolla(b.mitt == visare::LIKA && b.prickar == 0 && b.referens == 176 && b.ihalig == 0, "referensen klar: grön, inga prickar");

  for (int i = 0; i < 3; ++i) ljudniva::nySekund(j, -50.4f);
  b = visare::bildAv(n, j, false);
  kolla(b.mitt == visare::LAGRE && b.prickar == 4, "4,4 dB lägre: gul, fyra prickar");
  for (int i = 0; i < 3; ++i) ljudniva::nySekund(j, -58.0f);
  b = visare::bildAv(n, j, false);
  kolla(b.mitt == visare::MYCKET_LAGRE && b.prickar == 12, "12 dB lägre: röd, tolv prickar");
  for (int i = 0; i < 3; ++i) ljudniva::nySekund(j, -41.0f);
  b = visare::bildAv(n, j, false);
  kolla(b.mitt == visare::HOGRE && b.prickar == 5 && b.ihalig == 0, "5 dB högre: blå, fem prickar");
  ljudniva::nySekund(j, -47.0f);
  b = visare::bildAv(n, j, false);
  kolla(b.ihalig == 1, "ostadig nivå ger ihålig mitt");

  // Referens ur minnet efter omstart: markören syns direkt, färgen efter tre sekunder.
  ljudniva::start(j);
  ljudniva::sattReferens(j, -46.0f);
  b = visare::bildAv(n, j, false);
  kolla(b.referens == 176 && b.mitt == visare::INGEN_REFERENS, "referens ur minnet: markör men ingen färg än");
}

void skrivBilder(const std::string &ut) {
  struct {
    const char *namn;
    visare::Bild b;
  } bilder[] = {
      {"1-ingen-referens", bild(84, 110, 80, -1, visare::INGEN_REFERENS, 0, 0, visare::VANLIGT)},
      {"2-mater-referens", bild(170, 176, 168, -1, visare::MATER_STARK, 0, 0, visare::VANLIGT)},
      {"3-lika", bild(170, 176, 168, 168, visare::LIKA, 0, 0, visare::VANLIGT)},
      {"4-lagre", bild(153, 160, 151, 168, visare::LAGRE, 0, 4, visare::VANLIGT)},
      {"5-mycket-lagre", bild(134, 142, 132, 168, visare::MYCKET_LAGRE, 0, 9, visare::VANLIGT)},
      {"6-hogre-ostadig", bild(190, 230, 188, 168, visare::HOGRE, 1, 5, visare::VANLIGT)},
      {"7-klipper", bild(352, 360, 340, -1, visare::INGEN_REFERENS, 0, 0, visare::KLIPPER)},
      {"8-inga-data", bild(0, 0, 0, -1, visare::INGEN_REFERENS, 0, 0, visare::INGA_DATA)},
  };
  visare::start();
  for (const auto &bi : bilder) {
    visare::visa(bi.b);
    auto b = helBild();
    // Det som ligger utanför den runda skärmen syns inte på kortet. Grått i bilden.
    for (int y = 0; y < HOJD; ++y)
      for (int x = 0; x < BREDD; ++x)
        if (radie(x, y) > 206.0) b[static_cast<size_t>(y) * BREDD + x] = visare::rgb(70, 70, 70);
    kolla(skrivPpm(ut + "/skarm-" + bi.namn + ".ppm", b), "skriver %s", bi.namn);
  }
  printf("Bilder skrivna i %s.\n", ut.c_str());
}

}  // namespace

int main(int argc, char **argv) {
  visare::start();
  provSkala();
  provVinkel();
  provBagen();
  provRadForRad();
  provBildAv();
  if (argc > 1) skrivBilder(argv[1]);
  printf("\n%d kontroller, %d fel.\n", kontroller, fel);
  return fel == 0 ? 0 : 1;
}
