// Prov av skydd på datorn.
//
// Del 1: förlopp av omstarter in, läge ut. Varje prov är en följd av starter
//        med orsak och drifttid, och facit är läget efter varje start.
// Del 2: lagringen. Posten, de två platserna och ström som försvinner mitt i
//        en skrivning, vid varje byte.
// Del 3: vakthunden och klockan.
// Del 4: ett långt slumpat förlopp, jämfört start för start med en egen enkel
//        modell av reglerna. Strömmen försvinner då och då mitt i en skrivning.
//
// Bygg och kör: make (i den här mappen). Ett tal efter programnamnet byter
// slumpfrö, ett andra tal antalet starter i del 4.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "../src/skydd.h"

using skydd::Lage;
using skydd::Orsak;

namespace {

constexpr int N = skydd::ANTAL_ORSAKER;
constexpr int LANGD = skydd::POST_LANGD;

int fel = 0;
long kontroller = 0;

void kolla(bool villkor, const char *format, ...) __attribute__((format(printf, 2, 3)));

void kolla(bool villkor, const char *format, ...) {
  ++kontroller;
  if (villkor) return;
  ++fel;
  if (fel > 20) return;   // dränk inte utskriften
  va_list ap;
  va_start(ap, format);
  printf("  FEL: ");
  vprintf(format, ap);
  printf("\n");
  va_end(ap);
}

// Slumptal (xorshift), så att ett fel går att köra om med samma frö.
uint32_t slump = 20261204u;
uint32_t nasta() {
  slump ^= slump << 13;
  slump ^= slump >> 17;
  slump ^= slump << 5;
  return slump;
}
uint32_t under(uint32_t n) { return nasta() % n; }

// Kastas när strömmen försvinner mitt i en skrivning.
struct Stromlos {};

// Hur resten av platsen ser ut när en skrivning avbryts.
enum class Rest { gammal, tom, skrap };

// Lagring i minnet, med två platser. Kan tappa strömmen mitt i en skrivning
// och kan vägra skriva.
struct Minne : skydd::Lagring {
  std::vector<uint8_t> plats[skydd::PLATSER];
  long skrivningar = 0;
  int avbrytOm = -1;        // så många skrivningar till lyckas, sedan försvinner strömmen. -1: aldrig
  int avbrytEfter = 0;      // så många byte hinner skrivas den gången
  Rest rest = Rest::gammal;
  bool vagra = false;
  bool sistaBlevHel = true; // om den avbrutna skrivningen ändå blev en hel post

  int las(int p, uint8_t *data, int storlek) override {
    int n = static_cast<int>(plats[p].size());
    if (n > storlek) return 0;
    if (n > 0) memcpy(data, plats[p].data(), static_cast<size_t>(n));
    return n;
  }

  bool skriv(int p, const uint8_t *data, int langd) override {
    if (vagra) return false;
    if (avbrytOm == 0) {
      avbrytOm = -1;
      std::vector<uint8_t> ny(data, data + avbrytEfter);
      for (int i = avbrytEfter; i < langd; ++i) {
        if (rest == Rest::gammal) {
          if (i < static_cast<int>(plats[p].size())) ny.push_back(plats[p][static_cast<size_t>(i)]);
        } else if (rest == Rest::tom) {
          ny.push_back(0xFF);
        } else {
          ny.push_back(static_cast<uint8_t>(nasta()));
        }
      }
      plats[p] = ny;
      // Hel är posten om alla byte kom med, eller om resten råkade bli rätt
      // ändå. Det händer: en sista byte skräp är rätt en gång av 256.
      sistaBlevHel = static_cast<int>(ny.size()) == langd && memcmp(ny.data(), data, static_cast<size_t>(langd)) == 0;
      if (sistaBlevHel) ++skrivningar;
      throw Stromlos();
    }
    if (avbrytOm > 0) --avbrytOm;
    plats[p].assign(data, data + langd);
    ++skrivningar;
    return true;
  }
};

// Vakthund som bara räknar.
struct Hund : skydd::Vakthund {
  int startad = 0;
  uint32_t tidMs = 0;
  long matad = 0;
  bool starta(uint32_t t) override {
    ++startad;
    tidMs = t;
    return true;
  }
  void mata() override { ++matad; }
};

// Reglerna en gång till, så enkelt det går, utan lagring. Det här är facit.
const bool ONORMAL[N] = {false, false, false, true, true, true, true, true};

struct Facit {
  uint32_t per[N] = {0, 0, 0, 0, 0, 0, 0, 0};
  int rad = 0;
  bool anmald = false;

