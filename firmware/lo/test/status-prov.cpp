// Prov på datorn för status: statusringen och texten ovanpå ansiktet.
//
// Del 1: valet av ring ur lägena, och fyllnaden.
// Del 2: texterna ryms, med alla tre typsnitten. Rad två har 216 till 227
//        punkter i den lilla storleken.
// Del 3: ringen punkt för punkt: av rör inget, full har ringens färg, delvis
//        fylld har den fyllda färgen medurs från toppen och den matta efter.
// Del 4: ansiktet i rörelse med ringar och fyllnader som byts. Bara de rader
//        som status::samla ger ritas, i band om 20, och skärmen jämförs efter
//        varje bild med en hel omritning. En liten ändring av fyllnaden ska
//        bara rita om ett fåtal rader.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ansikte.h"
#include "status.h"
#include "text.h"
#include "typsnitt.h"

namespace {

constexpr int B = status::BREDD, H = status::HOJD, BAND = 20;
uint16_t skarm[B * H], hel[B * H], buf[B * BAND];

int fel = 0, kontroller = 0;

void kolla(bool villkor, const char *text) {
  ++kontroller;
  if (!villkor) {
    ++fel;
    printf("  FEL: %s\n", text);
  }
}

void rubrik(const char *text, int fore) { printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", text); }

uint32_t fro = 4242u;
float slump() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}
int slumpTal(int n) { return (int)(slump() * (float)n) % n; }

// Del 1 ----------------------------------------------------------------------

void del1() {
  printf("Del 1: valet av ring\n");
  int fore = fel;
  for (int i = 0; i < 16; ++i) {
    status::Lage l;
    l.sakert = (i & 1) != 0;
    l.vantar = (i & 2) != 0;
    l.backar = (i & 4) != 0;
    l.tarEmot = (i & 8) != 0;
    status::Ring vantat = l.tarEmot ? status::TAR_EMOT
                          : l.backar ? status::BACKAR
                          : l.sakert ? status::SAKERT
                          : l.vantar ? status::VANTAR
                                     : status::AV;
    kolla(status::valj(l) == vantat, "fel ring för en kombination av lägen");
  }
  rubrik("alla 16 kombinationer: tar emot, backar, säkert läge, väntar, av", fore);

  fore = fel;
  kolla(status::andel(0, 0) == 0, "totalt 0 ska ge 0");
  kolla(status::andel(5, 0) == 0, "totalt 0 ska ge 0");
  kolla(status::andel(0, 100) == 0, "inget klart ska ge 0");
  kolla(status::andel(50, 100) == status::FULL / 2, "hälften ska ge FULL / 2");
  kolla(status::andel(100, 100) == status::FULL, "allt ska ge FULL");
  kolla(status::andel(200, 100) == status::FULL, "mer än allt ska ge FULL");
  kolla(status::andel(4000000000u, 4100000000u) < status::FULL, "stora tal ska inte slå runt");
  rubrik("fyllnaden ur klart och totalt, också stora tal", fore);

  fore = fel;
  for (int r = 0; r < status::ANTAL_RINGAR; ++r) {
    status::Ring ring = (status::Ring)r;
    bool av = ring == status::AV;
    kolla(av == (status::rubrik(ring)[0] == 0), "bara ringen av ska sakna rubrik");
    kolla(av == (status::rad2(ring)[0] == 0), "bara ringen av ska sakna rad två");
    kolla(av || status::farg(ring) != 0, "en ring som är på ska ha en färg");
    kolla(av || status::matt(ring) != status::farg(ring), "den matta delen ska skilja sig från den fyllda");
  }
  kolla(status::farg(status::SAKERT) == text::rgb(0xF1, 0xB7, 0x3A), "säkert läge ska vara statusgult ur DR10");
  rubrik("varje ring utom av har färg och två rader text, säkert läge är gult", fore);
}

// Del 2 ----------------------------------------------------------------------

void del2() {
  printf("Del 2: texterna ryms\n");
  int fore = fel;
  for (int k = 0; k < typsnitt::ANTAL_KANDIDATER; ++k) {
    const typsnitt::Kandidat &kd = typsnitt::KANDIDATER[k];
    float plats2 = status::plats(*kd.liten, status::BASLINJE_RAD2);
    float plats1 = status::plats(*kd.stor, status::BASLINJE_RUBRIK);
    float langst2 = 0.0f, langst1 = 0.0f;
    for (int r = 1; r < status::ANTAL_RINGAR; ++r) {
      status::Ring ring = (status::Ring)r;
      float b1 = text::bredd(*kd.stor, status::rubrik(ring));
      float b2 = text::bredd(*kd.liten, status::rad2(ring));
      if (b1 > langst1) langst1 = b1;
      if (b2 > langst2) langst2 = b2;
      char text[160];
      snprintf(text, sizeof(text), "%s: \"%s\" / \"%s\" ryms inte (%.0f av %.0f, %.0f av %.0f)", kd.namn,
               status::rubrik(ring), status::rad2(ring), (double)b1, (double)plats1, (double)b2, (double)plats2);
      kolla(status::ryms(ring, k), text);

      // Samma sak med skylten, som mäter teckenrutornas hörn mot cirkeln.
      text::Skylt s;
      s.lagg(*kd.stor, status::rubrik(ring), 206, status::BASLINJE_RUBRIK, text::MITTEN, 0xFFFF);
      s.lagg(*kd.liten, status::rad2(ring), 206, status::BASLINJE_RAD2, text::MITTEN, 0xFFFF);
      kolla(s.ryms(), text);
      int x0, y0, x1, y1;
      kolla(s.ruta(0, &x0, &y0, &x1, &y1) && y0 > 250, "rubriken ska börja under ögonen (rad 242 i text-test)");
      int ax0, ay0, ax1, ay1;
      kolla(s.ruta(1, &ax0, &ay0, &ax1, &ay1) && ay0 >= y1 - 2, "rad två ska inte gå in i rubriken");
    }
    kolla(plats2 > 200.0f && plats2 < 250.0f, "rad två ska ha drygt 200 punkter");
    printf("       %-27s rad två: plats %.0f, längsta %.0f.  rubrik: plats %.0f, längsta %.0f\n", kd.namn,
           (double)plats2, (double)langst2, (double)plats1, (double)langst1);
  }
  rubrik("alla texter ryms med alla tre typsnitten, under ögonen och innanför cirkeln", fore);

  // Kontrollen fungerar: en för lång text ryms inte.
  fore = fel;
  for (int k = 0; k < typsnitt::ANTAL_KANDIDATER; ++k) {
    const typsnitt::Kandidat &kd = typsnitt::KANDIDATER[k];
    kolla(text::bredd(*kd.liten, "Väntar på ny version") > status::plats(*kd.liten, status::BASLINJE_RAD2),
          "\"Väntar på ny version\" ska inte rymmas på rad två (som i text-test)");
  }
  kolla(!status::ryms(status::SAKERT, 7), "ett typsnitt som inte finns ska inte rymmas");
  rubrik("en för lång rad två upptäcks", fore);
}

// Del 3 ----------------------------------------------------------------------

constexpr uint16_t BOTTEN = 0x1234;

void fyll(uint16_t c) {
  for (int i = 0; i < B * H; ++i) skarm[i] = c;
}

void ritaAllaOvanpa() {
  for (int y = 0; y < H; y += BAND) status::ritaOvanpa(y, (H - y) < BAND ? (H - y) : BAND, skarm + y * B);
}

uint16_t punkt(int x, int y) { return skarm[y * B + x]; }

void del3() {
  printf("Del 3: ringen punkt för punkt\n");
  int fore = fel;
  status::start();
  fyll(BOTTEN);
  ritaAllaOvanpa();
  bool orord = true;
  for (int i = 0; i < B * H; ++i) orord = orord && skarm[i] == BOTTEN;
  kolla(orord, "ringen av ska inte röra en enda bildpunkt");
  rubrik("ringen av: ingen bildpunkt ändras", fore);

  fore = fel;
  status::satt(status::SAKERT);
  fyll(BOTTEN);
  ritaAllaOvanpa();
  const uint16_t gul = status::farg(status::SAKERT);
  // Mitt i ringen: 200 punkter från mitten åt fyra håll.
  kolla(punkt(205, 5) == gul && punkt(205, 406) == gul && punkt(5, 205) == gul && punkt(406, 205) == gul,
        "mitt i ringen ska vara gult rakt upp, ner, vänster och höger");
  kolla(punkt(205, 205) == BOTTEN && punkt(205, 20) == BOTTEN && punkt(0, 0) == BOTTEN,
        "innanför och utanför ringen ska vara orört");
  int gula = 0, andrade = 0;
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < B; ++x) {
      uint16_t c = punkt(x, y);
      if (c == BOTTEN) continue;
      float dx = (float)x + 0.5f - 206.0f, dy = (float)y + 0.5f - 206.0f;
      float d = sqrtf(dx * dx + dy * dy);
      bool text = y >= 250 && y < 370 && d < 184.0f;
      if (!text) {
        ++andrade;
        if (c == gul) ++gula;
        kolla(d > 195.5f && d < 204.5f, "en ändrad bildpunkt utanför ringen och texten");
      }
    }
  float yta = 3.14159265f * (203.5f * 203.5f - 196.5f * 196.5f);
  // Kanten är kantutjämnad: de helt gula är färre än arean, alla ändrade fler.
  kolla(gula < yta && gula > 0.8f * yta && andrade > yta && andrade < 1.2f * yta,
        "ringens gula yta ska stämma med ringens area");
  printf("       säkert läge: %d bildpunkter i ringen, %d helt gula (ringens area %.0f)\n", andrade, gula, (double)yta);
  int texten = 0;
  for (int y = 260; y < 360; ++y)
    for (int x = 30; x < 380; ++x)
      if (punkt(x, y) != BOTTEN) ++texten;
  kolla(texten > 500, "texten ska synas under ögonen");
  rubrik("full ring: gul i hela ringen, inget utanför ringen och texten, texten syns", fore);

