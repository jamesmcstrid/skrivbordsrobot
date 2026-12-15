// Prov av slackt på datorn: trippeltrycket som släcker och tänder Lo (B39).
//
// Del 1: kända förlopp. Fingret ges i kontinuerlig tid och provas var 33:e
//        millisekund, som pekytan läses i main.cpp, med alla lägen mellan
//        fingret och proven.
// Del 2: tryck i slumpad takt, med prov som ibland kommer sent.
// Del 3: slumpade prov mot en egen modell av reglerna, som delar upp hela
//        förloppet i beröringar i efterhand i stället för prov för prov.
// Del 4: läget: släckt och tänd.
//
// Bygg och kör: make slackt (i den här mappen).

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <cmath>
#include <vector>

#include "../src/slackt.h"

using slackt::Installningar;
using slackt::Trippel;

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

uint32_t slump = 20261214u;
uint32_t nasta() {
  slump ^= slump << 13;
  slump ^= slump >> 17;
  slump ^= slump << 5;
  return slump;
}
double mellan(double a, double b) { return a + (b - a) * ((nasta() >> 8) / 16777216.0); }

constexpr double PERIOD = 1000.0 / 30.0;   // pekytan läses en gång per bild

struct Prov {
  bool nere;
  float x, y;
  uint32_t t;   // millisekunder, som millis() på kortet
};

// En beröring i kontinuerlig tid. Fingret går rakt från (x0, y0) till (x1, y1).
struct Beroring {
  double fran, till;   // millisekunder
  float x0, y0, x1, y1;
};

Beroring stilla(double fran, double langd, float x = 200.0f, float y = 210.0f) { return {fran, fran + langd, x, y, x, y}; }

// antal tryck som är langd långa med upp emellan. Det första landar vid start.
std::vector<Beroring> tryck(int antal, double langd, double upp, double start = 100.0) {
  std::vector<Beroring> b;
  for (int i = 0; i < antal; ++i) b.push_back(stilla(start + i * (langd + upp), langd));
  return b;
}

std::vector<Beroring> ihop(std::vector<Beroring> a, const std::vector<Beroring> &b) {
  a.insert(a.end(), b.begin(), b.end());
  return a;
}

Prov provVid(const std::vector<Beroring> &b, double t, uint32_t bas) {
  Prov p{false, 0.0f, 0.0f, bas + static_cast<uint32_t>(t + 0.5)};
  for (const Beroring &r : b) {
    if (t < r.fran || t >= r.till) continue;
    float k = static_cast<float>((t - r.fran) / (r.till - r.fran));
    p.nere = true;
    p.x = r.x0 + (r.x1 - r.x0) * k;
    p.y = r.y0 + (r.y1 - r.y0) * k;
  }
  return p;
}

// Prov var period millisekund från fas till slut. bas är vad klockan visar vid tiden noll.
std::vector<Prov> prova(const std::vector<Beroring> &b, double slut, double fas, uint32_t bas = 0, double period = PERIOD) {
  std::vector<Prov> p;
  for (double t = fas; t < slut; t += period) p.push_back(provVid(b, t, bas));
  return p;
}

// Kör proven genom en räknare och svarar med numren på de prov där läget byttes.
std::vector<size_t> kor(Trippel &tr, const std::vector<Prov> &p) {
  std::vector<size_t> byten;
  for (size_t i = 0; i < p.size(); ++i)
    if (tr.pek(p[i].nere, p[i].x, p[i].y, p[i].t)) byten.push_back(i);
  return byten;
}

// Kör förloppet med alla lägen mellan fingret och proven, en millisekund i taget.
// Svarar med minsta och största antalet byten.
struct Spann {
  int minst = 1000, flest = -1;
};
Spann allaFaser(const std::vector<Beroring> &b, double slut, const Installningar &s = Installningar(), uint32_t bas = 0) {
  Spann sp;
  for (int fas = 0; fas < 34; ++fas) {
    Trippel tr(s);
    int n = static_cast<int>(kor(tr, prova(b, slut, fas, bas)).size());
    if (n < sp.minst) sp.minst = n;
    if (n > sp.flest) sp.flest = n;
  }
  return sp;
}

