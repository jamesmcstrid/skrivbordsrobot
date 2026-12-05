// huvud: beteendet styr huvudet. Se huvud.h.

#include "huvud.h"

#include <math.h>

#include "ansikte.h"
#include "beteende.h"
#include "koppling.h"
#include "rorelse.h"
#include "servo.h"
#include "uppfattning.h"

namespace huvud {

const Konstanter K = Konstanter();

namespace {

// rorelse har ansiktets uttryck och beteendets reaktioner, i samma ordning.
static_assert((int)rorelse::ANTAL_UTTRYCK == (int)ansikte::ANTAL_UTTRYCK, "rorelse och ansikte har olika uttryck");
static_assert((int)rorelse::SOVER == (int)ansikte::SOVER && (int)rorelse::LYSSNAR == (int)ansikte::LYSSNAR,
              "rorelse och ansikte har uttrycken i olika ordning");
static_assert((int)rorelse::INGEN == (int)beteende::INGEN && (int)rorelse::KISAR == (int)beteende::KISAR &&
                  (int)rorelse::TITTAR == (int)beteende::TITTAR && (int)rorelse::HOPPAR == (int)beteende::HOPPAR,
              "rorelse och beteende har reaktionerna i olika ordning");

// Beteendets uttryck i rorelses (och ansiktets) ordning, som i koppling.cpp.
const int TILL_RORELSE[beteende::ANTAL_UTTRYCK] = {
    rorelse::VAKEN, rorelse::NYFIKEN, rorelse::GLAD, rorelse::FORVANAD, rorelse::SKEPTISK,
    rorelse::TROTT, rorelse::GRATER, rorelse::SVETTAS, rorelse::SOVER};

bool startad = false;          // servona har startats
bool sparr = false;            // efter start: skyddet tillåter inte servona längre
bool tillatnaSenast = false;   // för lage() före start
float vantat = 0.0f;           // sekunder före start
bool harMatt = false;          // en lutning har mätts utifrån
float matt = 0.0f;
int vantande = beteende::INGEN;   // reaktionen till nästa bild

// Ansiktet som utan huvud: uttryckets egen lutning och ingen förskjutning.
void utanHuvud() {
  ansikte::lutning(false, 0.0f);
  ansikte::blickForskjutning(0.0f, 0.0f);
}

Ut pulsen() {
  Ut u;
  u.skicka = true;
  u.steg[servo::VRID] = servo::lage(servo::VRID).steg;
  u.steg[servo::LUT] = servo::lage(servo::LUT).steg;
  return u;
}

}  // namespace

void start() {
  servo::nollstall();
  rorelse::nollstall();
  startad = false;
  sparr = false;
  tillatnaSenast = false;
  vantat = 0.0f;
  harMatt = false;
  matt = 0.0f;
  vantande = beteende::INGEN;
  utanHuvud();
}

Ut bild(const In &inn) {
  float dt = inn.dt;
  if (!(dt > 0.0f)) dt = 0.0f;
  if (dt > 1.0f) dt = 1.0f;
  tillatnaSenast = inn.tillatna;
  bool kopplaIn = false;

  if (!startad) {
    vantat += dt;
    if (!inn.tillatna || !(inn.sensorRedo || vantat >= K.startVantaMax)) {   // stiften rörs inte
      utanHuvud();
      return Ut();
    }
    // Start utan ryck: ingen puls än. Vridningen står i mittläget och lutningen i
    // viloläget, eller där den mättes. Första pulsen läggs där, och sedan går
    // huvudet mjukt till hållningen.
    startad = true;
    sparr = false;
    servo::nollstall();
    rorelse::nollstall();
    if (harMatt) servo::matt(servo::LUT, matt);
    kopplaIn = true;
  }

  if (!inn.tillatna) {   // skyddet tar tillbaka servona: pulsen bort direkt
    if (!sparr) {
      sparr = true;
      servo::nodstopp();
    }
    servo::steg(0.0f);   // räknar om pulsen, som nu är 0
    utanHuvud();
    Ut u = pulsen();
    u.kopplaIn = kopplaIn;
    return u;
  }
  if (sparr) {
    sparr = false;
    servo::aterstall();
    rorelse::nollstall();
  }

  // rorelse och servo i steg om högst K.stegMax, som skissens huvudSteg.
  int n = (int)ceilf(dt / K.stegMax - 1e-4f);
  if (n < 1) n = 1;
  float h = dt / (float)n;
  float bx = 0.0f, by = 0.0f;
  ansikte::blickNu(&bx, &by);   // blicken före förskjutningen
  rorelse::In ri;
  ri.blickX = bx;
  ri.blickY = by;
  ri.uttryck = inn.uttryck >= 0 && inn.uttryck < beteende::ANTAL_UTTRYCK ? TILL_RORELSE[inn.uttryck] : (int)rorelse::VAKEN;
  ri.styrka = inn.styrka;
  ri.hoppar = ansikte::hoppar(inn.t);
  ri.beroring = inn.beroring;
  ri.valt = inn.valt;
  for (int i = 0; i < n; ++i) {
    ri.reaktion = i == 0 ? inn.reaktion : (int)rorelse::INGEN;
    rorelse::steg(h, ri);
    servo::steg(h);
  }

  const rorelse::Ut &ru = rorelse::ut();
  ansikte::lutning(true, ru.sned);
  ansikte::blickForskjutning(ru.flyttX, ru.flyttY);
  Ut u = pulsen();
  u.kopplaIn = kopplaIn;
  return u;
}

Ut bild(float t, float dt, bool tillatna) {
  In inn;
  inn.t = t;
  inn.dt = dt;
  inn.tillatna = tillatna;
  bool sensor = uppfattning::sensorFinns();
  sinnen::Lage l = uppfattning::lage();
  inn.sensorRedo = !sensor || l.redo;
  inn.valt = beteende::tillstand().valt || (sensor && l.valt);   // en tappad sensor säger inget om vält
  inn.beroring = uppfattning::finger().nere;
  inn.uttryck = koppling::uttryck();
  inn.styrka = koppling::styrka();
  inn.reaktion = vantande;
  vantande = beteende::INGEN;
  return bild(inn);
}

void reaktion(int r) {
  if (r != beteende::INGEN) vantande = r;
}

void mattLutning(float grader) {
  if (!(grader == grader)) return;   // inte ett tal
  harMatt = true;
  matt = grader;
  if (startad) servo::matt(servo::LUT, grader);   // tas bara emot utan puls
}

bool ror() { return startad && !sparr && servo::ror(); }

Lage lage() {
  if (!startad) return tillatnaSenast ? Lage::vantar : Lage::sparrat;
  if (sparr) return Lage::sparrat;
  if (servo::stoppad()) return Lage::stoppat;
  return Lage::gar;
}

const char *namn(Lage l) {
  switch (l) {
    case Lage::vantar: return "väntar på start";
    case Lage::sparrat: return "spärrade";
    case Lage::gar: return "igång";
    case Lage::stoppat: return "stoppade, Lo ligger";
  }
  return "";
}

}  // namespace huvud