  fore = fel;
  status::satt(status::VANTAR, status::FULL * 3 / 8);
  fyll(BOTTEN);
  ritaAllaOvanpa();
  const uint16_t gron = status::farg(status::VANTAR), mattGron = status::matt(status::VANTAR);
  kolla(punkt(250, 12) == gron, "strax medurs om toppen ska vara fylld");
  kolla(punkt(405, 205) == gron, "rakt till höger (en fjärdedel) ska vara fylld");
  kolla(punkt(205, 405) == mattGron, "rakt nedåt (hälften) ska vara matt vid 3/8");
  kolla(punkt(5, 205) == mattGron, "rakt till vänster ska vara matt");
  kolla(punkt(161, 12) == mattGron, "strax moturs om toppen ska vara matt");
  status::satt(status::VANTAR, 0);
  fyll(BOTTEN);
  ritaAllaOvanpa();
  kolla(punkt(250, 12) == mattGron && punkt(405, 205) == mattGron, "fyllnad 0 ska vara matt överallt");
  status::satt(status::VANTAR, status::FULL);
  fyll(BOTTEN);
  ritaAllaOvanpa();
  kolla(punkt(161, 12) == gron && punkt(5, 205) == gron, "full fyllnad ska vara fylld överallt");
  rubrik("delvis fylld: fylld medurs från toppen, matt efter, 0 och FULL hela", fore);
}