  // o är orsaken som kortet anger. En omstart från programmet utan anmälan
  // räknas som oanmäld. Anmälan gäller bara nästa start, vad den än blir.
  Lage start(Orsak o) {
    if (o == Orsak::program && !anmald) o = Orsak::oanmald;
    anmald = false;
    per[static_cast<int>(o)] += 1;
    if (ONORMAL[static_cast<int>(o)]) {
      if (rad < 255) rad += 1;
    } else {
      rad = 0;
    }
    return rad >= 3 ? Lage::sakert : Lage::vanligt;
  }
  void minut(Lage l) {
    if (l == Lage::vanligt) rad = 0;
  }
  void nollstall() {
    bool a = anmald;
    *this = Facit();
    anmald = a;
  }
};

bool lika(const skydd::Rakning &r, const Facit &f) {
  if (r.rad != f.rad || (r.anmald != 0) != f.anmald) return false;
  for (int i = 0; i < N; ++i)
    if (r.perOrsak[i] != f.per[i]) return false;
  return true;
}

// En start i ett förlopp: orsak och hur länge programmet sedan går.
struct Start {
  Orsak orsak;
  uint32_t driftMs;
  bool anmalerSist = false;   // programmet anmäler en omstart i slutet av drifttiden
};

constexpr uint32_t S = 1000;

// Kör ett förlopp och svarar läget efter varje start. Slingan går var 20:e
// millisekund, som huvudslingan.
std::vector<Lage> kor(Minne &minne, Hund &hund, const std::vector<Start> &forlopp, uint32_t starttid = 1000) {
  std::vector<Lage> lagen;
  for (const Start &st : forlopp) {
    skydd::Skydd s(minne, hund);
    kolla(!s.servonTillatna(), "servona ska vara spärrade före start()");
    Lage l = s.start(st.orsak, starttid);
    lagen.push_back(l);
    kolla(s.servonTillatna() == (l == Lage::vanligt), "flaggan för servona följer inte läget");
    int minuter = 0;
    for (uint32_t t = 20; t <= st.driftMs; t += 20) {
      if (s.tick(starttid + t)) {
        ++minuter;
        kolla(t >= 60 * S, "minuten kom för tidigt, efter %u ms", static_cast<unsigned>(t));
      }
      kolla(s.lage() == l, "läget ändrades under drift");
    }
    if (st.anmalerSist) kolla(s.anmalOmstart() && s.anmald(), "anmälan gick inte att spara");
    kolla(minuter == (st.driftMs >= 60 * S ? 1 : 0), "minuten kom %d gånger under %u ms", minuter,
          static_cast<unsigned>(st.driftMs));
  }
  return lagen;
}

const char *kort(Lage l) { return l == Lage::vanligt ? "vanligt" : "SÄKERT"; }

// Ett prov i del 1: förloppet och facit, ett läge per start.
void prov(const char *rubrik, const std::vector<Start> &forlopp, const std::vector<Lage> &facit) {
  int fore = fel;
  Minne minne;
  Hund hund;
  std::vector<Lage> fick = kor(minne, hund, forlopp);
  kolla(fick.size() == facit.size(), "fel antal starter i facit");
  for (size_t i = 0; i < fick.size() && i < facit.size(); ++i)
    kolla(fick[i] == facit[i], "start %d (%s): fick %s, väntade %s", static_cast<int>(i + 1),
          skydd::namn(forlopp[i].orsak), kort(fick[i]), kort(facit[i]));
  printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", rubrik);
}

const Lage V = Lage::vanligt;
const Lage SAKERT = Lage::sakert;
const Orsak PA = Orsak::stromPa;
const Orsak PROGRAM = Orsak::program;
const Orsak USB = Orsak::usb;
const Orsak FALL = Orsak::stromfall;
const Orsak HUND = Orsak::vakthund;
const Orsak KRASCH = Orsak::krasch;
const Orsak ANNAT = Orsak::annat;
const Orsak OANMALD = Orsak::oanmald;

void del1() {
  printf("Del 1: förlopp av omstarter in, läge ut\n");

  prov("tre krascher i rad ger säkert läge", {{PA, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}},
       {V, V, V, SAKERT});

  prov("två krascher räcker inte", {{PA, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}}, {V, V, V});

  prov("blandade onormala orsaker räknas ihop", {{FALL, 5 * S}, {HUND, 5 * S}, {ANNAT, 5 * S}}, {V, V, SAKERT});

  prov("en lyckad minut emellan nollställer raden",
       {{KRASCH, 10 * S}, {KRASCH, 61 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}},
       {V, V, V, V, SAKERT});

  prov("59,98 sekunder är inte en minut", {{KRASCH, 59980}, {KRASCH, 59980}, {KRASCH, 59980}}, {V, V, SAKERT});

  prov("60,00 sekunder är en minut", {{KRASCH, 60000}, {KRASCH, 60000}, {KRASCH, 60000}, {KRASCH, 60000}},
       {V, V, V, V});

  prov("urdragen ström räknas inte och bryter raden",
       {{KRASCH, 10 * S}, {KRASCH, 10 * S}, {PA, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}}, {V, V, V, V, V});

  prov("laddaren i och ur tio gånger",
       {{PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S}, {PA, 5 * S},
        {PA, 5 * S}, {PA, 5 * S}},
       {V, V, V, V, V, V, V, V, V, V});

  prov("anmäld omstart efter uppdatering räknas inte och bryter raden",
       {{KRASCH, 10 * S}, {KRASCH, 10 * S, true}, {PROGRAM, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}},
       {V, V, V, V, V});

  prov("tre oanmälda omstarter från programmet inom en minut ger säkert läge",
       {{PA, 10 * S}, {PROGRAM, 10 * S}, {PROGRAM, 10 * S}, {PROGRAM, 10 * S}}, {V, V, V, SAKERT});

  prov("anmälda omstarter från programmet räknas inte",
       {{PA, 10 * S, true}, {PROGRAM, 10 * S, true}, {PROGRAM, 10 * S, true}, {PROGRAM, 10 * S, true}, {PROGRAM, 10 * S}},
       {V, V, V, V, V});

  prov("anmälan gäller en omstart: de tre oanmälda efter den räknas",
       {{KRASCH, 5 * S}, {KRASCH, 5 * S, true}, {PROGRAM, 5 * S}, {PROGRAM, 5 * S}, {PROGRAM, 5 * S}, {PROGRAM, 5 * S}},
       {V, V, V, V, V, SAKERT});

  prov("anmälan, urdragen ström, sedan en oanmäld omstart: den räknas",
       {{KRASCH, 5 * S}, {KRASCH, 5 * S, true}, {PA, 5 * S}, {PROGRAM, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 5 * S}},
       {V, V, V, V, V, SAKERT});

  prov("anmälan följd av en krasch: kraschen räknas, anmälan ursäktar inget senare",
       {{PA, 5 * S, true}, {KRASCH, 5 * S}, {PROGRAM, 5 * S}, {PROGRAM, 5 * S}}, {V, V, V, SAKERT});

  prov("flashning via USB räknas inte och bryter raden",
       {{KRASCH, 10 * S}, {KRASCH, 10 * S}, {USB, 10 * S}, {KRASCH, 10 * S}, {KRASCH, 10 * S}}, {V, V, V, V, V});

  prov("ett strömfall som hann räknas när laddaren drogs ur",
       {{KRASCH, 10 * S}, {KRASCH, 10 * S}, {FALL, 0}, {PA, 10 * S}, {KRASCH, 10 * S}}, {V, V, SAKERT, V, V});

  prov("säkert läge sitter kvar efter tio minuter och en krasch till",
       {{KRASCH, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 600 * S}, {KRASCH, 600 * S}, {HUND, 5 * S}},
       {V, V, SAKERT, SAKERT, SAKERT});

  prov("ur säkert läge: laddaren ur och i", {{KRASCH, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 5 * S}, {PA, 5 * S}, {KRASCH, 5 * S}},
       {V, V, SAKERT, V, V});

  prov("ur säkert läge: uppdatering via nätet och omstart",
       {{KRASCH, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 90 * S, true}, {PROGRAM, 90 * S}, {KRASCH, 5 * S}},
       {V, V, SAKERT, V, V});

  prov("ur säkert läge: flashning via USB", {{KRASCH, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 5 * S}, {USB, 5 * S}},
       {V, V, SAKERT, V});

  // Kommandot nollställ i säkert läge: läget står kvar tills nästa start.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{KRASCH, 5 * S}, {KRASCH, 5 * S}});
    skydd::Skydd s(minne, hund);
    kolla(s.start(KRASCH, 0) == SAKERT, "tredje kraschen gav inte säkert läge");
    kolla(s.radForeStart() == 2 && s.rad() == 3, "raden: före %d, efter %d", s.radForeStart(), s.rad());
    s.nollstall();
    kolla(s.lage() == SAKERT && !s.servonTillatna(), "nollställningen bytte läge under drift");
    kolla(s.rad() == 0 && s.starter() == 0, "nollställningen nollställde inte");
    skydd::Skydd s2(minne, hund);
    kolla(s2.start(KRASCH, 0) == V, "efter nollställning och en krasch: inte vanligt läge");
    kolla(s2.rad() == 1 && s2.starter() == 1 && s2.onormala() == 1, "räknarna efter nollställning");
    printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", "ur säkert läge: nollställ och starta om");
  }

