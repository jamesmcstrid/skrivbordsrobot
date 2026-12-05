// Prov på datorn för ljudnivån (src/ljudniva.cpp). Byggs och körs med make.
//
// Signalerna är konstgjorda: sinus, tystnad, likspänning, ett klick, full
// nivå och brus. Proven visar att räkningen stämmer, inte hur mikrofonen låter.

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "ljudniva.h"

namespace {

using ljudniva::FULL_NIVA;
using ljudniva::GOLV_DB;

constexpr double PI = 3.14159265358979323846;
constexpr int TAKT = 48000;   // samma som i main.cpp
constexpr int F = TAKT / ljudniva::FONSTER_PER_SEKUND;   // prov per fönster, 25 ms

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

bool nara(double a, double b, double grans) { return std::fabs(a - b) <= grans; }

// Slump som ger samma tal varje gång för samma frö.
struct Slump {
  uint64_t s;
  explicit Slump(uint64_t fro) : s(fro * 0x9E3779B97F4A7C15ull + 0x1234567ull) {}
  uint32_t nasta() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return static_cast<uint32_t>(s >> 16);
  }
  double jamnt() { return (nasta() + 0.5) / 4294967296.0; }   // 0 till 1
  double normal() {   // Box-Muller
    double u = jamnt(), v = jamnt();
    return std::sqrt(-2.0 * std::log(u)) * std::cos(2.0 * PI * v);
  }
};

int32_t tillProv(double v) {   // v i full nivå = 1
  double p = std::round(v * (FULL_NIVA - 1));
  if (p > FULL_NIVA - 1) p = FULL_NIVA - 1;
  if (p < -FULL_NIVA) p = -FULL_NIVA;
  return static_cast<int32_t>(p);
}

std::vector<int32_t> sinus(double amplitud, double frekvens, int takt, double sekunder, double likspanning = 0.0) {
  std::vector<int32_t> p(static_cast<size_t>(takt * sekunder));
  for (size_t i = 0; i < p.size(); ++i)
    p[i] = tillProv(likspanning + amplitud * std::sin(2.0 * PI * frekvens * static_cast<double>(i) / takt));
  return p;
}

// Vitt brus med effektivvärdet eff (full nivå = 1).
std::vector<int32_t> vittBrus(double eff, int antal, uint64_t fro) {
  Slump s(fro);
  std::vector<int32_t> p(static_cast<size_t>(antal));
  for (auto &v : p) v = tillProv(eff * s.normal());
  return p;
}

// Rosa brus: lika mycket effekt i varje oktav. Paul Kellets filter.
std::vector<int32_t> rosaBrus(double eff, int antal, uint64_t fro) {
  Slump s(fro);
  double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
  std::vector<double> r(static_cast<size_t>(antal));
  double summa = 0.0;
  for (auto &v : r) {
    double w = s.normal();
    b0 = 0.99886 * b0 + w * 0.0555179;
    b1 = 0.99332 * b1 + w * 0.0750759;
    b2 = 0.96900 * b2 + w * 0.1538520;
    b3 = 0.86650 * b3 + w * 0.3104856;
    b4 = 0.55000 * b4 + w * 0.5329522;
    b5 = -0.7616 * b5 - w * 0.0168980;
    v = b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362;
    b6 = w * 0.115926;
    summa += v * v;
  }
  double skala = eff / std::sqrt(summa / antal);
  std::vector<int32_t> p(static_cast<size_t>(antal));
  for (size_t i = 0; i < p.size(); ++i) p[i] = tillProv(r[i] * skala);
  return p;
}

// Matar hela signalen i block om blockstorlek prov. Ger varje hel sekunds medelvärde.
std::vector<float> sekunder(const std::vector<int32_t> &p, int takt = TAKT, int block = 400, ljudniva::Niva *sista = nullptr) {
  ljudniva::Matare m;
  ljudniva::start(m, takt);
  std::vector<float> ut;
  uint32_t forra = 0;
  for (size_t i = 0; i < p.size(); i += static_cast<size_t>(block)) {
    int n = static_cast<int>(std::min(p.size() - i, static_cast<size_t>(block)));
    ljudniva::mata(m, p.data() + i, n);
    // Ett block kan rymma flera sekunder. Då syns bara den sista här.
    if (ljudniva::niva(m).sekunder != forra) {
      forra = ljudniva::niva(m).sekunder;
      ut.push_back(ljudniva::niva(m).sekund);
    }
  }
  if (sista != nullptr) *sista = ljudniva::niva(m);
  return ut;
}