void vanta(const char *namn, const std::vector<Beroring> &b, int byten, const Installningar &s = Installningar(), uint32_t bas = 0) {
  double slut = (b.empty() ? 0.0 : b.back().till) + 3000.0;
  Spann sp = allaFaser(b, slut, s, bas);
  kolla(sp.minst == byten && sp.flest == byten, "%s: väntade %d byten, fick %d till %d", namn, byten, sp.minst, sp.flest);
}

// ---- Del 1 ----
void kandaForlopp() {
  printf("Del 1: kända förlopp, 34 lägen mellan fingret och proven var\n");

  vanta("tre snabba tryck", tryck(3, 80, 100), 1);
  vanta("ett tryck", tryck(1, 80, 100), 0);
  vanta("två tryck", tryck(2, 80, 100), 0);
  vanta("tre lugna tryck, 0,35 s mellan landningarna", tryck(3, 100, 250), 1);
  vanta("tre petningar, 0,45 s mellan landningarna", tryck(3, 100, 350), 0);
  vanta("kedjans tre petningar, 0,12 s långa med 0,4 s emellan", tryck(3, 120, 400), 0);
  vanta("tre långa tryck på 0,4 s", tryck(3, 400, 100), 0);

  // Ett långt tryck först stör inte.
  vanta("långt tryck, sedan tre snabba", ihop({stilla(100, 500)}, tryck(3, 80, 100, 750)), 1);
  // Ett långt tryck i mitten bryter följden.
  vanta("snabbt, långt, snabbt", {stilla(100, 80), stilla(280, 500), stilla(880, 80)}, 0);
  vanta("två snabba, paus på 0,6 s, ett snabbt", {stilla(100, 80), stilla(280, 80), stilla(960, 80)}, 0);

  // Tre korta drag: fingret flyttar sig 120 bildpunkter varje gång.
  std::vector<Beroring> drag;
  for (int i = 0; i < 3; ++i) drag.push_back({100.0 + i * 250.0, 250.0 + i * 250.0, 100.0f, 200.0f, 220.0f, 200.0f});
  vanta("tre korta drag", drag, 0);

  // Fler tryck än tre byter ändå bara en gång: spärren.
  vanta("fyra snabba tryck", tryck(4, 80, 100), 1);
  vanta("fem snabba tryck", tryck(5, 80, 100), 1);
  vanta("sex snabba tryck", tryck(6, 80, 100), 1);
  vanta("nio snabba tryck", tryck(9, 80, 100), 1);
  vanta("två trippeltryck med 1,5 s emellan", ihop(tryck(3, 80, 100), tryck(3, 80, 100, 2100)), 2);
  vanta("två trippeltryck med 0,3 s emellan", ihop(tryck(3, 80, 100), tryck(3, 80, 100, 840)), 1);

  // Klockan slår runt mitt i trycken.
  vanta("tre snabba tryck när klockan slår runt", tryck(3, 80, 100), 1, Installningar(), 0xFFFFFFFFu - 250u);

  // Bytet kommer strax efter att det tredje trycket släppts.
  {
    std::vector<Beroring> b = tryck(3, 80, 100);
    double slapp = b[2].till;
    for (int fas = 0; fas < 34; ++fas) {
      Trippel tr;
      std::vector<Prov> p = prova(b, slapp + 2000.0, fas);
      size_t i = 0;
      while (i < p.size() && !tr.pek(p[i].nere, p[i].x, p[i].y, p[i].t)) ++i;
      if (i == p.size()) continue;   // redan anmält ovan
      double t = p[i].t;
      kolla(!p[i].nere && t >= slapp && t <= slapp + 70.0, "bytet kom %.0f ms efter släppet, läge %d", t - slapp, fas);
      kolla(tr.sparrad() && tr.tryck() == 0, "räknaren var inte spärrad och nollställd i provet där läget byttes");
      // Spärren släpper efter en sekund utan finger.
      for (++i; i < p.size(); ++i) tr.pek(p[i].nere, p[i].x, p[i].y, p[i].t);
      kolla(!tr.sparrad(), "spärren låg kvar två sekunder efter bytet");
    }
  }

  // Fingret ligger kvar i två sekunder och pekytan tappar två enstaka prov.
  {
    Spann sp;
    for (int fas = 0; fas < 34; ++fas) {
      std::vector<Prov> p = prova({stilla(100, 2000)}, 4000.0, fas);
      p[15].nere = false;   // cirka 0,5 s in
      p[36].nere = false;   // cirka 1,2 s in
      Trippel tr;
      int n = static_cast<int>(kor(tr, p).size());
      if (n < sp.minst) sp.minst = n;
      if (n > sp.flest) sp.flest = n;
    }
    kolla(sp.minst == 0 && sp.flest == 0, "ett långt tryck med två tappade prov bytte läget %d till %d gånger", sp.minst, sp.flest);
  }

  // Två prov med fingret nere som kommer glest är fortfarande en beröring.
  {
    Trippel tr;
    std::vector<Prov> p = prova({stilla(100, 1000)}, 3000.0, 0.0, 0, 70.0);
    kolla(kor(tr, p).empty() && tr.tryck() == 0, "ett långt tryck med glesa prov räknades som flera tryck");
  }
  // Tre snabba tryck räknas också när proven kommer tätare eller glesare.
  for (double period : {10.0, 20.0, 45.0}) {
    int n = 0;
    for (int fas = 0; fas < static_cast<int>(period); ++fas) {
      Trippel tr;
      n += kor(tr, prova(tryck(3, 90, 110), 3000.0, fas, 0, period)).size() == 1 ? 1 : 0;
    }
    kolla(n == static_cast<int>(period), "tre snabba tryck med prov var %.0f ms: %d av %d", period, n, static_cast<int>(period));
  }

  // Med glappMin 0,09 bryter ett enstaka tappat prov inte en beröring.
  {
    Installningar s;
    s.glappMin = 0.09f;
    vanta("tre snabba tryck med glappMin 0,09", tryck(3, 80, 100), 1, s);
    int medStandard = 0, medHogre = 0;
    for (int fas = 0; fas < 34; ++fas) {
      std::vector<Prov> p = prova({stilla(100, 870)}, 3000.0, fas);
      p[11].nere = false;   // delar trycket i tre bitar på under 0,3 s
      p[20].nere = false;
      Trippel a, b(s);
      medStandard += static_cast<int>(kor(a, p).size());
      medHogre += static_cast<int>(kor(b, p).size());
    }
    kolla(medHogre == 0, "ett tryck på 0,9 s med två tappade prov bytte läget med glappMin 0,09");
    printf("  Ett tryck på 0,9 s där pekytan tappar två prov med 0,3 s emellan: byter läget i %d av 34 lägen med\n"
           "  glappMin 0,05 och i %d av 34 med 0,09. Det är skälet att höja glappMin om pekytan tappar prov.\n",
           medStandard, medHogre);
  }
}