// Del 4 ----------------------------------------------------------------------

struct Rakning {
  long bilder = 0, rader = 0, maxRader = 0, felBilder = 0;
};

// Ritar raderna som samla ger, i band, och jämför med en hel omritning.
int ritaOchJamfor(Rakning &r) {
  status::samla();
  int y0 = 0, n = 0, summa = 0;
  while (status::nastaBand(BAND, &y0, &n)) {
    status::ritaRader(y0, n, buf);
    memcpy(skarm + y0 * B, buf, sizeof(uint16_t) * B * n);
    summa += n;
    if (n > BAND) ++r.felBilder;
  }
  for (int y = 0; y < H; y += BAND) status::ritaRader(y, (H - y) < BAND ? (H - y) : BAND, hel + y * B);
  if (memcmp(skarm, hel, sizeof(skarm)) != 0) {
    if (r.felBilder < 3) {
      int i = 0;
      while (skarm[i] == hel[i]) ++i;
      printf("  Bild %ld: skärmen skiljer sig från en hel omritning på rad %d (ring %s, fylld %u)\n", r.bilder, i / B,
             status::namn(status::ring()), (unsigned)status::fylld());
    }
    ++r.felBilder;
    memcpy(skarm, hel, sizeof(skarm));
  }
  r.bilder += 1;
  r.rader += summa;
  if (summa > r.maxRader) r.maxRader = summa;
  return summa;
}