double db(double amplitud) { return 20.0 * std::log10(amplitud); }

// ---------------------------------------------------------------------------

void provOrd() {
  printf("Ord från I2S till prov\n");
  kolla(ljudniva::provUrOrd(0x7FFFFF00) == 8388607, "högsta värdet");
  kolla(ljudniva::provUrOrd(INT32_MIN) == -8388608, "lägsta värdet");
  kolla(ljudniva::provUrOrd(-256) == -1, "minus ett");
  kolla(ljudniva::provUrOrd(0x000001FF) == 1, "de åtta lägsta bitarna räknas inte");
  kolla(ljudniva::provUrOrd(0x000000FF) == 0, "bara skräp i de lägsta bitarna är noll");
}

void provSinus() {
  printf("Sinus med känd amplitud\n");
  const double amplituder[] = {1.0, 0.5, 0.1, 0.01, 0.001, 0.0001, 0.00001};
  const double frekvenser[] = {250, 440, 1000, 3000, 7000};
  double storst = 0.0, storstNu = 0.0;
  for (int takt : {16000, 48000}) {
    for (double a : amplituder) {
      for (double f : frekvenser) {
        ljudniva::Niva n{};
        auto s = sekunder(sinus(a, f, takt, 3.0), takt, 400, &n);
        kolla(s.size() == 3, "tre hela sekunder vid %d Hz takt", takt);
        if (s.size() != 3) continue;
        double vantat = db(a);
        double e = s[2] - vantat;
        if (std::fabs(e) > storst) storst = std::fabs(e);
        // Den svagaste sinusen är bara 84 steg hög. Då märks avrundningen till hela steg.
        kolla(nara(s[2], vantat, a < 0.00005 ? 0.1 : 0.05), "amplitud %g, %g Hz, takt %d: medel %.3f dB, väntat %.3f", a, f,
              takt, s[2], vantat);
        double eNu = n.nu - vantat;
        if (std::fabs(eNu) > storstNu) storstNu = std::fabs(eNu);
        kolla(nara(n.nu, vantat, 0.3), "amplitud %g, %g Hz: fönstret %.3f dB, väntat %.3f", a, f, n.nu, vantat);
        kolla(nara(n.jamn, vantat, 0.3), "amplitud %g, %g Hz: utjämnad %.3f dB, väntat %.3f", a, f, n.jamn, vantat);
        kolla(n.topp >= n.jamn && n.topp <= vantat + 0.3, "amplitud %g, %g Hz: topp %.3f dB", a, f, n.topp);
      }
    }
  }
  printf("  35 amplituder och frekvenser vid två takter. Största fel i sekundmedlet: %.4f dB.\n", storst);
  printf("  Största fel i ett fönster på 25 ms: %.3f dB.\n", storstNu);

  // Låga toner dämpas lite av filtret som tar bort likspänning (20 Hz).
  for (double f : {50.0, 100.0}) {
    auto s = sekunder(sinus(0.1, f, TAKT, 3.0));
    double vantat = db(0.1) + 20.0 * std::log10(f / std::sqrt(f * f + 20.0 * 20.0));
    printf("  %g Hz: %.3f dB, alltså %.2f dB under den verkliga nivån. Filtret ska ge %.2f.\n", f, s[2], db(0.1) - s[2],
           db(0.1) - vantat);
    kolla(nara(s[2], vantat, 0.05), "%g Hz: %.3f dB, väntat %.3f med filtret", f, s[2], vantat);
  }
}