// ---- Del 2 ----
// Prov var 33:e millisekund, där vart tionde kommer 20 ms sent.
std::vector<Prov> provaOjamnt(const std::vector<Beroring> &b, double slut) {
  std::vector<Prov> p;
  for (double t = mellan(0.0, PERIOD); t < slut;) {
    p.push_back(provVid(b, t, 0));
    t += PERIOD + (nasta() % 10 == 0 ? 20.0 : 0.0);
  }
  return p;
}

void slumpadTakt() {
  printf("Del 2: tryck i slumpad takt\n");
  const int VARV = 20000;
  int hittade = 0, flera = 0;
  for (int i = 0; i < VARV; ++i) {
    std::vector<Beroring> b;
    double t = 100.0;
    for (int k = 0; k < 3; ++k) {
      double langd = mellan(60.0, 150.0);
      b.push_back(stilla(t, langd, static_cast<float>(mellan(150, 260)), static_cast<float>(mellan(150, 260))));
      t += langd + mellan(60.0, 180.0);
    }
    Trippel tr;
    size_t n = kor(tr, provaOjamnt(b, t + 1500.0)).size();
    if (n == 1) ++hittade;
    if (n > 1) ++flera;
  }
  kolla(hittade == VARV && flera == 0, "tre tryck på 60 till 150 ms med 60 till 180 ms emellan: %d av %d hittade, %d bytte flera gånger",
        hittade, VARV, flera);
  printf("  Tre tryck på 60 till 150 ms med 60 till 180 ms emellan: %d av %d.\n", hittade, VARV);

  // Tre petningar i lugn takt får aldrig byta läget.
  int falska = 0;
  for (int i = 0; i < VARV; ++i) {
    std::vector<Beroring> b;
    double t = 100.0;
    for (int k = 0; k < 3; ++k) {
      double langd = mellan(60.0, 250.0);
      b.push_back(stilla(t, langd));
      t += langd + mellan(420.0, 900.0);
    }
    Trippel tr;
    if (!kor(tr, provaOjamnt(b, t + 1500.0)).empty()) ++falska;
  }
  kolla(falska == 0, "tre petningar med minst 0,42 s emellan bytte läget %d gånger av %d", falska, VARV);
  printf("  Tre petningar med 0,42 till 0,9 s emellan: %d byten av %d.\n", falska, VARV);

  // Inget krav: riktigt snabba tryck, där ett tryck eller ett uppehåll kan hamna mellan två prov.
  for (double ms : {50.0, 40.0, 30.0}) {
    int n = 0;
    for (int i = 0; i < VARV; ++i) {
      Trippel tr;
      if (kor(tr, provaOjamnt(tryck(3, ms, ms, 100.0), 2000.0)).size() == 1) ++n;
    }
    printf("  Inget krav: tre tryck på %.0f ms med %.0f ms emellan hittas i %.0f %% av fallen.\n", ms, ms, 100.0 * n / VARV);
  }
}