  // Räknarna per orsak efter ett känt förlopp.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{PA, 70 * S}, {KRASCH, 5 * S}, {HUND, 70 * S}, {FALL, 5 * S, true}, {PROGRAM, 5 * S}, {USB, 5 * S},
                      {PA, 5 * S}, {ANNAT, 5 * S}, {PROGRAM, 5 * S}, {KRASCH, 5 * S}});
    skydd::Skydd s(minne, hund);
    s.start(PA, 0);
    const uint32_t vantat[N] = {3, 1, 1, 1, 1, 2, 1, 1};
    for (int i = 0; i < N; ++i)
      kolla(s.rakning().perOrsak[i] == vantat[i], "%s: %u, väntade %u", skydd::namn(static_cast<Orsak>(i)),
            static_cast<unsigned>(s.rakning().perOrsak[i]), static_cast<unsigned>(vantat[i]));
    kolla(s.starter() == 11 && s.onormala() == 6, "summor: %u starter, %u onormala", static_cast<unsigned>(s.starter()),
          static_cast<unsigned>(s.onormala()));
    kolla(s.orsak() == PA && s.rad() == 0, "orsak och rad efter sista starten");
    printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", "räknarna per orsak efter elva starter, en oanmäld");
  }

  // Vilka orsaker som är onormala, mot en egen tabell.
  {
    int fore = fel;
    for (int i = 0; i < N; ++i)
      kolla(skydd::onormal(static_cast<Orsak>(i)) == ONORMAL[i], "onormal(%s) stämmer inte",
            skydd::namn(static_cast<Orsak>(i)));
    kolla(skydd::onormal(static_cast<Orsak>(200)), "en orsak utanför listan ska vara onormal");
    printf("  %-4s %s\n", fel == fore ? "ok" : "FEL",
           "onormala: strömfall, vakthund, krasch, annat, oanmäld. Vanliga: ström på, anmäld från programmet, USB");
  }

  // ESP-IDF:s orsaker, i ordningen i esp_reset_reason_t (ESP-IDF 5.3.2).
  {
    int fore = fel;
    struct Rad {
      int kod;
      const char *idf;
      Orsak orsak;
    };
    const Rad tabell[] = {
        {0, "UNKNOWN", Orsak::annat},      {1, "POWERON", PA},
        {2, "EXT", PA},                    {3, "SW", Orsak::program},
        {4, "PANIC", Orsak::krasch},       {5, "INT_WDT", Orsak::vakthund},
        {6, "TASK_WDT", Orsak::vakthund},  {7, "WDT", Orsak::vakthund},
        {8, "DEEPSLEEP", Orsak::program},  {9, "BROWNOUT", Orsak::stromfall},
        {10, "SDIO", Orsak::annat},        {11, "USB", Orsak::usb},
        {12, "JTAG", Orsak::usb},          {13, "EFUSE", Orsak::annat},
        {14, "PWR_GLITCH", Orsak::stromfall}, {15, "CPU_LOCKUP", Orsak::krasch},
        {16, "(okänd)", Orsak::annat},     {-1, "(okänd)", Orsak::annat},
    };
    for (const Rad &r : tabell)
      kolla(skydd::orsakUrKod(r.kod) == r.orsak, "ESP_RST_%s (%d) ska bli %s, blev %s", r.idf, r.kod,
            skydd::namn(r.orsak), skydd::namn(skydd::orsakUrKod(r.kod)));
    // Det som granskningen kräver: strömmen ur och i, uppdateringen och
    // flashningen räknas inte. Vakthund, krasch och strömfall räknas.
    kolla(!skydd::onormal(skydd::orsakUrKod(1)) && !skydd::onormal(skydd::orsakUrKod(3)) &&
              !skydd::onormal(skydd::orsakUrKod(11)),
          "POWERON, SW och USB ska vara vanliga");
    kolla(skydd::onormal(skydd::orsakUrKod(4)) && skydd::onormal(skydd::orsakUrKod(6)) &&
              skydd::onormal(skydd::orsakUrKod(9)),
          "PANIC, TASK_WDT och BROWNOUT ska vara onormala");
    printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", "ESP-IDF:s 16 orsaker och två okända tal översätts rätt");
  }
}