void provTystnad() {
  printf("Tystnad\n");
  ljudniva::Niva n{};
  auto s = sekunder(std::vector<int32_t>(TAKT * 3, 0), TAKT, 400, &n);
  kolla(s.size() == 3 && s[2] == GOLV_DB, "sekundmedlet är golvet");
  kolla(n.nu == GOLV_DB && n.jamn == GOLV_DB && n.topp == GOLV_DB, "alla nivåer är golvet: %.1f %.1f %.1f", n.nu, n.jamn,
        n.topp);
  kolla(n.ingaData, "tystnad märks som inga data");
  kolla(n.klippta == 0, "inget klippt");
  printf("  Alla nivåer %.0f dB, och sekunden märks som utan data.\n", n.sekund);
}

void provLikspanning() {
  printf("Likspänning\n");
  ljudniva::Niva n{};
  auto s = sekunder(std::vector<int32_t>(TAKT * 3, 1000000), TAKT, 400, &n);
  kolla(s.size() == 3 && s[0] == GOLV_DB && s[2] == GOLV_DB, "fast likspänning ger golvet från första sekunden: %.2f", s[0]);
  kolla(n.ingaData, "fast likspänning märks som inga data");

  // Sinus med och utan likspänning ska ge samma nivå.
  auto utan = sekunder(sinus(0.05, 1000, TAKT, 3.0));
  auto med = sekunder(sinus(0.05, 1000, TAKT, 3.0, 0.3));
  kolla(nara(utan[2], med[2], 0.001), "sinus med likspänning 0,3: %.4f mot %.4f dB", med[2], utan[2]);
  kolla(nara(utan[0], med[0], 0.001), "också första sekunden: %.4f mot %.4f dB", med[0], utan[0]);
  printf("  Sinus -26 dB med likspänning 30 %% av full nivå: %.4f dB. Utan: %.4f dB.\n", med[2], utan[2]);

  // Ett hopp i likspänningen ger en kort stöt och sedan golvet igen.
  std::vector<int32_t> hopp(TAKT * 4, 0);
  for (size_t i = TAKT + 123; i < hopp.size(); ++i) hopp[i] = 1000000;
  auto h = sekunder(hopp, TAKT, 400, &n);
  kolla(h.size() == 4 && std::isfinite(h[1]) && h[1] > GOLV_DB && h[1] < -20.0f, "hoppet syns i sin sekund: %.2f dB", h[1]);
  kolla(h[3] == GOLV_DB, "två sekunder efter hoppet är nivån golvet: %.2f", h[3]);
  printf("  Ett hopp på 12 %% av full nivå: %.1f dB i sin sekund, %.0f dB två sekunder senare.\n", h[1], h[3]);
}

void provKlick() {
  printf("Ett enstaka klick\n");
  std::vector<int32_t> p(TAKT * 5, 0);
  p[TAKT + 37] = FULL_NIVA - 1;
  ljudniva::Matare m;
  ljudniva::start(m, TAKT);
  float fonstret = GOLV_DB, toppEfter1 = 0, toppEfter3 = 0, jamnDirekt = 0, jamnEfter1 = 0;
  std::vector<float> s;
  bool allaTal = true;
  for (int i = 0; i < static_cast<int>(p.size()); i += F) {
    ljudniva::mata(m, p.data() + i, F);
    const ljudniva::Niva &n = ljudniva::niva(m);
    allaTal = allaTal && std::isfinite(n.nu) && std::isfinite(n.jamn) && std::isfinite(n.topp) && std::isfinite(n.sekund);
    if (i == TAKT) {
      fonstret = n.nu;
      jamnDirekt = n.jamn;
    }
    if (i == 2 * TAKT) {
      toppEfter1 = n.topp;
      jamnEfter1 = n.jamn;
    }
    if (i == 4 * TAKT) toppEfter3 = n.topp;
    if (n.sekunder != s.size()) s.push_back(n.sekund);
  }
  // Ett prov av F med full nivå: 10 * log10(2 / F). Av en sekund: 10 * log10(2 / TAKT).
  kolla(allaTal, "alla nivåer är vanliga tal");
  kolla(nara(fonstret, 10.0 * std::log10(2.0 / F), 0.1), "fönstret med klicket: %.2f dB", fonstret);
  kolla(nara(s[1], 10.0 * std::log10(2.0 / TAKT), 0.1), "sekunden med klicket: %.2f dB", s[1]);
  kolla(s[0] == GOLV_DB && s[3] == GOLV_DB, "före och två sekunder efter: golvet (%.1f, %.1f)", s[0], s[3]);
  kolla(nara(toppEfter1, fonstret, 0.01), "toppvärdet hålls efter en sekund: %.2f dB", toppEfter1);
  kolla(toppEfter3 < fonstret - 20.0f, "toppvärdet har fallit efter tre sekunder: %.2f dB", toppEfter3);
  kolla(nara(jamnDirekt - jamnEfter1, 8.7, 0.5), "utjämnad nivå faller cirka 8,7 dB på en sekund: %.2f", jamnDirekt - jamnEfter1);
  printf("  Fönstret %.1f dB, sekunden %.1f dB. Toppvärdet står kvar efter 1 s (%.1f dB) och har fallit efter 3 s (%.1f dB).\n",
         fonstret, s[1], toppEfter1, toppEfter3);
  printf("  Utjämnad nivå föll %.1f dB på första sekunden.\n", jamnDirekt - jamnEfter1);
}

