// Prov av intyg på datorn: när räknas en ny version som fungerande?
//
// Del 1: kända förlopp. Nätet går upp och ner vid givna tider, och facit är
//        beslutet och tiden då det kommer.
// Del 2: slumpade förlopp. Nätet går upp och ner upp till fyra gånger, och
//        varven kommer ojämnt. Beslutet jämförs med ett facit som räknas ut ur
//        tiderna, och fyra krav kontrolleras varje varv.
//
// Bygg och kör: make (i den här mappen).

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "../src/intyg.h"

using intyg::Beslut;
using intyg::Lage;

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

uint32_t slump = 20261204u;
uint32_t nasta() {
  slump ^= slump << 13;
  slump ^= slump >> 17;
  slump ^= slump << 5;
  return slump;
}
uint32_t under(uint32_t n) { return nasta() % n; }

constexpr uint32_t S = 1000;
constexpr uint32_t ALDRIG = 0xFFFFFFFFu;

// Nätet är uppe från och med upp till ner, i millisekunder efter start.
struct Uppe {
  uint32_t upp, ner;
};

bool natUppe(const std::vector<Uppe> &nat, uint32_t t) {
  for (const Uppe &u : nat)
    if (t >= u.upp && t < u.ner) return true;
  return false;
}

struct Utfall {
  Beslut beslut = Beslut::inget;
  uint32_t tid = 0;      // när beslutet kom, ms efter start
  int antal = 0;         // antal beslut under hela förloppet
};

// Kör ett förlopp med varv var stegMs och svarar beslutet.
Utfall kor(bool nyVersion, const std::vector<Uppe> &nat, uint32_t langdMs, uint32_t stegMs = 20, uint32_t t0 = 0) {
  intyg::Intyg i;
  i.start(nyVersion, t0);
  kolla(i.lage() == (nyVersion ? Lage::vantar : Lage::behovsInte), "läget efter start");
  Utfall u;
  for (uint32_t t = stegMs; t <= langdMs; t += stegMs) {
    Beslut b = i.tick(t0 + t, natUppe(nat, t));
    if (b != Beslut::inget) {
      if (u.antal == 0) {
        u.beslut = b;
        u.tid = t;
      }
      ++u.antal;
    }
  }
  return u;
}

void prov(const char *rubrik, bool nyVersion, const std::vector<Uppe> &nat, Beslut vantat, uint32_t vantadTid) {
  int fore = fel;
  Utfall u = kor(nyVersion, nat, 3600 * S);
  kolla(u.beslut == vantat, "beslutet: fick %d, väntade %d", static_cast<int>(u.beslut), static_cast<int>(vantat));
  kolla(u.antal == (vantat == Beslut::inget ? 0 : 1), "%d beslut under en timme", u.antal);
  if (vantat != Beslut::inget)
    kolla(u.tid == vantadTid, "beslutet kom efter %u ms, väntade %u ms", static_cast<unsigned>(u.tid),
          static_cast<unsigned>(vantadTid));
  printf("  %-4s %s\n", fel == fore ? "ok" : "FEL", rubrik);
}