// CRC-32 med tabell, skriven för provet. Modulen räknar bit för bit.
uint32_t crcFacit(const uint8_t *d, int n) {
  static uint32_t tabell[256];
  static bool klar = false;
  if (!klar) {
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      tabell[i] = c;
    }
    klar = true;
  }
  uint32_t c = 0xFFFFFFFFu;
  for (int i = 0; i < n; ++i) c = tabell[(c ^ d[i]) & 0xFFu] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}

void del2() {
  printf("Del 2: lagringen\n");

  // Posten: fram och tillbaka, kontrollsumman och varje enskild bit.
  {
    int fore = fel;
    skydd::Rakning r = {{1, 22, 333, 4444, 55555, 666666, 0xFFFFFFFFu, 7}, 2, 1};
    uint8_t post[LANGD];
    skydd::packa(r, 0x01020304u, post);
    skydd::Rakning ut = {};
    uint32_t nummer = 0;
    kolla(skydd::packaUpp(post, LANGD, &ut, &nummer), "en hel post gick inte att läsa");
    kolla(nummer == 0x01020304u && ut.rad == 2 && ut.anmald == 1 && memcmp(ut.perOrsak, r.perOrsak, sizeof(r.perOrsak)) == 0,
          "posten ändrades på vägen");
    kolla(memcmp(post, "LoSk", 4) == 0 && post[4] == 2 && post[6] == 1, "postens huvud och anmälan");
    uint32_t crc = static_cast<uint32_t>(post[44]) | (static_cast<uint32_t>(post[45]) << 8) |
                   (static_cast<uint32_t>(post[46]) << 16) | (static_cast<uint32_t>(post[47]) << 24);
    kolla(crc == crcFacit(post, 44), "kontrollsumman är inte CRC-32");
    const uint8_t prov9[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    kolla(crcFacit(prov9, 9) == 0xCBF43926u, "provets egen CRC-32 är fel");
    int oupptackta = 0;
    for (int bit = 0; bit < LANGD * 8; ++bit) {
      uint8_t kopia[LANGD];
      memcpy(kopia, post, LANGD);
      kopia[bit / 8] ^= static_cast<uint8_t>(1u << (bit % 8));
      if (skydd::packaUpp(kopia, LANGD, &ut, &nummer)) ++oupptackta;
    }
    kolla(oupptackta == 0, "%d av %d ändrade bitar upptäcktes inte", oupptackta, LANGD * 8);
    kolla(!skydd::packaUpp(post, LANGD - 1, &ut, &nummer), "en för kort post godtogs");
    printf("  %-4s posten: fram och tillbaka, CRC-32, %d ändrade bitar upptäckta av %d\n", fel == fore ? "ok" : "FEL",
           LANGD * 8 - oupptackta, LANGD * 8);
  }

  // Tom lagring, och platserna används växelvis.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(PA, 0) == V && s.lastaPoster() == 0 && s.starter() == 1, "start med tom lagring");
    }
    kolla(minne.plats[0].size() == static_cast<size_t>(LANGD) && minne.plats[1].empty(), "första posten ska hamna på plats 0");
    {
      skydd::Skydd s(minne, hund);
      s.start(KRASCH, 0);
      kolla(s.lastaPoster() == 1, "en post väntades");
    }
    kolla(minne.plats[1].size() == static_cast<size_t>(LANGD), "andra posten ska hamna på plats 1");
    std::vector<uint8_t> ettan = minne.plats[1];
    {
      skydd::Skydd s(minne, hund);
      s.start(KRASCH, 0);
      kolla(s.lastaPoster() == 2 && s.lopnummer() == 3, "två poster och löpnummer 3 väntades");
    }
    kolla(minne.plats[1] == ettan, "tredje posten skrev över den nyaste");
    printf("  %-4s tom lagring ger noll, och platserna skrivs växelvis\n", fel == fore ? "ok" : "FEL");
  }

  // Strömmen försvinner mitt i en skrivning: vid varje byte, med tre sorters
  // rest, i både startens skrivning och minutens.
  {
    int fore = fel;
    long fall = 0, gamla = 0, nya = 0;
    const Rest rester[3] = {Rest::gammal, Rest::tom, Rest::skrap};
    for (int vilken = 0; vilken < 2; ++vilken) {       // 0: startens skrivning, 1: minutens
      for (int r = 0; r < 3; ++r) {
        for (int byte = 0; byte <= LANGD; ++byte) {
          Minne minne;
          Hund hund;
          // Före: tre starter, raden är 1.
          kor(minne, hund, {{PA, 70 * S}, {USB, 5 * S}, {KRASCH, 5 * S}});
          Facit foreF;
          foreF.per[0] = 1;
          foreF.per[2] = 1;
          foreF.per[5] = 1;
          foreF.rad = 1;
          Facit efterF = foreF;
          if (vilken == 0) {
            efterF.start(HUND);          // den avbrutna skrivningen är startens
          } else {
            foreF.start(HUND);           // startens skrivning lyckas ...
            efterF = foreF;
            efterF.rad = 0;              // ... och minutens avbryts
          }
          minne.avbrytOm = vilken;
          minne.avbrytEfter = byte;
          minne.rest = rester[r];
          bool stromlos = false;
          try {
            skydd::Skydd s(minne, hund);
            s.start(HUND, 0);
            for (uint32_t t = 20; t <= 61 * S; t += 20) s.tick(t);
          } catch (const Stromlos &) {
            stromlos = true;
          }
          kolla(stromlos, "strömmen försvann aldrig (skrivning %d, byte %d)", vilken, byte);
          ++fall;
          // Nästa start läser lagringen. Den ska ge läget före eller efter
          // den avbrutna skrivningen, aldrig något annat. Starten räknas som
          // en krasch här, så att raden skiljer de två lägena åt.
          skydd::Skydd s(minne, hund);
          s.start(KRASCH, 0);
          Facit f1 = foreF, f2 = efterF;
          f1.start(KRASCH);
          f2.start(KRASCH);
          kolla(!lika(s.rakning(), f1) || !lika(s.rakning(), f2), "provet skiljer inte gammalt från nytt");
          bool varGammal = lika(s.rakning(), f1), varNy = lika(s.rakning(), f2);
          kolla(varGammal || varNy, "skrivning %d avbruten vid byte %d: varken gammalt eller nytt läge", vilken, byte);
          kolla(byte < LANGD || minne.sistaBlevHel, "en hel skrivning räknades inte som hel");
          kolla(minne.sistaBlevHel ? varNy : varGammal, "skrivning %d avbruten vid byte %d: %s", vilken, byte,
                minne.sistaBlevHel ? "den hela posten kom inte med" : "den halva posten togs för hel");
          if (varGammal) ++gamla;
          if (varNy) ++nya;
        }
      }
    }
    printf("  %-4s strömmen försvinner mitt i en skrivning: %ld fall, %ld gav det gamla läget och %ld det nya\n",
           fel == fore ? "ok" : "FEL", fall, gamla, nya);
  }

  // Strömmen försvinner mellan två skrivningar: efter startens, före minutens.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    std::vector<Lage> l = kor(minne, hund, {{KRASCH, 59 * S}, {KRASCH, 59 * S}, {PA, 59 * S}, {KRASCH, 59 * S},
                                           {KRASCH, 59 * S}, {KRASCH, 59 * S}});
    kolla(l.back() == SAKERT, "tre krascher utan minutens skrivning emellan ska ge säkert läge");
    kolla(minne.skrivningar == 6, "%ld skrivningar, väntade 6", minne.skrivningar);
    printf("  %-4s strömmen försvinner mellan startens och minutens skrivning: raden står kvar\n",
           fel == fore ? "ok" : "FEL");
  }

  // En plats är trasig, sedan båda.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{PA, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 5 * S}});   // löpnummer 3 på plats 0, 2 på plats 1
    minne.plats[0][20] ^= 0x40;                                          // den nyaste går sönder
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(KRASCH, 0) == V, "med den nyaste posten trasig ska den äldre gälla");
      kolla(s.lastaPoster() == 1 && s.rad() == 2 && s.starter() == 3, "den äldre posten plus en start väntades");
    }
    minne.plats[0].assign(static_cast<size_t>(LANGD), 0xFF);
    minne.plats[1].assign(7, 0x00);
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(KRASCH, 0) == V && s.lastaPoster() == 0 && s.starter() == 1 && s.rad() == 1,
            "med båda platserna trasiga ska räkningen börja om");
      kolla(!s.lagringsfel(), "trasiga poster är inte ett skrivfel");
    }
    printf("  %-4s en trasig plats ger den andra, två trasiga ger noll\n", fel == fore ? "ok" : "FEL");
  }

  // Lagringen vägrar skriva.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{KRASCH, 5 * S}, {KRASCH, 5 * S}});
    minne.vagra = true;
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(KRASCH, 0) == SAKERT, "läget ska bestämmas också när sparningen misslyckas");
      kolla(s.lagringsfel(), "skrivfelet märktes inte");
    }
    minne.vagra = false;
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(KRASCH, 0) == SAKERT && !s.lagringsfel() && s.starter() == 3, "start efter ett skrivfel");
    }
    printf("  %-4s lagringen vägrar skriva: läget bestäms ändå, och felet syns\n", fel == fore ? "ok" : "FEL");
  }

  // Anmälan: strömmen försvinner mitt i anmälans skrivning, vid varje byte och
  // med tre sorters rest. Räknarna ska vara hela, och nästa start (ström på)
  // raderar anmälan, så att en oanmäld omstart efter den räknas.
  {
    int fore = fel, fall = 0, hann = 0;
    const Rest rester3[3] = {Rest::gammal, Rest::tom, Rest::skrap};
    for (int r = 0; r < 3; ++r) {
      for (int byte = 0; byte <= LANGD; ++byte) {
        Minne minne;
        Hund hund;
        kor(minne, hund, {{PA, 5 * S}, {KRASCH, 5 * S}});
        minne.avbrytOm = 1;   // startens skrivning lyckas, anmälans avbryts
        minne.avbrytEfter = byte;
        minne.rest = rester3[r];
        bool hel = false;
        try {
          skydd::Skydd s(minne, hund);
          s.start(KRASCH, 0);
          s.anmalOmstart();
          kolla(false, "byte %d: strömmen försvann inte", byte);
        } catch (const Stromlos &) {
          hel = minne.sistaBlevHel;
        }
        ++fall;
        if (hel) ++hann;
        skydd::Skydd s1(minne, hund);
        kolla(s1.start(PA, 0) == V && s1.anmaldVidStart() == hel, "byte %d: anmälan vid start", byte);
        kolla(s1.starter() == 4 && s1.rakning().perOrsak[5] == 2, "byte %d: räknarna efter avbrottet", byte);
        skydd::Skydd s2(minne, hund);
        s2.start(PROGRAM, 0);
        kolla(s2.orsak() == OANMALD && s2.rad() == 1 && !s2.anmaldVidStart(), "byte %d: gammal anmälan ursäktade", byte);
      }
    }
    printf("  %-4s strömmen försvinner mitt i en anmälan: %d fall, %d hann bli hela, ingen ursäktade något senare\n",
           fel == fore ? "ok" : "FEL", fall, hann);
  }

  // Anmälan som inte går att spara, och en anmälan som ångras.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    {
      skydd::Skydd s(minne, hund);
      s.start(PA, 0);
      minne.vagra = true;
      kolla(!s.anmalOmstart(), "en anmälan som inte sparades ska svara false");
      minne.vagra = false;
    }
    {
      skydd::Skydd s(minne, hund);
      s.start(PROGRAM, 0);
      kolla(s.orsak() == OANMALD && s.rad() == 1, "omstarten efter en anmälan som inte sparades ska räknas");
      kolla(s.anmalOmstart(), "anmälan");
      s.angraOmstart();
      kolla(!s.anmald(), "ångrad anmälan står kvar");
    }
    {
      skydd::Skydd s(minne, hund);
      s.start(PROGRAM, 0);
      kolla(s.orsak() == OANMALD && s.rad() == 2, "en ångrad anmälan ursäktade omstarten");
    }
    {
      skydd::Skydd s(minne, hund);
      kolla(!s.anmalOmstart(), "anmälan före start() ska vägras");
    }
    printf("  %-4s anmälan som inte sparas eller ångras ursäktar inget\n", fel == fore ? "ok" : "FEL");
  }

  // Räknarna stannar på sitt högsta värde i stället för att börja om.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    skydd::Rakning r = {{0xFFFFFFFFu, 0, 0, 0, 0, 0xFFFFFFFFu, 0, 0}, 255, 0};
    uint8_t post[LANGD];
    skydd::packa(r, 9, post);
    minne.plats[0].assign(post, post + LANGD);
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(KRASCH, 0) == SAKERT && s.rad() == 255 && s.rakning().perOrsak[5] == 0xFFFFFFFFu,
            "raden eller kraschräknaren slog runt");
      kolla(s.starter() == 0xFFFFFFFFu && s.onormala() == 0xFFFFFFFFu, "summorna slog runt");
    }
    {
      skydd::Skydd s(minne, hund);
      kolla(s.start(PA, 0) == V && s.rakning().perOrsak[0] == 0xFFFFFFFFu, "räknaren för ström på slog runt");
    }
    printf("  %-4s fulla räknare står kvar på högsta värdet\n", fel == fore ? "ok" : "FEL");
  }

  // Slitaget: hur många skrivningar en start kostar.
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{PA, 600 * S}});
    kolla(minne.skrivningar == 1, "vanlig start, tio minuter: %ld skrivningar, väntade 1", minne.skrivningar);
    kor(minne, hund, {{KRASCH, 600 * S}});
    kolla(minne.skrivningar == 3, "krasch och sedan en minut: %ld skrivningar, väntade 3", minne.skrivningar);
    kor(minne, hund, {{KRASCH, 5 * S}, {KRASCH, 5 * S}, {KRASCH, 600 * S}});
    kolla(minne.skrivningar == 6, "säkert läge i tio minuter ska inte skriva mer än starten: %ld", minne.skrivningar);
    printf("  %-4s en start skriver en post, och en till efter en minut bara om raden inte var noll\n",
           fel == fore ? "ok" : "FEL");
  }
}