void provFullNiva() {
  printf("Full nivå\n");
  ljudniva::Niva n{};
  auto s = sekunder(sinus(1.0, 1000, TAKT, 3.0), TAKT, 400, &n);
  kolla(nara(s[2], 0.0, 0.01), "sinus med full nivå: %.4f dB", s[2]);
  kolla(n.klippta > 0, "sinus med full nivå räknas som klippt (%u prov)", (unsigned)n.klippta);
  double sinusDb = s[2];

  std::vector<int32_t> fyrkant(TAKT * 3);
  for (size_t i = 0; i < fyrkant.size(); ++i) fyrkant[i] = (i / 8) % 2 ? FULL_NIVA - 1 : -FULL_NIVA;
  s = sekunder(fyrkant, TAKT, 400, &n);
  kolla(nara(s[2], 3.01, 0.02), "fyrkantvåg med full nivå: %.4f dB", s[2]);
  kolla(n.klippta == TAKT, "alla prov klippta: %u", (unsigned)n.klippta);
  double fyrkantDb = s[2];

  // Det starkaste som går: varannan högsta, varannan lägsta. Och värden
  // utanför 24 bitar, som inte ska finnas, får inte ge fel i räkningen.
  std::vector<int32_t> vaxlande(TAKT * 3), utanfor(TAKT * 3);
  for (size_t i = 0; i < vaxlande.size(); ++i) {
    vaxlande[i] = i % 2 ? FULL_NIVA - 1 : -FULL_NIVA;
    utanfor[i] = i % 2 ? INT32_MAX : INT32_MIN;
  }
  auto v = sekunder(vaxlande, TAKT, 400, &n);
  kolla(std::isfinite(v[2]) && nara(v[2], 3.01, 0.02), "växlande full nivå: %.4f dB", v[2]);
  kolla(std::isfinite(n.nu) && std::isfinite(n.jamn) && std::isfinite(n.topp), "alla nivåer är vanliga tal");
  auto u = sekunder(utanfor, TAKT, 400, &n);
  kolla(u[2] == v[2], "värden utanför 24 bitar hålls inom gränserna: %.4f dB", u[2]);
  printf("  Sinus %.3f dB, fyrkantvåg %.3f dB, växlande högsta och lägsta %.3f dB.\n", sinusDb, fyrkantDb, v[2]);

  kolla(ljudniva::effektTillDb(std::nanf("")) == GOLV_DB, "inte ett tal ger golvet");
  kolla(ljudniva::effektTillDb(-1.0f) == GOLV_DB, "negativ effekt ger golvet");
  kolla(nara(ljudniva::effektTillDb(ljudniva::dbTillEffekt(-37.5f)), -37.5, 0.0001), "dB till effekt och tillbaka");
}

void provBlock() {
  printf("Block av olika storlek\n");
  auto p = vittBrus(0.01, TAKT * 3 + 77, 5);
  for (size_t i = 0; i < p.size(); ++i) p[i] += tillProv(0.02 * std::sin(2.0 * PI * 440.0 * static_cast<double>(i) / TAKT));
  ljudniva::Niva grund{};
  sekunder(p, TAKT, 1, &grund);
  for (int block : {7, 256, 400, 1000, 16000, 50000}) {
    ljudniva::Niva n{};
    sekunder(p, TAKT, block, &n);
    kolla(memcmp(&n, &grund, sizeof(n)) == 0, "block om %d prov ger samma nivåer som ett prov i taget", block);
  }
  printf("  Block om 1, 7, 256, 400, 1000, 16 000 och 50 000 prov ger exakt samma nivåer.\n");
}