void del1() {
  printf("Del 1: kända förlopp\n");
  const bool NY = true, GAMMAL = false;

  prov("ny version, nätet uppe efter 5 s: intyget ges efter precis en minut", NY, {{5 * S, ALDRIG}}, Beslut::intyga,
       60 * S);
  prov("ny version, nätet uppe från start: intyget ges inte före en minut", NY, {{0, ALDRIG}}, Beslut::intyga, 60 * S);
  prov("ny version, nätet uppe först efter 90 s: intyget ges då", NY, {{90 * S, ALDRIG}}, Beslut::intyga, 90 * S);
  prov("ny version, nätet kommer aldrig upp: backar efter tre minuter", NY, {}, Beslut::backa, 180 * S);
  prov("ny version, nätet uppe 5 till 59 s och sedan aldrig: backar", NY, {{5 * S, 59 * S}}, Beslut::backa, 180 * S);
  prov("ny version, nätet nere just när minuten går: intyget väntar tills det är uppe", NY,
       {{5 * S, 50 * S}, {70 * S, ALDRIG}}, Beslut::intyga, 70 * S);
  prov("ny version, nätet uppe i ett enda varv efter minuten: intyget ges", NY, {{100 * S, 100 * S + 20}},
       Beslut::intyga, 100 * S);
  prov("ny version, nätet kommer upp precis vid tre minuter: intygas, backar inte", NY, {{180 * S, ALDRIG}},
       Beslut::intyga, 180 * S);
  prov("ny version, nätet kommer upp ett varv efter tre minuter: har redan backat", NY, {{180 * S + 20, ALDRIG}},
       Beslut::backa, 180 * S);
  prov("redan intygad version: inget beslut, med nätet uppe", GAMMAL, {{0, ALDRIG}}, Beslut::inget, 0);
  prov("redan intygad version: inget beslut, utan nät", GAMMAL, {}, Beslut::inget, 0);

  // Läget efter beslutet.
  {
    int fore = fel;
    intyg::Intyg i;
    kolla(i.lage() == Lage::behovsInte, "läget före start");
    i.start(true, 1000);
    kolla(i.tick(1000 + 59999, true) == Beslut::inget && i.lage() == Lage::vantar, "59 999 ms");
    kolla(i.tick(1000 + 60000, false) == Beslut::inget && i.lage() == Lage::vantar, "60 000 ms utan nät");
    kolla(i.tick(1000 + 60001, true) == Beslut::intyga && i.lage() == Lage::intygad, "60 001 ms med nät");
    kolla(i.tick(1000 + 60002, true) == Beslut::inget, "ett andra intyg");
    kolla(i.gatt(1000 + 60002) == 60002, "tiden sedan start");
    intyg::Intyg j;
    j.start(true, 0);
    kolla(j.tick(179999, false) == Beslut::inget, "179 999 ms");
    kolla(j.tick(180000, false) == Beslut::backa && j.lage() == Lage::backar, "180 000 ms");
    kolla(j.tick(180020, true) == Beslut::inget && j.lage() == Lage::backar, "efter backningen");
    printf("  %-4s gränserna: 59 999 och 60 000 ms, 179 999 och 180 000 ms\n", fel == fore ? "ok" : "FEL");
  }

  // Klockan slår runt efter 49,7 dygn.
  {
    int fore = fel;
    const uint32_t starter[3] = {0xFFFFFFFFu - 30000u, 0xFFFFFFFFu, 0x7FFFFFFFu};
    for (uint32_t t0 : starter) {
      Utfall a = kor(true, {{5 * S, ALDRIG}}, 600 * S, 20, t0);
      kolla(a.beslut == Beslut::intyga && a.tid == 60 * S && a.antal == 1, "start vid %u: intyget efter %u ms",
            static_cast<unsigned>(t0), static_cast<unsigned>(a.tid));
      Utfall b = kor(true, {}, 600 * S, 20, t0);
      kolla(b.beslut == Beslut::backa && b.tid == 180 * S && b.antal == 1, "start vid %u: backningen efter %u ms",
            static_cast<unsigned>(t0), static_cast<unsigned>(b.tid));
    }
    printf("  %-4s tiderna håller när klockan slår runt\n", fel == fore ? "ok" : "FEL");
  }

  // Slingan står still över gränserna, till exempel under en uppdatering.
  {
    int fore = fel;
    intyg::Intyg i;
    i.start(true, 0);
    i.tick(50 * S, true);
    kolla(i.tick(400 * S, true) == Beslut::intyga, "nätet uppe efter ett långt uppehåll ska ge intyg, inte backning");
    intyg::Intyg j;
    j.start(true, 0);
    j.tick(50 * S, true);
    kolla(j.tick(400 * S, false) == Beslut::backa, "nätet nere efter ett långt uppehåll ska ge backning");
    printf("  %-4s ett långt uppehåll mellan två varv\n", fel == fore ? "ok" : "FEL");
  }
}