void del4(int bilder) {
  printf("Del 4: bara ändrade rader, med ansiktet i rörelse\n");
  int fore = fel;
  Rakning r;
  ansikte::start(99u);
  ansikte::allaRader();
  status::start();
  memset(skarm, 0, sizeof(skarm));
  float t = 0.0f;
  for (int i = 0; i < bilder; ++i) {
    float dt = 1.0f / 30.0f;
    t = ansikte::framat(t, dt);
    if (slump() < 0.01f) ansikte::valj(slumpTal(ansikte::antal()), t, slump() < 0.5f);
    if (slump() < 0.01f) ansikte::sattStyrka(slump());
    if (slump() < 0.003f) ansikte::tarar(slump() < 0.5f);
    ansikte::steg(t, dt);

    float s = slump();
    if (s < 0.02f) {
      status::satt((status::Ring)slumpTal(status::ANTAL_RINGAR), (uint16_t)slumpTal(status::FULL + 1));
    } else if (s < 0.30f) {
      // Fyllnaden ändras lite, som när en version väntar på intyg.
      int f = (int)status::fylld() + slumpTal(9) - 2;
      if (f < 0) f = 0;
      if (f > status::FULL) f = status::FULL;
      status::satt(status::ring(), (uint16_t)f);
    } else if (s < 0.33f) {
      status::satt(status::ring(), (uint16_t)slumpTal(status::FULL + 1));   // ett hopp, som en uppdatering
    }
    ritaOchJamfor(r);
  }
  char text[160];
  snprintf(text, sizeof(text), "%ld av %ld bilder skilde sig från en hel omritning", r.felBilder, r.bilder);
  kolla(r.felBilder == 0, text);
  printf("       %ld bilder, rader per bild: snitt %.0f, max %ld\n", r.bilder,
         (double)r.rader / (double)(r.bilder > 0 ? r.bilder : 1), r.maxRader);
  rubrik("samma bild som en hel omritning efter varje bild", fore);

  // En liten ändring av fyllnaden ritar bara bågen. Ansiktet står still.
  fore = fel;
  ansikte::start(5u);
  ansikte::allaRader();
  status::start();
  status::satt(status::VANTAR, 0);
  Rakning r2;
  ritaOchJamfor(r2);   // första bilden: allt
  int vidToppen = 0, vidSidan = 0;
  for (int steg = 1; steg <= 4; ++steg) {   // från 0 till 16 vid toppen
    status::satt(status::VANTAR, (uint16_t)(steg * 4));
    int n = ritaOchJamfor(r2);
    if (n > vidToppen) vidToppen = n;
  }
  status::satt(status::VANTAR, status::FULL / 4 - 4);
  ritaOchJamfor(r2);
  status::satt(status::VANTAR, status::FULL / 4);
  vidSidan = ritaOchJamfor(r2);
  kolla(r2.felBilder == 0, "fyllnaden: skärmen skiljer sig från en hel omritning");
  kolla(vidToppen > 0 && vidToppen <= 16, "ett steg vid toppen ska rita högst 16 rader");
  kolla(vidSidan > 0 && vidSidan <= 30, "ett steg vid sidan ska rita högst 30 rader");
  printf("       ett steg på 4/1024 ritar %d rader vid toppen och %d vid sidan\n", vidToppen, vidSidan);
  rubrik("en liten ändring av fyllnaden ritar bara bågen", fore);

  // Ringen av igen: ansiktet utan ring och text, som en hel omritning av bara ansiktet.
  fore = fel;
  status::satt(status::AV);
  Rakning r3;
  ritaOchJamfor(r3);
  bool lika = true;
  for (int y = 0; y < H; y += BAND) ansikte::ritaRader(y, (H - y) < BAND ? (H - y) : BAND, hel + y * B);
  lika = memcmp(skarm, hel, sizeof(skarm)) == 0;
  kolla(lika && r3.felBilder == 0, "efter ringen av ska skärmen vara bara ansiktet");
  rubrik("ringen av igen: bara ansiktet är kvar", fore);
}

}  // namespace

int main(int argc, char **argv) {
  int bilder = argc > 1 ? atoi(argv[1]) : 3000;
  del1();
  del2();
  del3();
  del4(bilder);
  if (fel == 0) {
    printf("status: alla prov godkända, %d kontroller.\n", kontroller);
    return 0;
  }
  printf("status: %d fel av %d kontroller.\n", fel, kontroller);
  return 1;
}