void provUtjamning() {
  printf("Utjämning och toppvärde\n");
  // Två sekunder svagt, två starkt, fyra svagt.
  auto p = sinus(0.001, 1000, TAKT, 8.0);
  auto stark = sinus(0.1, 1000, TAKT, 2.0);
  for (size_t i = 0; i < stark.size(); ++i) p[2 * TAKT + i] = stark[i];
  ljudniva::Matare m;
  ljudniva::start(m, TAKT);
  float efter100ms = 0, nerEfter1s = 0, toppEfter1s = 0, toppEfter3s = 0;
  bool toppAldrigUnder = true;
  for (int i = 0; i < static_cast<int>(p.size()); i += F) {
    ljudniva::mata(m, p.data() + i, F);
    const ljudniva::Niva &n = ljudniva::niva(m);
    toppAldrigUnder = toppAldrigUnder && n.topp >= n.jamn && n.topp >= n.nu;
    if (i == 2 * TAKT + 3 * F) efter100ms = n.jamn;
    if (i == 5 * TAKT - F) {
      nerEfter1s = n.jamn;
      toppEfter1s = n.topp;
    }
    if (i == 7 * TAKT - F) toppEfter3s = n.topp;
  }
  kolla(nara(efter100ms, -20.0, 1.0), "uppåt: inom 1 dB efter 100 ms (%.2f dB)", efter100ms);
  kolla(nara(nerEfter1s, -20.0 - 8.7, 0.6), "nedåt: cirka 8,7 dB på en sekund (%.2f dB)", nerEfter1s);
  kolla(nara(toppEfter1s, -20.0, 0.1), "toppvärdet står kvar en sekund efter att ljudet tystnat: %.2f dB", toppEfter1s);
  kolla(toppEfter3s < -40.0f, "och har fallit efter tre sekunder: %.2f dB", toppEfter3s);
  kolla(toppAldrigUnder, "toppvärdet är aldrig under nivån");
  printf("  Från -60 till -20 dB: %.1f dB efter 100 ms. Tillbaka: %.1f dB efter 1 s. Toppvärdet %.1f dB efter 1 s, %.1f dB efter 3 s.\n",
         efter100ms, nerEfter1s, toppEfter1s, toppEfter3s);
}

struct Spridning {
  double medel, lagst, hogst, avvikelse;
};

Spridning spridning(const std::vector<float> &v, size_t fran) {
  Spridning s{0, 1e9, -1e9, 0};
  size_t n = v.size() - fran;
  for (size_t i = fran; i < v.size(); ++i) {
    s.medel += v[i];
    s.lagst = std::min(s.lagst, static_cast<double>(v[i]));
    s.hogst = std::max(s.hogst, static_cast<double>(v[i]));
  }
  s.medel /= static_cast<double>(n);
  for (size_t i = fran; i < v.size(); ++i) s.avvikelse += (v[i] - s.medel) * (v[i] - s.medel);
  s.avvikelse = std::sqrt(s.avvikelse / static_cast<double>(n));
  return s;
}

// Som på kortet: ett tryck, två sekunder som hoppas över och tre som blir
// referens. Sedan en ny mätning, där de tre sista hela sekunderna jämförs.
// Av referenssignalen används de fem första sekunderna.
bool jamfor(const std::vector<int32_t> &referens, const std::vector<int32_t> &matning, float *skillnadDb) {
  ljudniva::Jamforelse j;
  ljudniva::start(j);
  ljudniva::borjaMata(j);
  bool klar = false;
  std::vector<int32_t> fem(referens.begin(), referens.begin() + 5 * TAKT);
  for (float s : sekunder(fem)) klar = ljudniva::nySekund(j, s) || klar;
  if (!klar) return false;
  for (float s : sekunder(matning)) ljudniva::nySekund(j, s);
  return ljudniva::skillnad(j, skillnadDb);
}

