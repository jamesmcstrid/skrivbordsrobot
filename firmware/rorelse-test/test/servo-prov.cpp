// Prov på datorn: modulen servo.
//
// Byggs två gånger av Makefile: med double (som skissen) och med float och
// C++11 (som på kortet). Skriver en rad per prov och slutar med 0 om allt gick
// igenom.
//
// Det som provas:
//   1. Rörelser från vila: börjar och slutar stilla, landar exakt på målet.
//   2. Nya mål mitt i rörelsen, tusentals slumpade: farten och accelerationen
//      överskrids aldrig, och varken läget eller farten hoppar.
//   3. Vilda kommandon: pulsen hamnar aldrig utanför mjukvarugränsen.
//   4. Släppa och ta tillbaka: första pulsen ligger där huvudet står.
//   5. Pulsen i steg om 1,22 mikrosekunder, mittläge och kalibrering.
//   6. För långsamma och för små rörelser görs inte (B10).

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

#include "servo.h"

using servo::K;
using servo::Lage;
using servo::LUT;
using servo::Tal;
using servo::VRID;

namespace {

int fel = 0;

void kolla(bool ok, const char *text) {
  printf("%s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}

// mulberry32, samma som i firmware/lo/test. Fast frö: samma förlopp varje gång.
unsigned int fro = 20261204u;
double slump() {
  fro += 0x6D2B79F5u;
  unsigned int t = (fro ^ (fro >> 15)) * (1u | fro);
  t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}
double mellan(double a, double b) { return a + (b - a) * slump(); }

#ifdef RORELSE_DOUBLE
const double EPS = 1e-9;      // avrundning i double
const char *const TALTYP = "double";
#else
const double EPS = 2e-3;      // avrundning i float: grader, och grader per sekund
const char *const TALTYP = "float";
#endif

double absd(double x) { return x < 0 ? -x : x; }

// Det som mäts medan en axel rör sig.
struct Matning {
  double storstFart = 0, storstAcc = 0, storstHopp = 0, storstUtanfor = 0;
  long steg = 0;
};

// Ett steg, och kontroll av det mot steget före. dt är sekunder.
void stega(double dt, Matning m[2]) {
  Lage fore[2] = {servo::lage(VRID), servo::lage(LUT)};
  servo::steg((Tal)dt);
  for (int i = 0; i < 2; ++i) {
    Lage nu = servo::lage(i);
    double v0 = fore[i].fart, v1 = nu.fart, dp = (double)nu.vinkel - (double)fore[i].vinkel;
    double fart = absd(v1) / (double)K.maxFart[i];
    double acc = absd(v1 - v0) / dt / (double)K.acc[i];
    // Läget ska ha flyttat sig så som farterna säger. Mellan två steg kan farten
    // som mest ha vänt en gång, och då skiljer det högst acc * dt * dt / 4.
    double hopp = absd(dp - (v0 + v1) / 2 * dt) - (double)K.acc[i] * dt * dt / 4;
    double utanfor = 0;
    if ((double)nu.vinkel > (double)K.mjukMax[i]) utanfor = (double)nu.vinkel - (double)K.mjukMax[i];
    if ((double)nu.vinkel < (double)K.mjukMin[i]) utanfor = (double)K.mjukMin[i] - (double)nu.vinkel;
    if (fart > m[i].storstFart) m[i].storstFart = fart;
    if (acc > m[i].storstAcc) m[i].storstAcc = acc;
    if (hopp > m[i].storstHopp) m[i].storstHopp = hopp;
    if (utanfor > m[i].storstUtanfor) m[i].storstUtanfor = utanfor;
    ++m[i].steg;
  }
}

// Pulsen ska ligga inom mjukvarugränsen med den kalibrering som gäller, och
// inom det servot tål. Svarar hur långt utanför den ligger, i mikrosekunder.
double pulsUtanfor(int i) {
  Lage l = servo::lage(i);
  if (!l.puls) return l.steg == 0 ? 0 : 1e9;   // utan puls ska steget vara noll
  if (l.steg == 0) return 1e9;
  Tal mitt, skala;
  int rikt;
  servo::kalibrering(i, &mitt, &skala, &rikt);
  double us = l.steg * 20000.0 / 16384.0;
  double a = (double)mitt + rikt * (double)skala * (double)K.mjukMin[i];
  double b = (double)mitt + rikt * (double)skala * (double)K.mjukMax[i];
  double lag = a < b ? a : b, hog = a < b ? b : a;
  if (lag < (double)K.pulsMin) lag = (double)K.pulsMin;
  if (hog > (double)K.pulsMax) hog = (double)K.pulsMax;
  if (us < lag) return lag - us;
  if (us > hog) return us - hog;
  return 0;
}

// ---------------------------------------------------------------- 1

void provFranVila() {
  const double dt = 0.02;
  int antal = 0, inteStilla = 0, inteFramme = 0, forLang = 0, forstaFlyttad = 0;
  Matning m[2];
  servo::nollstall();
  for (int n = 0; n < 4000; ++n) {
    int i = slump() < 0.5 ? VRID : LUT;
    double mal = mellan((double)K.mjukMin[i], (double)K.mjukMax[i]);
    double fart = mellan(10, (double)K.maxFart[i]);
    Lage fore = servo::lage(i);
    bool utanPuls = !fore.puls;
    servo::Svar svar = servo::gaTill(i, (Tal)mal, (Tal)fart);
    if (svar == servo::FOR_LITEN) continue;
    ++antal;
    // Första steget efter ett återtag: pulsen ligger där huvudet står, och farten är noll.
    stega(dt, m);
    Lage l = servo::lage(i);
    if (utanPuls && (l.vinkel != fore.vinkel || l.fart != 0 || !l.puls)) ++forstaFlyttad;
    double stracka = absd(mal - (double)fore.vinkel);
    double tak = stracka / fart + fart / (double)K.acc[i] + 0.2;   // längsta tänkbara tiden
    double tid = dt;
    while (servo::lage(i).ror && tid < tak + 1) {
      stega(dt, m);
      tid += dt;
    }
    l = servo::lage(i);
    if (l.ror || tid > tak) ++forLang;
    if (l.fart != 0) ++inteStilla;
    if (l.vinkel != (Tal)mal) ++inteFramme;
    // Vila en slumpad stund: ibland släpps servot, ibland inte.
    int vila = (int)mellan(0, 30);
    for (int k = 0; k < vila; ++k) stega(dt, m);
  }
  char text[200];
  snprintf(text, sizeof(text), "Från vila: %d rörelser. Alla slutar stilla och exakt på målet, inom tiden.", antal);
  kolla(antal > 3000 && inteStilla == 0 && inteFramme == 0 && forLang == 0, text);
  kolla(forstaFlyttad == 0, "Från vila: första pulsen efter ett återtag ligger där huvudet står, med farten noll.");
  snprintf(text, sizeof(text), "Från vila: högsta fart %.4f av gränsen, högsta acceleration %.4f av gränsen.",
           m[0].storstFart > m[1].storstFart ? m[0].storstFart : m[1].storstFart,
           m[0].storstAcc > m[1].storstAcc ? m[0].storstAcc : m[1].storstAcc);
  kolla(m[0].storstFart <= 1 + EPS && m[1].storstFart <= 1 + EPS && m[0].storstAcc <= 1 + EPS && m[1].storstAcc <= 1 + EPS, text);
}

// ---------------------------------------------------------------- 2

void provNyaMal() {
  Matning m[2];
  long kommandon = 0, mitti = 0;
  servo::nollstall();
  for (long n = 0; n < 400000; ++n) {
    // Tidssteget är oftast 20 ms, ibland ojämnt, som när en bild tar längre tid.
    double w = slump();
    double dt = w < 0.7 ? 0.02 : w < 0.95 ? mellan(0.002, 0.04) : mellan(0.04, 0.1);
    if (slump() < 0.08) {
      int i = slump() < 0.5 ? VRID : LUT;
      // Mål också utanför gränsen: de ska begränsas.
      double mal = mellan((double)K.mjukMin[i] - 20, (double)K.mjukMax[i] + 20);
      double fart = mellan(10, (double)K.maxFart[i] * 1.5);
      if (servo::lage(i).ror) ++mitti;
      servo::gaTill(i, (Tal)mal, (Tal)fart);
      ++kommandon;
    }
    stega(dt, m);
  }
  char text[240];
  snprintf(text, sizeof(text), "Nya mål: %ld kommandon på %ld steg, varav %ld mitt i en rörelse.", kommandon, m[0].steg, mitti);
  kolla(kommandon > 20000 && mitti > 5000, text);
  snprintf(text, sizeof(text), "Nya mål: högsta fart %.5f (vrid) och %.5f (lut) av gränsen.", m[0].storstFart, m[1].storstFart);
  kolla(m[0].storstFart <= 1 + EPS && m[1].storstFart <= 1 + EPS, text);
  snprintf(text, sizeof(text), "Nya mål: högsta acceleration %.5f (vrid) och %.5f (lut) av gränsen.", m[0].storstAcc, m[1].storstAcc);
  kolla(m[0].storstAcc <= 1 + EPS * 50 && m[1].storstAcc <= 1 + EPS * 50, text);
  snprintf(text, sizeof(text), "Nya mål: inget hopp i läget. Största avvikelse från det farterna säger: %.2g grader.",
           m[0].storstHopp > m[1].storstHopp ? m[0].storstHopp : m[1].storstHopp);
  kolla(m[0].storstHopp <= EPS && m[1].storstHopp <= EPS, text);
  kolla(m[0].storstUtanfor == 0 && m[1].storstUtanfor == 0, "Nya mål: läget lämnar aldrig mjukvarugränsen, inte heller när målet låg utanför.");
}

// ---------------------------------------------------------------- 3

double vild() {
  double u = slump();
  if (u < 0.05) return std::numeric_limits<double>::quiet_NaN();
  if (u < 0.10) return std::numeric_limits<double>::infinity();
  if (u < 0.15) return -std::numeric_limits<double>::infinity();
  if (u < 0.25) return mellan(-1e30, 1e30);
  if (u < 0.40) return mellan(-1e4, 1e4);
  if (u < 0.50) return 0;
  return mellan(-120, 120);
}

void provVilt() {
  long anrop = 0, pulser = 0;
  double varst = 0, varstVinkel = 0;
  int kalibreringar = 0;
  servo::nollstall();
  for (long n = 0; n < 600000; ++n) {
    double u = slump();
    int i = (int)mellan(-2, 4);   // också axlar som inte finns
    if (u < 0.20) servo::gaTill(i, (Tal)vild(), (Tal)vild());
    else if (u < 0.24) servo::hall(i, slump() < 0.5);
    else if (u < 0.28) servo::slapp(i);
    else if (u < 0.33) servo::matt(i, (Tal)vild());
    else if (u < 0.335) servo::nodstopp();
    else if (u < 0.35) servo::aterstall();
    else if (u < 0.37) servo::sattMinFart((Tal)vild());
    else if (u < 0.38) servo::sattSlappIVila(slump() < 0.7);
    else if (u < 0.40) {
      // Hälften rimliga kalibreringar, hälften vilda.
      bool ok;
      if (slump() < 0.5) ok = servo::kalibrera(i, (Tal)mellan(1300, 1700), (Tal)mellan(8, 13), slump() < 0.5 ? 1 : -1);
      else ok = servo::kalibrera(i, (Tal)vild(), (Tal)vild(), (int)mellan(-3, 3));
      if (ok) ++kalibreringar;
    } else if (u < 0.401) {
      servo::nollstall();
    }
    ++anrop;
    servo::steg(slump() < 0.9 ? (Tal)0.02 : (Tal)vild());
    for (int a = 0; a < 2; ++a) {
      double d = pulsUtanfor(a);
      if (d > varst) varst = d;
      Lage l = servo::lage(a);
      if (l.puls) ++pulser;
      double v = (double)l.vinkel;
      if (!(v >= (double)K.mjukMin[a] && v <= (double)K.mjukMax[a])) varstVinkel = 1e9;
      if (!std::isfinite((double)l.fart) || !std::isfinite((double)l.us)) varstVinkel = 1e9;
    }
  }
  char text[240];
  snprintf(text, sizeof(text),
           "Vilda kommandon: %ld anrop, %ld pulser, %d bytta kalibreringar. Längst utanför mjukvarugränsen: %.3g mikrosekunder.",
           anrop, pulser, kalibreringar, varst);
  // Med float kan gränsen själv avrundas en hårsmån. Ett steg är 1,22 mikrosekunder.
  kolla(pulser > 100000 && kalibreringar > 1000 && varst <= (EPS < 1e-6 ? 1e-9 : 0.01), text);
  kolla(varstVinkel == 0, "Vilda kommandon: läget är alltid ett tal inom mjukvarugränsen.");

  // Ytterlägena, exakt.
  servo::nollstall();
  bool ok = true;
  for (int a = 0; a < 2; ++a) {
    int lagst = servo::stegFor(a, K.mjukMin[a]), hogst = servo::stegFor(a, K.mjukMax[a]);
    for (int k = 0; k < 2000; ++k) {
      double v = vild();
      int s = servo::stegFor(a, (Tal)v);
      // Det som inte är ett tal ger ingen puls (0). Allt annat ligger inom gränsen.
      if (v != v ? s != 0 : (s < lagst || s > hogst)) ok = false;
    }
    if (servo::stegFor(a, (Tal)1e9) != hogst || servo::stegFor(a, (Tal)-1e9) != lagst) ok = false;
  }
  snprintf(text, sizeof(text), "Ytterlägena: vrid %d till %d steg (%.1f till %.1f mikrosekunder), lut %d till %d steg (%.1f till %.1f).",
           servo::stegFor(VRID, -1e9f), servo::stegFor(VRID, 1e9f), servo::stegFor(VRID, -1e9f) * 20000.0 / 16384,
           servo::stegFor(VRID, 1e9f) * 20000.0 / 16384, servo::stegFor(LUT, -1e9f), servo::stegFor(LUT, 1e9f),
           servo::stegFor(LUT, -1e9f) * 20000.0 / 16384, servo::stegFor(LUT, 1e9f) * 20000.0 / 16384);
  kolla(ok, text);
}

// ---------------------------------------------------------------- 4

void provSlappOchTa() {
  const Tal dt = (Tal)0.02;
  char text[240];

  // Efter en rörelse: puls i 0,3 s till, sedan ingen.
  servo::nollstall();
  servo::gaTill(VRID, 20, 60);
  int n = 0;
  while (servo::lage(VRID).ror && n < 500) {
    servo::steg(dt);
    ++n;
  }
  int medPuls = 0;
  while (servo::lage(VRID).puls && medPuls < 500) {
    servo::steg(dt);
    ++medPuls;
  }
  snprintf(text, sizeof(text), "Släpp: pulsen tas bort %.2f s efter att servot stannat (0,3 s), och steget är då 0.", medPuls * 0.02);
  kolla(medPuls >= 15 && medPuls <= 16 && servo::lage(VRID).steg == 0 && servo::lage(VRID).us == 0, text);

  // Vridningen: första pulsen efter återtag ligger på det senast kända läget.
  int vantat = servo::stegFor(VRID, 20);
  servo::gaTill(VRID, -30, 60);
  servo::steg(dt);
  int forsta = servo::lage(VRID).steg;
  servo::steg(dt);
  int andra = servo::lage(VRID).steg;
  snprintf(text, sizeof(text), "Ta tillbaka vrid: första pulsen %d steg där huvudet stod (%d), nästa %d.", forsta, vantat, andra);
  kolla(forsta == vantat && andra <= vantat && vantat - andra <= 1, text);

  // Lutningen: huvudet har sjunkit utan puls. Första pulsen läggs där sensorn säger.
  servo::nollstall();
  servo::gaTill(LUT, 16, 40);
  for (int k = 0; k < 100; ++k) servo::steg(dt);
  bool slappt = !servo::lage(LUT).puls;
  servo::matt(LUT, (Tal)3.5);   // sensorn: huvudet står på 3,5 grader
  vantat = servo::stegFor(LUT, (Tal)3.5);
  servo::gaTill(LUT, 10, 40);
  servo::steg(dt);
  forsta = servo::lage(LUT).steg;
  bool stilla = servo::lage(LUT).fart == 0 && servo::lage(LUT).vinkel == (Tal)3.5;
  int storstSteg = 0, fore = forsta;
  for (int k = 0; k < 100; ++k) {
    servo::steg(dt);
    int s = servo::lage(LUT).steg;
    if (s != 0 && abs(s - fore) > storstSteg) storstSteg = abs(s - fore);
    if (s != 0) fore = s;
  }
  snprintf(text, sizeof(text),
           "Ta tillbaka lut: släppt på 16, mätt till 3,5. Första pulsen %d steg (väntat %d), sedan högst %d steg per puls.",
           forsta, vantat, storstSteg);
  // 40 grader per sekund är 0,8 grader per puls, cirka 7 steg.
  kolla(slappt && stilla && forsta == vantat && storstSteg <= 8, text);

  // Ett mått medan servot har puls ska inte flytta något.
  servo::nollstall();
  servo::hall(LUT, true);
  servo::steg(dt);
  Tal fore2 = servo::lage(LUT).vinkel;
  servo::matt(LUT, -5);
  servo::steg(dt);
  kolla(servo::lage(LUT).vinkel == fore2 && servo::lage(LUT).puls, "Mätt läge tas inte emot medan servot har puls.");

  // Håll emot: ingen automatisk släppning förrän hållet tas bort.
  for (int k = 0; k < 200; ++k) servo::steg(dt);
  bool holl = servo::lage(LUT).puls && servo::lage(LUT).steg == servo::stegFor(LUT, fore2);
  servo::hall(LUT, false);
  int tills = 0;
  while (servo::lage(LUT).puls && tills < 500) {
    servo::steg(dt);
    ++tills;
  }
  snprintf(text, sizeof(text), "Håll emot: pulsen ligger kvar i 4 s, och tas bort %.2f s efter att hållet släppts.", tills * 0.02);
  kolla(holl && tills >= 1 && tills <= 16, text);

  // Utan automatisk släppning: pulsen ligger kvar tills slapp() anropas.
  servo::nollstall();
  servo::sattSlappIVila(false);
  servo::gaTill(VRID, 10, 60);
  for (int k = 0; k < 300; ++k) servo::steg(dt);
  bool kvar = servo::lage(VRID).puls;
  servo::slapp(VRID);
  for (int k = 0; k < 20; ++k) servo::steg(dt);
  kolla(kvar && !servo::lage(VRID).puls, "Utan automatisk släppning: pulsen ligger kvar tills släpp begärs.");

  // Nödstopp: pulsen bort i nästa steg, inga kommandon tas emot, och återtaget börjar där huvudet stod.
  servo::nollstall();
  servo::gaTill(VRID, 40, 60);
  for (int k = 0; k < 20; ++k) servo::steg(dt);
  Tal stod = servo::lage(VRID).vinkel;
  servo::nodstopp();
  servo::steg(dt);
  bool tyst = !servo::lage(VRID).puls && servo::lage(VRID).steg == 0 && servo::lage(VRID).fart == 0;
  bool nekat = servo::gaTill(VRID, 0, 60) == servo::STOPPAT;
  servo::hall(VRID, true);
  servo::steg(dt);
  tyst = tyst && !servo::lage(VRID).puls;
  servo::aterstall();
  servo::gaTill(VRID, 0, 60);
  servo::steg(dt);
  snprintf(text, sizeof(text), "Nödstopp mitt i en rörelse vid %.2f grader: pulsen bort direkt, kommandon nekas, återtaget börjar där.", (double)stod);
  kolla(tyst && nekat && stod > 5 && stod < 40 && servo::lage(VRID).vinkel == stod && servo::lage(VRID).steg == servo::stegFor(VRID, stod), text);
}

// ---------------------------------------------------------------- 5

void provPuls() {
  char text[240];
  servo::nollstall();
  int mittV = servo::stegFor(VRID, 0), mittL = servo::stegFor(LUT, 0);
  snprintf(text, sizeof(text), "Mittläget: vrid %d steg (%.2f mikrosekunder, mätt 1566), lut %d steg (%.2f, mätt 1545).",
           mittV, mittV * 20000.0 / 16384, mittL, mittL * 20000.0 / 16384);
  kolla(mittV == 1283 && mittL == 1266, text);

  // Pulsen växer med vinkeln, ett steg i taget när vinkeln går i små steg.
  bool vaxer = true;
  int storst = 0, olika = 0, fore = servo::stegFor(VRID, K.mjukMin[VRID]);
  for (int k = 1; k <= 9000; ++k) {
    int s = servo::stegFor(VRID, K.mjukMin[VRID] + (Tal)k / 100);
    if (s < fore) vaxer = false;
    if (s - fore > storst) storst = s - fore;
    if (s != fore) ++olika;
    fore = s;
  }
  double gradPerSteg = 90.0 / olika;
  snprintf(text, sizeof(text), "Upplösning: %d olika pulser över 90 grader, %.3f grader per steg. Med 10 bitar: %.2f grader.",
           olika + 1, gradPerSteg, (20000.0 / 1024) / (1900.0 / 180));
  kolla(vaxer && storst == 1 && gradPerSteg > 0.10 && gradPerSteg < 0.13, text);

  // Kalibrering: omvänd riktning speglar pulsen runt mittläget.
  bool ok = servo::kalibrera(VRID, 1500, 10, -1);
  int plus = servo::stegFor(VRID, 30), minus = servo::stegFor(VRID, -30), mitt = servo::stegFor(VRID, 0);
  snprintf(text, sizeof(text), "Kalibrering 1500 mikrosekunder, 10 per grad, omvänd: +30 ger %.1f och -30 ger %.1f mikrosekunder.",
           plus * 20000.0 / 16384, minus * 20000.0 / 16384);
  kolla(ok && mitt == 1229 && plus == 983 && minus == 1475, text);

  // Kalibreringar som ska nekas. Den gamla ska gälla efteråt.
  int nekade = 0;
  if (!servo::kalibrera(VRID, 700, 10, 1)) ++nekade;       // mjukvaruområdet ryms inte: 700 - 450 är under 500
  if (!servo::kalibrera(VRID, 2100, 10, 1)) ++nekade;      // 2100 + 450 är över 2400
  if (!servo::kalibrera(VRID, 1500, 30, 1)) ++nekade;      // orimlig skala
  if (!servo::kalibrera(VRID, 1500, 10, 0)) ++nekade;      // ingen riktning
  if (!servo::kalibrera(VRID, std::numeric_limits<Tal>::quiet_NaN(), 10, 1)) ++nekade;
  if (!servo::kalibrera(7, 1500, 10, 1)) ++nekade;         // axeln finns inte
  servo::gaTill(VRID, 20, 60);
  servo::steg((Tal)0.02);
  servo::steg((Tal)0.02);
  if (!servo::kalibrera(VRID, 1500, 10, 1)) ++nekade;      // mitt i en rörelse
  kolla(nekade == 7 && servo::stegFor(VRID, 30) == plus, "Kalibrering: sju orimliga nekas, och den gamla gäller kvar.");
}

// ---------------------------------------------------------------- 6

void provForLangsamt() {
  char text[240];
  servo::nollstall();
  bool a = servo::gaTill(VRID, 20, 5) == servo::FOR_LANGSAM && !servo::lage(VRID).puls;
  bool b = servo::gaTill(VRID, (Tal)0.3, 60) == servo::FOR_LITEN && !servo::lage(VRID).puls;
  bool c = servo::gaTill(VRID, (Tal)0.6, 60) == servo::OK;
  kolla(a, "En rörelse på 5 grader per sekund görs inte (under 10, B10), och servot får ingen puls.");
  // Minsta rörelsen från vila: toppfarten når 10 grader per sekund vid 10 * 10 / acc grader.
  snprintf(text, sizeof(text), "En rörelse på 0,3 grader görs inte, 0,6 grader görs. Gränsen: %.2f grader (vrid), %.2f (lut).",
           100.0 / (double)K.acc[VRID], 100.0 / (double)K.acc[LUT]);
  kolla(b && c, text);
  servo::nollstall();
  servo::sattMinFart(2);
  bool d = servo::gaTill(VRID, 20, 5) == servo::OK;
  Tal storst = 0;
  int n = 0;
  while (n < 400) {
    servo::steg((Tal)0.02);
    ++n;
    if (servo::lage(VRID).fart > storst) storst = servo::lage(VRID).fart;
    if (!servo::lage(VRID).ror) break;
  }
  snprintf(text, sizeof(text), "Med gränsen sänkt till 2 går det: 20 grader på %.2f s, högsta fart %.2f grader per sekund.", n * 0.02, (double)storst);
  kolla(d && storst <= 5 + (Tal)EPS && storst > (Tal)4.99 && n > 195 && n < 215, text);
  kolla(servo::gaTill(VRID, 60, 60) == servo::BEGRANSAT && servo::lage(VRID).mal == K.mjukMax[VRID],
        "Ett mål utanför mjukvarugränsen flyttas till gränsen, och svaret säger det.");
  kolla(servo::gaTill(5, 0, 60) == servo::OGILTIGT && servo::gaTill(VRID, 0, 0) == servo::OGILTIGT &&
            servo::gaTill(VRID, std::numeric_limits<Tal>::quiet_NaN(), 60) == servo::OGILTIGT,
        "Okänd axel, ingen fart och mål som inte är ett tal nekas.");
}

}  // namespace

int main() {
  printf("Modulen servo, tal i %s.\n", TALTYP);
  provFranVila();
  provNyaMal();
  provVilt();
  provSlappOchTa();
  provPuls();
  provForLangsamt();
  printf("%s\n", fel == 0 ? "Alla prov gick igenom." : "Prov gick inte igenom.");
  return fel == 0 ? 0 : 1;
}
