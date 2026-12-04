// Kopplar ihop beteendet med ansiktet. Se koppling.h.

#include "koppling.h"

#include <math.h>

#include "ansikte.h"

namespace koppling {
namespace {

using beteende::K;

// Modellens uttryck i ansiktets ordning.
const ansikte::Uttryck TILL_ANSIKTE[beteende::ANTAL_UTTRYCK] = {
    ansikte::VAKEN, ansikte::NYFIKEN, ansikte::GLAD, ansikte::FORVANAD, ansikte::SKEPTISK,
    ansikte::TROTT, ansikte::GRATER, ansikte::SVETTAS, ansikte::SOVER};

beteende::Uttryck mood = beteende::VAKEN;   // samma namn som i skissen
float styrkaNu = 1.0f;
bool fortPa = false;
void (*lyssnare)(beteende::Handelse, const beteende::Svar &) = nullptr;

// Fingret: hur långt det har dragits, och om draget redan blivit en klapp.
struct Drag {
  bool nere;
  float len, x, y, nasta;
  bool klappad;
} drag = {false, 0.0f, 0.0f, 0.0f, 90.0f, false};

uint32_t fro = 0x9E3779B9u;

float slump() {   // 0 till 1
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return (float)(fro >> 8) * (1.0f / 16777216.0f);
}

float slump(float a, float b) { return a + slump() * (b - a); }

// Uttrycket byts under en blinkning, utom när Lo hoppar till, somnar eller vaknar.
void byt(beteende::Uttryck id, float t) {
  beteende::Uttryck fran = mood;
  mood = id;
  bool blinka = id != beteende::SOVER && fran != beteende::SOVER && !ansikte::hoppar(t);
  ansikte::valj(TILL_ANSIKTE[id], t, blinka);
}

}  // namespace

void start(uint32_t nyttFro) {
  fro = nyttFro != 0 ? nyttFro : 0x9E3779B9u;
  beteende::nollstall();
  mood = beteende::VAKEN;
  styrkaNu = 1.0f;
  fortPa = false;
  drag = {false, 0.0f, 0.0f, 0.0f, 90.0f, false};
}

void bild(float t, float dt) {
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.2f) dt = 0.2f;
  beteende::tiden((beteende::Tal)dt * (fortPa ? K.fort : 1));
  if (fortPa && beteende::tillstand().sover) fortPa = false;
  beteende::Val v = beteende::valj(mood);
  if (v.id != mood) byt(v.id, t);
  styrkaNu = (float)v.styrka;
  ansikte::sattStyrka(styrkaNu);
  ansikte::tarar(beteende::tararNu(mood));
  ansikte::svett(beteende::svettNu(mood));
  ansikte::steg(t, dt);
}

beteende::Svar handelse(beteende::Handelse h, float t, bool franAnsiktet) {
  beteende::Svar r = beteende::handelse(h);
  fortPa = false;
  if (r.reaktion == beteende::HOPPAR) {
    ansikte::hoppaTill(t, (float)K.hoppTid);
    if (!franAnsiktet) {
      float sida = slump() < 0.5f ? -1.0f : 1.0f;
      float x = sida * slump(12.0f, 20.0f), y = slump(-4.0f, 4.0f);
      ansikte::tittaDit(t, x, y, 0.07f, 0.9f);
    }
  } else if (r.reaktion == beteende::KISAR) {
    ansikte::kisaNojt(t);
  } else if (r.reaktion == beteende::TITTAR && !franAnsiktet) {
    float x = slump(-18.0f, 18.0f), y = slump(-8.0f, 10.0f);
    ansikte::tittaDit(t, x, y, 0.08f, 1.2f);
  }
  if (lyssnare != nullptr) lyssnare(h, r);
  return r;
}

void pek(bool nere, float x, float y, float t) {
  if (nere) {
    if (!drag.nere) {
      drag = {true, 0.0f, x, y, 90.0f, false};
    } else {
      float dx = x - drag.x, dy = y - drag.y;
      drag.len += sqrtf(dx * dx + dy * dy);
      drag.x = x;
      drag.y = y;
      if (drag.len > drag.nasta) {
        drag.nasta += 220.0f;
        drag.klappad = true;
        handelse(beteende::KLAPP, t, true);
      }
    }
    ansikte::pek(true, x, y, t);
  } else if (drag.nere) {
    drag.nere = false;
    if (!drag.klappad) handelse(beteende::PETA, t, true);
    ansikte::pek(false, 0.0f, 0.0f, t);
  }
}

void sattFort(bool pa) { fortPa = pa; }

bool fort() { return fortPa; }

void borjaOm() {
  beteende::nollstall();
  ansikte::lugna();
  fortPa = false;
}

beteende::Uttryck uttryck() { return mood; }

float styrka() { return styrkaNu; }

void vidHandelse(void (*f)(beteende::Handelse, const beteende::Svar &)) { lyssnare = f; }

}  // namespace koppling