// ---- Del 3 ----
// En egen modell av reglerna. Först delas hela förloppet upp i beröringar,
// sedan räknas trycken.
uint32_t tillMs(float sek) { return sek <= 0.0f ? 0u : static_cast<uint32_t>(sek * 1000.0f + 0.5f); }

struct Bit {
  size_t land = 0, sista = 0, slut = 0;   // nummer på proven: landning, sista med finger, och där släppet blir känt
  bool harSlut = false, flyttad = false, underSparr = false;
};

std::vector<size_t> facit(const std::vector<Prov> &p, const Installningar &s) {
  const uint32_t glapp = tillMs(s.glappMin), tryckMax = tillMs(s.tryckMax), mellanMax = tillMs(s.mellanMax), sparr = tillMs(s.sparr);
  const size_t n = p.size();

  // 1. Beröringarna.
  std::vector<Bit> bitar;
  size_t k = 0;
  while (k < n) {
    if (!p[k].nere) {
      ++k;
      continue;
    }
    Bit b;
    b.land = b.sista = k;
    for (;;) {
      size_t q = b.sista + 1;
      while (q < n && !p[q].nere && p[q].t - p[b.sista].t < glapp) ++q;   // prov utan finger, inom glappet
      if (q >= n) {   // förloppet tar slut medan beröringen pågår
        k = n;
        break;
      }
      bool tystEmellan = q > b.sista + 1;
      if ((!p[q].nere || tystEmellan) && p[q].t - p[b.sista].t >= glapp) {   // släppet blir känt vid q
        b.slut = q;
        b.harSlut = true;
        k = q;   // är q ett prov med finger landar nästa beröring där
        break;
      }
      // Fingret är nere vid q och beröringen fortsätter.
      b.sista = q;
      float dx = p[q].x - p[b.land].x, dy = p[q].y - p[b.land].y;
      if (dx * dx + dy * dy > s.flyttMax * s.flyttMax) b.flyttad = true;
    }
    bitar.push_back(b);
  }

  // 2. Trycken. Vid varje prov: först ett släpp, sedan spärren, sist en landning.
  std::vector<size_t> byten;
  int rad = 0, oppen = -1;
  uint32_t forraLand = 0, sparrFran = 0;
  bool sparrad = false;
  size_t nastaBit = 0;
  for (size_t j = 0; j < n; ++j) {
    if (oppen >= 0 && bitar[oppen].harSlut && bitar[oppen].slut == j) {
      const Bit &b = bitar[oppen];
      bool arTryck = !b.underSparr && !b.flyttad && p[b.sista].t - p[b.land].t <= tryckMax;
      if (!arTryck) {
        rad = 0;
      } else {
        if (rad > 0 && p[b.land].t - forraLand > mellanMax) rad = 0;
        ++rad;
        forraLand = p[b.land].t;
        if (rad >= s.antal) {
          rad = 0;
          sparrad = true;
          sparrFran = p[j].t;
          byten.push_back(j);
        }
      }
      oppen = -1;
    }
    if (sparrad && oppen < 0 && p[j].t - sparrFran >= sparr) sparrad = false;
    if (nastaBit < bitar.size() && bitar[nastaBit].land == j) {
      bitar[nastaBit].underSparr = sparrad;
      oppen = static_cast<int>(nastaBit);
      ++nastaBit;
    }
  }
  return byten;
}