void del2(long antal) {
  printf("Del 2: %ld slumpade förlopp\n", antal);
  int fore = fel;
  long intygade = 0, backade = 0, utan = 0, varv = 0;
  uint32_t tidigast = ALDRIG, senast = 0;

  for (long nr = 0; nr < antal; ++nr) {
    bool ny = under(8) != 0;
    // Upp till fyra stunder med nät, i tidsordning, någonstans under 0 till 240 s.
    std::vector<Uppe> nat;
    uint32_t t = under(100 * S);
    int stunder = static_cast<int>(under(5));
    for (int k = 0; k < stunder; ++k) {
      uint32_t upp = t + under(60 * S);
      uint32_t ner = under(6) == 0 ? ALDRIG : upp + 1 + under(80 * S);
      nat.push_back({upp, ner});
      if (ner == ALDRIG) break;
      t = ner;
    }
    uint32_t t0 = nasta();
    uint32_t maxSteg = 1 + under(under(4) == 0 ? 30000 : 200);

    intyg::Intyg i;
    i.start(ny, t0);
    Beslut fick = Beslut::inget;
    uint32_t fickTid = 0;
    int beslut = 0;
    // Facit räknas ur varvens tider: första varvet efter en minut med nätet
    // uppe ger intyg, om det inte kommer efter första varvet vid tre minuter
    // eller senare.
    Beslut facit = Beslut::inget;
    uint32_t facitTid = 0;
    bool facitKlart = !ny;

    uint32_t nu = 0;
    while (nu < 400 * S) {
      nu += 1 + under(maxSteg);
      bool uppe = natUppe(nat, nu);
      if (!facitKlart) {
        if (nu >= 60 * S && uppe) {
          facit = Beslut::intyga;
          facitTid = nu;
          facitKlart = true;
        } else if (nu >= 180 * S) {
          facit = Beslut::backa;
          facitTid = nu;
          facitKlart = true;
        }
      }
      Beslut b = i.tick(t0 + nu, uppe);
      ++varv;
      if (b != Beslut::inget) {
        ++beslut;
        fick = b;
        fickTid = nu;
        // De fyra kraven.
        kolla(ny, "förlopp %ld: beslut för en version som inte är ny", nr);
        if (b == Beslut::intyga) {
          kolla(uppe, "förlopp %ld: intyg utan nät vid %u ms", nr, static_cast<unsigned>(nu));
          kolla(nu >= 60 * S, "förlopp %ld: intyg före en minut, vid %u ms", nr, static_cast<unsigned>(nu));
          if (nu < tidigast) tidigast = nu;
        } else {
          kolla(nu >= 180 * S, "förlopp %ld: backning före tre minuter, vid %u ms", nr, static_cast<unsigned>(nu));
          kolla(!uppe, "förlopp %ld: backning med nätet uppe", nr);
          if (nu > senast) senast = nu;
        }
      }
    }
    kolla(beslut <= 1, "förlopp %ld: %d beslut", nr, beslut);
    kolla(fick == facit && fickTid == facitTid, "förlopp %ld: fick %d vid %u ms, facit %d vid %u ms", nr,
          static_cast<int>(fick), static_cast<unsigned>(fickTid), static_cast<int>(facit),
          static_cast<unsigned>(facitTid));
    if (fick == Beslut::intyga) ++intygade;
    else if (fick == Beslut::backa) ++backade;
    else ++utan;
  }

  printf("  %-4s %ld förlopp, %ld varv: %ld intyg, %ld backningar, %ld utan beslut (versionen var inte ny)\n",
         fel == fore ? "ok" : "FEL", antal, varv, intygade, backade, utan);
  printf("       tidigaste intyget kom efter %u ms, senaste backningen efter %u ms. Inget intyg gavs utan nät eller före 60 000 ms\n",
         static_cast<unsigned>(tidigast), static_cast<unsigned>(senast));
}

}  // namespace

int main(int argc, char **argv) {
  if (argc > 1) slump = static_cast<uint32_t>(strtoul(argv[1], nullptr, 10)) * 2654435761u + 1u;
  long antal = argc > 2 ? strtol(argv[2], nullptr, 10) : 100000;
  del1();
  del2(antal);
  if (fel == 0)
    printf("intyg: alla prov godkända, %ld kontroller.\n", kontroller);
  else
    printf("intyg: %d fel av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