void del3() {
  printf("Del 3: vakthunden och klockan\n");

  {
    int fore = fel;
    Minne minne;
    Hund hund;
    skydd::Skydd s(minne, hund);
    kolla(hund.startad == 0, "vakthunden startade före start()");
    s.start(PA, 5000);
    kolla(hund.startad == 1 && hund.tidMs == 5000, "vakthunden: startad %d gånger med %u ms", hund.startad,
          static_cast<unsigned>(hund.tidMs));
    kolla(skydd::VAKTHUND_MS == 5000, "vakthundens tid ska vara 5 sekunder");
    long fore2 = hund.matad;
    for (uint32_t t = 20; t <= 120 * S; t += 20) s.tick(5000 + t);
    kolla(hund.matad - fore2 == 6000, "vakthunden matades %ld gånger på 6000 varv", hund.matad - fore2);
    s.mata();
    kolla(hund.matad - fore2 == 6001, "mata() matade inte");
    printf("  %-4s vakthunden startas med 5000 ms och matas varje varv, också efter minuten\n",
           fel == fore ? "ok" : "FEL");
  }

  // Klockan slår runt efter 49,7 dygn. Minuten ska ändå komma efter 60 sekunder.
  {
    int fore = fel;
    const uint32_t starter[4] = {0u, 0xFFFFFFFFu - 30000u, 0xFFFFFFFFu, 0x80000000u - 100u};
    for (uint32_t t0 : starter) {
      Minne minne;
      Hund hund;
      kor(minne, hund, {{KRASCH, 5 * S}}, t0);
      skydd::Skydd s(minne, hund);
      s.start(KRASCH, t0);
      uint32_t kom = 0;
      for (uint32_t t = 20; t <= 200 * S; t += 20)
        if (s.tick(t0 + t)) kom = t;
      kolla(kom == 60000, "start vid %u: minuten kom efter %u ms", static_cast<unsigned>(t0), static_cast<unsigned>(kom));
      kolla(s.rad() == 0 && s.minutenKlar(), "raden nollställdes inte");
    }
    printf("  %-4s minuten kommer efter 60 000 ms också när klockan slår runt\n", fel == fore ? "ok" : "FEL");
  }

  // Ett glest varv: slingan står still över minutgränsen (till exempel under en uppdatering).
  {
    int fore = fel;
    Minne minne;
    Hund hund;
    kor(minne, hund, {{KRASCH, 5 * S}});
    skydd::Skydd s(minne, hund);
    s.start(KRASCH, 0);
    kolla(!s.tick(59999), "minuten kom för tidigt");
    kolla(s.tick(95000) && s.rad() == 0, "minuten ska komma vid första varvet efter gränsen");
    kolla(!s.tick(95020) && !s.tick(4000000000u), "minuten kom två gånger");
    printf("  %-4s minuten kommer en gång, vid första varvet efter gränsen\n", fel == fore ? "ok" : "FEL");
  }
}