// Ett slumpat förlopp: korta och långa beröringar, korta och långa uppehåll,
// stilla och glidande finger, prov som kommer ojämnt och enstaka tappade prov.
std::vector<Prov> slumpadeProv(size_t antal, uint32_t bas) {
  std::vector<Prov> p;
  p.reserve(antal);
  double t = 0.0, byte = 0.0;
  bool nere = false;
  float x = 0, y = 0, vx = 0, vy = 0;
  double land = 0.0;
  while (p.size() < antal) {
    while (t >= byte) {   // fingret landar eller lyfter
      nere = !nere;
      uint32_t r = nasta() % 10;
      if (nere) {
        byte += r < 7 ? mellan(30.0, 200.0) : mellan(200.0, 700.0);
        x = static_cast<float>(mellan(60, 350));
        y = static_cast<float>(mellan(60, 350));
        bool glider = nasta() % 5 == 0;
        vx = glider ? static_cast<float>(mellan(-0.4, 0.4)) : 0.0f;   // bildpunkter per millisekund
        vy = glider ? static_cast<float>(mellan(-0.4, 0.4)) : 0.0f;
        land = t;
      } else {
        byte += r < 6 ? mellan(20.0, 150.0) : r < 9 ? mellan(150.0, 600.0) : mellan(600.0, 2500.0);
      }
    }
    Prov q{nere, 0.0f, 0.0f, bas + static_cast<uint32_t>(t)};
    if (nere) {
      q.x = x + vx * static_cast<float>(t - land) + static_cast<float>(mellan(-4, 4));
      q.y = y + vy * static_cast<float>(t - land) + static_cast<float>(mellan(-4, 4));
      if (nasta() % 33 == 0) q.nere = false;   // pekytan tappar ett prov
    }
    p.push_back(q);
    uint32_t r = nasta() % 20;
    t += r < 16 ? mellan(28.0, 40.0) : r < 19 ? mellan(40.0, 70.0) : mellan(100.0, 300.0);
  }
  return p;
}

void motModellen() {
  printf("Del 3: slumpade prov mot en egen modell av reglerna\n");
  struct Fall {
    const char *namn;
    Installningar s;
    uint32_t bas;
  };
  Installningar hogre;
  hogre.glappMin = 0.09f;
  Installningar fem;
  fem.antal = 5;
  fem.sparr = 0.3f;
  const Fall fall[] = {
      {"standard", Installningar(), 1000u},
      {"glappMin 0,09", hogre, 1000u},
      {"fem tryck och kort spärr", fem, 1000u},
      {"klockan slår runt", Installningar(), 0xFFFFFFFFu - 3000000u},
  };
  for (const Fall &f : fall) {
    std::vector<Prov> p = slumpadeProv(100000, f.bas);
    Trippel tr(f.s);
    std::vector<size_t> fick = kor(tr, p), vantat = facit(p, f.s);
    bool lika = fick == vantat;
    kolla(lika, "%s: modulen bytte %zu gånger, modellen %zu", f.namn, fick.size(), vantat.size());
    if (!lika) {
      for (size_t i = 0; i < fick.size() || i < vantat.size(); ++i) {
        size_t a = i < fick.size() ? fick[i] : 0, b = i < vantat.size() ? vantat[i] : 0;
        if (a == b) continue;
        printf("    första skillnaden: byte nummer %zu, modulen vid prov %zu, modellen vid prov %zu\n", i, a, b);
        break;
      }
    }
    kolla(vantat.size() >= 50, "%s: bara %zu byten i förloppet, provet säger för lite", f.namn, vantat.size());
    printf("  %-26s 100 000 prov, %zu byten, samma prov i modulen och modellen: %s\n", f.namn, vantat.size(), lika ? "ja" : "NEJ");
  }
}