void provBrus() {
  printf("Medelvärdet över en sekund, med brus\n");
  const int SEK = 60;
  double eff = std::pow(10.0, -50.0 / 20.0) * std::sqrt(0.5);   // -50 dB

  auto vitt = sekunder(vittBrus(eff, TAKT * SEK, 1));
  Spridning v = spridning(vitt, 1);
  kolla(nara(v.medel, -50.0, 0.05), "vitt brus -50 dB: medel %.3f dB", v.medel);
  kolla(v.hogst - v.lagst < 0.3, "vitt brus: sekunderna skiljer %.3f dB", v.hogst - v.lagst);
  printf("  Vitt brus, %d sekunder: medel %.3f dB, lägst %.3f, högst %.3f, standardavvikelse %.3f dB.\n", SEK - 1, v.medel,
         v.lagst, v.hogst, v.avvikelse);

  auto rosa = sekunder(rosaBrus(eff, TAKT * SEK, 2));
  Spridning r = spridning(rosa, 1);
  kolla(r.hogst - r.lagst < ljudniva::STADIG_DB, "rosa brus: sekunderna skiljer %.3f dB", r.hogst - r.lagst);
  printf("  Rosa brus, %d sekunder: medel %.3f dB, lägst %.3f, högst %.3f, standardavvikelse %.3f dB.\n", SEK - 1, r.medel,
         r.lagst, r.hogst, r.avvikelse);

  // Samma brus två gånger, mätt som på kortet: tre sekunder blir referens
  // och tre sekunder jämförs mot den.
  //   Samma prov: bruset spelas en gång till, men mätningen börjar 0,37 s
  //   senare, så att fönster och sekunder delas på andra ställen.
  //   Ny stund: samma sorts brus med samma styrka, men andra prov. Så är det
  //   när en telefon spelar brus och mätningarna görs efter varandra.
  // Varje sort är ett enda långt brus, som en ljudfil som spelas, och
  // försöken är bitar ur det, sex sekunder var.
  const int FORSOK = 40;
  const int BIT = TAKT * 6;
  double sammaProv[2] = {0, 0}, nyStund[2] = {0, 0};
  for (int sort = 0; sort < 2; ++sort) {
    auto langt = sort ? rosaBrus(eff, BIT * (FORSOK + 1), 10) : vittBrus(eff, BIT * (FORSOK + 1), 10);
    for (int f = 0; f < FORSOK; ++f) {
      std::vector<int32_t> a(langt.begin() + f * BIT, langt.begin() + (f + 1) * BIT);
      std::vector<int32_t> b(a.begin() + TAKT * 37 / 100, a.begin() + TAKT * 37 / 100 + 5 * TAKT);
      std::vector<int32_t> c(langt.begin() + (f + 1) * BIT, langt.begin() + (f + 2) * BIT);
      float d = 0.0f;
      kolla(jamfor(a, b, &d), "jämförelsen blev klar");
      sammaProv[sort] = std::max(sammaProv[sort], static_cast<double>(std::fabs(d)));
      kolla(jamfor(a, c, &d), "jämförelsen blev klar");
      nyStund[sort] = std::max(nyStund[sort], static_cast<double>(std::fabs(d)));
    }
  }
  kolla(sammaProv[0] < 0.1 && nyStund[0] < 0.2, "vitt brus två gånger: %.3f och %.3f dB", sammaProv[0], nyStund[0]);
  kolla(sammaProv[1] < 0.3 && nyStund[1] < 0.5, "rosa brus två gånger: %.3f och %.3f dB", sammaProv[1], nyStund[1]);
  printf("  Samma brus två gånger, tre sekunder mot tre, största skillnad av %d försök:\n", FORSOK);
  printf("    vitt brus: %.3f dB med samma prov, %.3f dB vid en ny stund.\n", sammaProv[0], nyStund[0]);
  printf("    rosa brus: %.3f dB med samma prov, %.3f dB vid en ny stund.\n", sammaProv[1], nyStund[1]);

  // Samma prov med halva amplituden ska visa -6,02 dB.
  auto a = vittBrus(eff, TAKT * 5, 77);
  std::vector<int32_t> halv(a.size());
  for (size_t i = 0; i < a.size(); ++i) halv[i] = a[i] / 2;
  float d = 0.0f;
  kolla(jamfor(a, halv, &d) && nara(d, -6.02, 0.05), "halverat brus: %.3f dB", d);
  kolla(ljudniva::bedom(d) == ljudniva::MYCKET_LAGRE && ljudniva::prickar(d) == 6, "halverat brus bedöms som mycket lägre, 6 prickar");
  printf("  Samma brus med halva amplituden: %.3f dB (väntat -6,02).\n", d);
}

