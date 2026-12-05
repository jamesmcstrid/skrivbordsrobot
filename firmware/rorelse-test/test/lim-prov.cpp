// Prov på datorn: main.cpp och lim-esp32servo.cpp mot de påhittade filerna i
// pahitt/. Inte en riktig kompilering mot Arduino-kärnan, men den fångar
// stavfel och fel typer, och visar att main.cpp håller takten och skickar det
// servo-modulen räknat fram.

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "Arduino.h"
#include "ESP32Servo.h"
#include "servo.h"

void setup();
void loop();

// ---------------------------------------------------------------- påhittat

namespace {
unsigned long klocka = 0;
std::string inmatning;
size_t lasplats = 0;
std::vector<std::string> utskrift;
struct Anrop {
  std::string vad;
  int a, b, c;
  unsigned long tid;
};
std::vector<Anrop> anrop;
void spara(const char *vad, int a = 0, int b = 0, int c = 0) { anrop.push_back(Anrop{vad, a, b, c, klocka}); }
}  // namespace

HardwareSerial Serial;
void HardwareSerial::begin(unsigned long baud) { spara("begin", (int)baud); }
int HardwareSerial::available(void) { return (int)(inmatning.size() - lasplats); }
int HardwareSerial::read(void) { return lasplats < inmatning.size() ? (unsigned char)inmatning[lasplats++] : -1; }
size_t HardwareSerial::println(const char *text) {
  utskrift.push_back(text);
  return strlen(text) + 2;
}
unsigned long millis(void) { return klocka; }
void delay(uint32_t ms) { klocka += ms; }

Servo::Servo() {}
int Servo::attach(int pin, int min, int max) {
  spara("attach", pin, min, max);
  return 1;
}
void Servo::writeTicks(int value) { spara("writeTicks", value); }
void Servo::release() { spara("release"); }
void Servo::setTimerWidth(int value) { spara("setTimerWidth", value); }
void Servo::setPeriodHertz(int hertz) { spara("setPeriodHertz", hertz); }

// ---------------------------------------------------------------- proven

namespace {
int fel = 0;
void kolla(bool ok, const char *text) {
  printf("%s %s\n", ok ? "ok  " : "FEL ", text);
  if (!ok) ++fel;
}
void kor(unsigned long ms) {
  unsigned long slut = klocka + ms;
  while (klocka < slut) {
    loop();
    klocka += 1;
  }
}
size_t forsta(const char *vad, size_t fran = 0) {
  for (size_t i = fran; i < anrop.size(); ++i)
    if (anrop[i].vad == vad) return i;
  return anrop.size();
}
}  // namespace

int main() {
  char text[200];
  printf("main.cpp och limmet mot påhittade Arduino-filer (inte en riktig kompilering).\n");
  setup();
  kolla(anrop.size() >= 5 && anrop[0].vad == "begin" && anrop[0].a == 115200 && anrop[1].vad == "setPeriodHertz" && anrop[1].a == 50 &&
            anrop[2].vad == "attach" && anrop[2].a == 18 && anrop[2].b == 500 && anrop[2].c == 2400 && anrop[3].vad == "setTimerWidth" &&
            anrop[3].a == 14 && anrop[4].vad == "release",
        "Start: 115200, 50 Hz, GPIO18 med 500 till 2400 us, 14 bitar efter attach, och ingen puls.");
  kolla(utskrift.size() > 10, "Start: hjälpen skrivs i monitorn.");

  kor(3000);
  kolla(forsta("writeTicks") == anrop.size(), "Utan kommando skickas ingen puls på 3 s.");

  size_t fore = anrop.size();
  inmatning += "30\r\n";
  kor(3000);
  size_t i = forsta("writeTicks", fore);
  int mitt = servo::stegFor(servo::VRID, 0), mal = servo::stegFor(servo::VRID, 30);
  int storst = 0, antal = 0, sista = 0;
  bool inom = true;
  for (size_t k = i; k < anrop.size(); ++k) {
    if (anrop[k].vad != "writeTicks") continue;
    ++antal;
    if (anrop[k].a < servo::stegFor(servo::VRID, -45) || anrop[k].a > servo::stegFor(servo::VRID, 45)) inom = false;
    if (sista != 0 && anrop[k].a - sista > storst) storst = anrop[k].a - sista;
    sista = anrop[k].a;
  }
  snprintf(text, sizeof(text), "30: första pulsen %d steg (mitten %d), sista %d (30 grader: %d), %d olika pulser, högst %d steg i taget.",
           i < anrop.size() ? anrop[i].a : -1, mitt, sista, mal, antal, storst);
  // 60 grader per sekund är 1,2 grader per steg om 20 ms, cirka 10,4 pulssteg.
  kolla(i < anrop.size() && anrop[i].a == mitt && sista == mal && inom && storst <= 11 && antal > 30, text);
  size_t r = forsta("release", i);
  kolla(r < anrop.size(), "Efter rörelsen släpps servot (release).");

  // Takten: 50 steg per sekund. Rörelsen på 30 grader tar 0,8 s, plus väntan på 0,3 s.
  unsigned long t0 = anrop[i].tid, t1 = anrop[r].tid;
  snprintf(text, sizeof(text), "Takten: från första pulsen till släpp %lu ms (väntat cirka 1140).", t1 - t0);
  kolla(t1 - t0 > 1080 && t1 - t0 < 1200, text);

  // En lång paus i slingan: högst fem steg tas igen, sedan fortsätter takten.
  fore = anrop.size();
  inmatning += "g -30 60\n";
  kor(5);
  klocka += 400;
  kor(2000);
  kolla(forsta("writeTicks", fore) < anrop.size() && servo::lage(servo::VRID).vinkel == -30,
        "Efter en paus på 0,4 s i slingan går rörelsen klart.");
  kolla(utskrift.back().find("Släppt") != std::string::npos || utskrift.back().find("Framme") != std::string::npos ||
            utskrift.back().find("vrid") != std::string::npos,
        "Loggen skriver vinkel och puls.");

  printf("%s\n", fel == 0 ? "Alla prov gick igenom." : "Prov gick inte igenom.");
  return fel == 0 ? 0 : 1;
}