// ---- Del 4 ----
void laget() {
  printf("Del 4: läget\n");
  auto mata = [](const std::vector<Beroring> &b, double slut, uint32_t bas) {
    int byten = 0;
    for (const Prov &q : prova(b, slut, 7.0, bas))
      if (slackt::pek(q.nere, q.x, q.y, q.t)) ++byten;
    return byten;
  };
  slackt::start();
  kolla(!slackt::ar(), "Lo var släckt efter start");
  kolla(mata(tryck(2, 80, 100), 2000.0, 0) == 0 && !slackt::ar(), "två tryck släckte Lo");
  kolla(mata(tryck(3, 80, 100), 2000.0, 10000) == 1 && slackt::ar(), "tre snabba tryck släckte inte Lo");
  kolla(mata({stilla(100, 80)}, 2000.0, 20000) == 0 && slackt::ar(), "ett tryck tände Lo");
  kolla(mata({stilla(100, 600)}, 2000.0, 30000) == 0 && slackt::ar(), "ett långt tryck tände Lo");
  kolla(mata(tryck(3, 80, 100), 2000.0, 40000) == 1 && !slackt::ar(), "tre snabba tryck tände inte Lo");
  slackt::satt(true);
  kolla(slackt::ar(), "satt(true) släckte inte Lo");
  slackt::satt(false);
  kolla(!slackt::ar(), "satt(false) tände inte Lo");
  // satt mitt i en följd börjar om räkningen.
  mata(tryck(2, 80, 100), 300.0, 50000);
  slackt::satt(false);
  kolla(mata(tryck(1, 80, 100), 2000.0, 50400) == 0 && !slackt::ar(), "två tryck före satt och ett efter släckte Lo");
  // Bud utifrån (B40): släcker, och tänder bara det som ett bud släckte.
  slackt::start();
  kolla(!slackt::bud(false) && !slackt::ar(), "budet tänd bytte läget på en tänd Lo");
  kolla(slackt::bud(true) && slackt::ar() && slackt::avBud(), "budet släck släckte inte Lo");
  kolla(!slackt::bud(true) && slackt::ar(), "ett andra bud om släck bytte läget");
  kolla(slackt::bud(false) && !slackt::ar() && !slackt::avBud(), "budet tänd tände inte det som budet släckte");
  // Släckt för hand: budet tänder inte.
  kolla(mata(tryck(3, 80, 100), 2000.0, 60000) == 1 && slackt::ar() && !slackt::avBud(), "tre tryck släckte inte Lo före budet");
  kolla(!slackt::bud(true) && !slackt::avBud(), "budet släck tog över en Lo som var släckt för hand");
  kolla(!slackt::bud(false) && slackt::ar(), "budet tänd tände en Lo som var släckt för hand");
  slackt::satt(false);
  // Släckt av ett bud, tänd för hand, släckt för hand igen: budet tänder inte.
  slackt::bud(true);
  kolla(mata(tryck(3, 80, 100), 2000.0, 70000) == 1 && !slackt::ar(), "tre tryck tände inte en Lo som budet släckte");
  kolla(mata(tryck(3, 80, 100), 2000.0, 80000) == 1 && slackt::ar() && !slackt::avBud(), "tre tryck släckte inte Lo igen");
  kolla(!slackt::bud(false) && slackt::ar(), "budet tänd tände efter att läget tagits över för hand");
  slackt::satt(false);
  slackt::bud(true);
  slackt::satt(true);   // tangenten tar över
  kolla(!slackt::bud(false) && slackt::ar(), "budet tänd tände efter tangenten");
  slackt::start(true);
  kolla(slackt::ar(), "start(true) gav inte släckt");
  slackt::start();
  kolla(!slackt::ar(), "start() gav inte tänd");
}

}  // namespace

int main() {
  kandaForlopp();
  slumpadTakt();
  motModellen();
  laget();
  if (fel == 0) printf("\nslackt: alla prov godkända, %ld kontroller.\n", kontroller);
  else printf("\nslackt: %d FEL av %ld kontroller.\n", fel, kontroller);
  return fel == 0 ? 0 : 1;
}