void provJamforelse() {
  printf("Jämförelsens gång\n");
  ljudniva::Jamforelse j;
  ljudniva::start(j);
  float d = 0, m = 0, s = 0;
  kolla(!ljudniva::skillnad(j, &d) && !ljudniva::medel(j, &m, &s), "ingenting från start");
  ljudniva::nySekund(j, -50.0f);
  ljudniva::nySekund(j, -50.0f);
  kolla(!ljudniva::medel(j, &m, &s), "två sekunder räcker inte");
  ljudniva::nySekund(j, -50.5f);
  kolla(ljudniva::medel(j, &m, &s) && nara(m, -50.16, 0.01) && nara(s, 0.5, 0.001), "medel %.3f, spridning %.3f", m, s);
  kolla(!ljudniva::skillnad(j, &d), "ingen skillnad utan referens");

  // Ett tryck: två sekunder hoppas över, sedan tre som mäts.
  ljudniva::borjaMata(j);
  kolla(!ljudniva::nySekund(j, -20.0f), "sekunden med trycket hoppas över");
  ljudniva::fingerNere(j);   // fingret är kvar: börja om väntan
  kolla(!ljudniva::nySekund(j, -20.0f), "fingret kvar");
  kolla(!ljudniva::nySekund(j, -25.0f), "sekunden efter släppet hoppas över");
  kolla(!ljudniva::nySekund(j, -48.0f) && !ljudniva::nySekund(j, -48.2f), "två sekunder mätta");
  kolla(!ljudniva::skillnad(j, &d), "ingen skillnad medan referensen mäts");
  kolla(ljudniva::nySekund(j, -48.1f), "tredje sekunden gör referensen klar");
  kolla(j.harReferens && nara(j.referens, -48.1, 0.01), "referensen %.3f dB", j.referens);
  kolla(ljudniva::skillnad(j, &d) && nara(d, 0.0, 0.0001), "skillnaden är noll direkt efteråt: %.4f", d);

  // Ostadigt ljud blir ingen referens. Mätningen väntar tills tre sekunder i följd är lika.
  ljudniva::borjaMata(j);
  ljudniva::nySekund(j, -40.0f);
  ljudniva::nySekund(j, -40.0f);
  kolla(!ljudniva::nySekund(j, -40.0f) && !ljudniva::nySekund(j, -44.0f) && !ljudniva::nySekund(j, -40.5f), "ostadigt: väntar");
  kolla(!ljudniva::nySekund(j, -40.2f), "fortfarande en avvikande sekund bland de tre");
  kolla(ljudniva::nySekund(j, -40.4f), "tre lika i följd: klar");
  kolla(nara(j.referens, -40.37, 0.01), "referensen %.3f dB", j.referens);

  // Tystnad blir ingen referens, och den gamla finns kvar om mätningen avbryts.
  ljudniva::borjaMata(j);
  for (int i = 0; i < 8; ++i) kolla(!ljudniva::nySekund(j, GOLV_DB), "tystnad blir ingen referens");
  ljudniva::avbrytMatning(j);
  kolla(j.harReferens && nara(j.referens, -40.37, 0.01), "den gamla referensen finns kvar");

  ljudniva::taBortReferens(j);
  kolla(!ljudniva::skillnad(j, &d), "ingen skillnad när referensen är borttagen");
  ljudniva::sattReferens(j, -45.0f);
  for (int i = 0; i < 3; ++i) ljudniva::nySekund(j, -52.0f);
  kolla(ljudniva::skillnad(j, &d) && nara(d, -7.0, 0.001), "referens ur minnet: skillnad %.3f dB", d);

  kolla(ljudniva::bedom(0.0f) == ljudniva::LIKA && ljudniva::bedom(-2.9f) == ljudniva::LIKA && ljudniva::bedom(2.9f) == ljudniva::LIKA,
        "under 3 dB: lika");
  kolla(ljudniva::bedom(-3.0f) == ljudniva::LAGRE && ljudniva::bedom(-5.9f) == ljudniva::LAGRE, "3 till 6 dB lägre");
  kolla(ljudniva::bedom(-6.0f) == ljudniva::MYCKET_LAGRE && ljudniva::bedom(-40.0f) == ljudniva::MYCKET_LAGRE, "från 6 dB lägre");
  kolla(ljudniva::bedom(3.0f) == ljudniva::HOGRE, "från 3 dB högre");
  kolla(ljudniva::prickar(0.4f) == 0 && ljudniva::prickar(-0.6f) == 1 && ljudniva::prickar(-4.4f) == 4 &&
            ljudniva::prickar(7.5f) == 8 && ljudniva::prickar(-30.0f) == 12 && ljudniva::prickar(std::nanf("")) == 12,
        "prickar");
  printf("  Väntan efter tryck, ostadigt ljud, tystnad, avbruten mätning och referens ur minnet fungerar.\n");
}