// Del 4. Varje start: slumpad orsak, slumpad drifttid och slumpade varv.
// Ibland nollställs räknarna, ibland försvinner strömmen mitt i en skrivning.
// Facit följer det som ska stå i lagringen.
void del4(long antalStarter) {
  printf("Del 4: %ld slumpade starter mot facit\n", antalStarter);
  int fore = fel;
  Minne minne;
  Hund hund;
  Facit facit;                     // det som ska stå i lagringen
  long perOrsak[N] = {0, 0, 0, 0, 0, 0, 0, 0};
  long anmalda = 0, angrade = 0;
  long sakra = 0, tillSakert = 0, minuter = 0, nollstallda = 0, stromlosa = 0, halva = 0, hela = 0;
  long varv = 0, maxSkrivPerStart = 0;
  bool forraStromlos = false;
  Lage forraLage = V;
  const Rest rester[3] = {Rest::gammal, Rest::tom, Rest::skrap};
  // Vikter för orsaken som kortet anger: ström på, programmet, USB, strömfall,
  // vakthund, krasch, annat. Oanmäld anger kortet aldrig: den är programmet
  // utan anmälan.
  const uint32_t vikt[N] = {20, 14, 5, 20, 16, 20, 5, 0};

  for (long nr = 0; nr < antalStarter; ++nr) {
    Orsak orsak = PA;
    if (!forraStromlos) {            // efter ett strömavbrott är nästa start alltid ström på
      uint32_t v = under(100), summa = 0;
      for (int i = 0; i < N; ++i) {
        summa += vikt[i];
        if (v < summa) {
          orsak = static_cast<Orsak>(i);
          break;
        }
      }
    }
    forraStromlos = false;
    // Drifttid: hälften under en minut, hälften över. Ibland precis på gränsen.
    uint32_t drift = under(2) ? under(60000) : 60000 + under(240000);
    if (under(50) == 0) drift = 59990 + under(21);
    uint32_t t0 = nasta();           // klockan börjar var som helst, också nära slutet
    bool villNollstalla = under(20000) == 0;
    uint32_t nollstallVid = under(drift + 1);

    long skrivFore = minne.skrivningar;
    minne.avbrytOm = -1;
    if (under(15) == 0) {            // strömmen försvinner i någon av den här startens upp till fyra skrivningar
      minne.avbrytOm = static_cast<int>(under(4));
      minne.avbrytEfter = static_cast<int>(under(LANGD + 1));
      minne.rest = rester[under(3)];
    }

    Facit foreSkrivning = facit;     // läget i lagringen före den skrivning som pågår
    Facit ram = facit;               // läget som modulen ska ha i minnet
    try {
      skydd::Skydd s(minne, hund);
      Orsak vantadOrsak = (orsak == PROGRAM && !ram.anmald) ? OANMALD : orsak;
      Lage vantat = ram.start(orsak);
      Lage l = s.start(orsak, t0);
      facit = ram;
      foreSkrivning = facit;
      perOrsak[static_cast<int>(s.orsak())] += 1;
      kolla(s.orsak() == vantadOrsak, "start %ld: orsaken %s, facit %s", nr, skydd::namn(s.orsak()),
            skydd::namn(vantadOrsak));
      kolla(l == vantat, "start %ld (%s): läget %s, facit %s", nr, skydd::namn(orsak), kort(l), kort(vantat));
      kolla(lika(s.rakning(), facit), "start %ld (%s): räknarna skiljer sig från facit", nr, skydd::namn(orsak));
      kolla(s.servonTillatna() == (l == V), "start %ld: flaggan för servona", nr);
      if (l == SAKERT) {
        ++sakra;
        if (forraLage == V) ++tillSakert;
      }
      forraLage = l;

      bool minutKlar = false, nollstalld = false;
      uint32_t t = 0;
      while (t < drift) {
        t += 1 + under(t < 61000 ? 400 : 20000);
        if (t > drift) t = drift;
        if (villNollstalla && !nollstalld && t >= nollstallVid) {
          nollstalld = true;
          ram.nollstall();
          s.nollstall();
          facit = ram;
          foreSkrivning = facit;
          ++nollstallda;
          kolla(lika(s.rakning(), facit), "start %ld: nollställningen", nr);
        }
        bool skaKomma = !minutKlar && t >= 60000;
        if (skaKomma) ram.minut(l);   // före anropet: skrivningen kan avbrytas därinne
        bool kom = s.tick(t0 + t);
        ++varv;
        kolla(kom == skaKomma, "start %ld: minuten vid %u ms: fick %d, väntade %d", nr, static_cast<unsigned>(t), kom,
              skaKomma);
        if (skaKomma) {
          minutKlar = true;
          ++minuter;
          facit = ram;
          foreSkrivning = facit;
        }
        kolla(lika(s.rakning(), facit), "start %ld: räknarna efter %u ms", nr, static_cast<unsigned>(t));
        kolla(s.lage() == l, "start %ld: läget ändrades under drift", nr);
      }
      // Ibland anmäler programmet en omstart, och ibland ångrar det den. Nästa
      // orsak väljs ändå fritt: en anmälan följs ofta av något annat än en
      // omstart från programmet, och får då inte ursäkta något senare.
      uint32_t a = under(10);
      if (a < 4) {
        ram.anmald = true;             // före anropet: skrivningen kan avbrytas därinne
        kolla(s.anmalOmstart(), "start %ld: anmälan sparades inte", nr);
        facit = ram;
        foreSkrivning = facit;
        ++anmalda;
      }
      if (a == 0) {
        ram.anmald = false;
        s.angraOmstart();
        facit = ram;
        foreSkrivning = facit;
        ++angrade;
      }
      kolla(lika(s.rakning(), facit), "start %ld: räknarna efter anmälan", nr);
    } catch (const Stromlos &) {
      // Skrivningen som pågick: hann den bli hel gäller det nya läget, annars det gamla.
      ++stromlosa;
      if (minne.sistaBlevHel) {
        ++hela;
        facit = ram;
      } else {
        ++halva;
        facit = foreSkrivning;
      }
      forraStromlos = true;
      forraLage = V;   // okänt, räkna inte nästa säkra start som en ny väg dit
    }
    long skrev = minne.skrivningar - skrivFore;
    if (skrev > maxSkrivPerStart) maxSkrivPerStart = skrev;
    kolla(skrev <= 4, "start %ld: %ld skrivningar", nr, skrev);
  }

  // Sist: en vanlig start till, och räknarna mot facit.
  minne.avbrytOm = -1;
  skydd::Skydd s(minne, hund);
  s.start(PA, 0);
  facit.start(PA);
  kolla(lika(s.rakning(), facit), "räknarna efter hela förloppet skiljer sig från facit");

  printf("  %-4s %ld starter, %ld varv, %ld kontroller\n", fel == fore ? "ok" : "FEL", antalStarter, varv, kontroller);
  printf("       starter per orsak:");
  for (int i = 0; i < N; ++i) printf(" %s %ld%s", skydd::namn(static_cast<Orsak>(i)), perOrsak[i], i + 1 < N ? "," : "\n");
  printf("       säkert läge vid %ld starter, nått %ld gånger från vanligt läge\n", sakra, tillSakert);
  printf("       %ld lyckade minuter, %ld nollställningar, %ld anmälningar varav %ld ångrade\n", minuter, nollstallda,
         anmalda, angrade);
  printf("       strömmen försvann mitt i en skrivning %ld gånger: %ld halva poster, %ld hann bli hela\n", stromlosa,
         halva, hela);
  printf("       flest skrivningar under en start: %ld. Räknarna i lagringen efter sista starten: %u starter, %u onormala\n",
         maxSkrivPerStart, static_cast<unsigned>(s.starter()), static_cast<unsigned>(s.onormala()));
}

}  // namespace

int main(int argc, char **argv) {
  if (argc > 1) slump = static_cast<uint32_t>(strtoul(argv[1], nullptr, 10)) * 2654435761u + 1u;
  long antal = argc > 2 ? strtol(argv[2], nullptr, 10) : 200000;
  del1();
  del2();
  del3();
  del4(antal);
  if (fel == 0)
    printf("skydd: alla prov godkända, %ld kontroller.\n", kontroller);
  else
    printf("skydd: %d fel av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
