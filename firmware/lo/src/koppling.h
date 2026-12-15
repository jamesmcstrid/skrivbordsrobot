// Kopplar ihop beteendet med ansiktet, på samma sätt som tick, byt och hand
// i docs/beteende-skiss.html: modellen väljer uttryck och styrka varje bild,
// och händelser ger korta reaktioner i ansiktet. Händelserna kommer från
// sinnen (genom uppfattning), från tangenterna i main.cpp, utifrån över
// Wi-Fi (bud, B40) och från dygnet (dygn, B41). Medan någon väntar på dig
// ser Lo på dig då och då.
//
// Ingen Arduino-kod, så kopplingen går att provköra på en dator.
#pragma once

#include <stdint.h>

#include "beteende.h"

namespace koppling {

// Nollställer modellen och kopplingen. ansikte::start ska redan vara gjord.
void start(uint32_t fro);

// En bild. t är ansiktets klocka i sekunder, dt tiden sedan förra bilden.
// Modellen räknar fram tiden, väljer uttryck och styrka, och ansiktet tar
// ett steg. Efteråt ritas de ändrade raderna som vanligt.
void bild(float t, float dt);

// En händelse. franAnsiktet är sant när den kommer från pekytan: då tittar Lo
// inte bort, eftersom blicken redan följer fingret.
beteende::Svar handelse(beteende::Handelse h, float t, bool franAnsiktet = false);

// Finger på skärmen, skärmens koordinater 0 till 411. Blicken följer fingret
// så länge det är nere. Petning och klapp räknas inte här utan i sinnen
// (B18), och kommer hit som händelser genom uppfattning.
void pek(bool nere, float x, float y, float t);

// Lämna ifred: modellens tid går K.fort gånger fortare tills Lo sover.
// En händelse stänger också av det.
void sattFort(bool pa);
bool fort();

// Börja om: modellen nollställs och pågående reaktioner tas bort.
void borjaOm();

beteende::Uttryck uttryck();   // uttrycket som visas
float styrka();                // och dess styrka

// Anropas efter varje händelse, också de som kommer från pekytan.
void vidHandelse(void (*f)(beteende::Handelse h, const beteende::Svar &svar));

}  // namespace koppling
