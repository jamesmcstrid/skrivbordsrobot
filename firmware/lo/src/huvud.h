// huvud: beteendet styr huvudet. Kopplar ihop kopplingen och ansiktet med
// modulerna rorelse och servo, så som skissens huvudSteg gör
// (docs/beteende-skiss.html, B10, B14, B15).
//
// Varje bild:
//   1. Blicken (ansikte::blickNu, före förskjutningen), uttrycket, styrkan,
//      hoppet, reaktionen, fingret och vält går in i rorelse.
//   2. rorelse och servo räknar i steg om högst K.stegMax (20 ms, servopulsens
//      takt), som skissen. Reaktionen ges bara i det första steget.
//   3. Ansiktet får lutningen och förskjutningen av blicken
//      (ansikte::lutning och ansikte::blickForskjutning), före ansikte::steg.
//   4. Pulsen till varje servo kommer ut i steg av 16384, för lim-ledc.
//
// Start utan ryck (granskningen del 5): servona startas först när skyddet
// tillåter dem och sensorn har lärt sig upprätt läge med huvudet stilla, eller
// efter K.startVantaMax sekunder. Fram till dess rörs servostiften inte, och
// ansiktet ritas som utan huvud. Första pulsen läggs där huvudet antas stå:
// vridningen i mittläget och lutningen i viloläget, eller den lutning som
// getts med mattLutning. Sedan går huvudet mjukt till uttryckets hållning.
//
// Spärr: när skyddet inte tillåter servona (säkert läge) startas de aldrig.
// Slutar skyddet tillåta dem efter start tas pulsen bort direkt.
//
// Vält: rorelse gör nödstopp i servo, och pulsen är borta i samma bild. Inget
// rör sig förrän Lo står igen.
//
// Ingen Arduino-kod, så kopplingen går att provköra på en dator
// (test/huvud-prov.cpp och kedjan i test/kedja-prov.cpp).
#pragma once

#include <stdint.h>

namespace huvud {

struct Konstanter {
  float stegMax = 0.02f;         // sekunder. Längsta steg för rorelse och servo, som skissens huvudSteg
  float startVantaMax = 10.0f;   // sekunder. Så länge väntar servona på att sensorn ska bli redo
};

extern const Konstanter K;

enum class Lage : uint8_t {
  vantar,    // servona har inte startat: väntar på skyddet eller sensorn
  sparrat,   // skyddet tillåter inte servona. Före start: stiften orörda
  gar,       // servona är igång
  stoppat,   // Lo ligger: nödstopp, ingen puls
};

struct In {
  float t = 0;               // ansiktets klocka, för ansikte::hoppar
  float dt = 0;              // sekunder sedan förra bilden
  bool tillatna = false;     // skyddet tillåter servona (servonFarRora i main.cpp)
  bool sensorRedo = false;   // sensorn har lärt sig upprätt läge, eller finns inte
  bool valt = false;         // Lo ligger: beteendet eller sinnen säger det
  bool beroring = false;     // ett finger ligger på skärmen
  int uttryck = 0;           // beteende::Uttryck
  float styrka = 1;          // uttryckets styrka, 0 till 1
  int reaktion = 0;          // beteende::Reaktion, bara i den bild den händer
};

struct Ut {
  bool kopplaIn = false;     // sant i den bild servona startas: anropa lim::start() före pulsen
  bool skicka = false;       // servona är startade: skicka steg[] till lim::puls
  int steg[2] = {0, 0};      // pulsen för servo::VRID och servo::LUT i steg av 16384. 0 är ingen puls
};

// Nollställer allt: servona är inte startade. Anropas efter ansikte::start.
void start();

// En bild med värdena i inn. Anropas före koppling::bild, så att ansiktet
// får lutningen och förskjutningen före sitt steg.
Ut bild(const In &inn);

// En bild i Lo: läser uttrycket och styrkan ur kopplingen, vält ur beteendet
// och sinnen, fingret och sensorn ur uppfattning, och tar den reaktion som
// lämnats med reaktion() sedan förra bilden.
Ut bild(float t, float dt, bool tillatna);

// En händelse gav en reaktion i ansiktet (beteende::Reaktion). Sparas till
// nästa bild. Kommer flera före samma bild gäller den sista som inte är INGEN.
void reaktion(int r);

// Huvudets lutning, mätt utifrån, i grader. Tas bara emot när lutservot är
// utan puls, och första pulsen vid nästa återtag läggs där (B14). Anropas inte
// än: lutningen ur rörelsesensorn kräver att sensorns axlar i huvudet är
// kända, och det blir de i etapp 5. Fram till dess antas huvudet stå där det
// senast stod, och vid start i viloläget.
void mattLutning(float grader);

// B15: sant medan någon axel rör sig. sinnen läser inte knuff och lyft då.
bool ror();

Lage lage();
const char *namn(Lage l);

}  // namespace huvud