void provKanal() {
  printf("Kanalval\n");
  ljudniva::Kanalval k;
  ljudniva::start(k);
  std::vector<int32_t> hoger(2 * F, 0), vanster(2 * F, 0), tomt(2 * F, 0), bada(2 * F, 0);
  for (int i = 0; i < F; ++i) {
    hoger[2 * i + 1] = (i * 37 - 5000) * 256;
    vanster[2 * i] = (i * 37 - 5000) * 256;
    bada[2 * i] = 256;
    bada[2 * i + 1] = (i * 37 - 5000) * 256;
  }
  kolla(k.kanal == ljudniva::KANAL_HOGER && !k.avgjord, "börjar med höger kanal");
  bool bytt = false;
  for (int i = 0; i < 40; ++i) bytt = ljudniva::kanalKoll(k, hoger.data(), F, TAKT) || bytt;
  kolla(!bytt && k.avgjord && k.harData && k.kanal == ljudniva::KANAL_HOGER, "data i höger: stannar i höger");
  for (int i = 0; i < 40; ++i) bytt = ljudniva::kanalKoll(k, bada.data(), F, TAKT) || bytt;
  kolla(!bytt && k.kanal == ljudniva::KANAL_HOGER, "data i båda: stannar i höger");
  for (int i = 0; i < 39; ++i) bytt = ljudniva::kanalKoll(k, vanster.data(), F, TAKT) || bytt;
  kolla(!bytt, "byter inte förrän en hel sekund har gått");
  kolla(ljudniva::kanalKoll(k, vanster.data(), F, TAKT) && k.kanal == ljudniva::KANAL_VANSTER && k.harData, "data bara i vänster: byter");
  for (int i = 0; i < 40; ++i) bytt = ljudniva::kanalKoll(k, tomt.data(), F, TAKT) || bytt;
  kolla(!bytt && !k.harData && k.kanal == ljudniva::KANAL_VANSTER, "inga data alls: stannar, och säger att data saknas");
  // Skräp i de åtta lägsta bitarna är inte data.
  std::vector<int32_t> skrap(2 * F, 0x7F);
  ljudniva::start(k);
  for (int i = 0; i < 40; ++i) ljudniva::kanalKoll(k, skrap.data(), F, TAKT);
  kolla(k.avgjord && !k.harData, "skräp i de lägsta bitarna räknas inte som data");
  printf("  Höger väljs när den har data, vänster bara när höger är tom i en hel sekund.\n");
}

}  // namespace

int main() {
  provOrd();
  provSinus();
  provTystnad();
  provLikspanning();
  provKlick();
  provFullNiva();
  provBlock();
  provUtjamning();
  provBrus();
  provJamforelse();
  provKanal();
  printf("\n%d kontroller, %d fel.\n", kontroller, fel);
  return fel == 0 ? 0 : 1;
}
