// rorelse: blicken leder, huvudet följer (B10, B14, B18).
//
// En rak översättning av den andra halvan av blocket mellan RORELSE-START och
// RORELSE-SLUT i docs/beteende-skiss.html. Raderna följer skissens kod i samma
// ordning, och test/rorelse-prov.js jämför de två steg för steg. Skissens
// rorelse-del är en funktion som ger samma namnrymd som här: K, HALLNING, s och u.
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen och rorelse.cpp är
// kopior därifrån med samma kod. Ändra i firmware/lo och kopiera hit.
//
// In: dit blicken vill, uttrycket och reaktionen från beteendet.
// Ut: blicken på skärmen, ansiktets lutning på skärmen, och mål till servona.
// Modulen anropar servo direkt (servo::gaTill, hall, nodstopp, aterstall).
//
// Ingen Arduino-kod och inget dynamiskt minne. Filen följer C++11.
//
// Så används den, 50 gånger per sekund:
//   rorelse::Ut ut = rorelse::steg(dt, inn);  blicken, sned och servonas mål
//   servo::steg(dt);                          läget och pulsen
//
// Alla tal i K och HALLNING är förslag (startvärden). De sätts när huvudet rör
// sig på riktigt.
#pragma once

#include "servo.h"

namespace rorelse {

typedef servo::Tal Tal;

// Uttrycken i samma ordning som i ansikte.h.
enum Uttryck {
  VAKEN, NYFIKEN, GLAD, FORVANAD, SKEPTISK, TROTT, GRATER, SVETTAS,
  PRATAR, LYSSNAR, SOVER,
  ANTAL_UTTRYCK
};

// Reaktionerna i samma ordning som i beteende.h.
enum Reaktion { INGEN, KISAR, TITTAR, HOPPAR };

// Samma namn och värden som K i skissens rorelse-del.
struct Konstanter {
  Tal andel = (Tal)0.6;                          // så stor del av blickens vinkel tar huvudet (B10)
  Tal gradPerPx = (Tal)0.625;                    // blickens 24 bildpunkter motsvarar cirka 15 grader (granskningen, fråga 1)
  Tal ogaMaxX = 24, ogaMaxY = 15;                // blickens gränser på skärmen, bildpunkter
  Tal snedMax = 12, snedTau = (Tal)0.13;         // huvudet på sned görs på skärmen (B10), lika mjukt som ansiktets form
  Tal blickTau = (Tal)0.05;                      // sekunder. Så fort flyttar ögonen sig när hållningen ändras
  Tal ledSnabb = (Tal)0.11, ledLugn = (Tal)0.17; // väntan efter blicken (B10): efter en reaktion, annars. Huvudet syns röra sig
                                                 // två steg senare (första pulsen, sedan rörelsen): 0,16 och 0,22 s vid 50 Hz
  Tal troskelVrid = 4, troskelLut = 3;           // grader. Mindre än så görs på skärmen
  Tal troskelBratt = (Tal)1.5;                   // grader. Efter en reaktion räcker det här
  Tal vilaMinst = 6;                             // sekunder vila mellan rörelser som blicken eller hållningen ber om (B14)
  Tal tittarTid = 3, tittarLut = 4;              // efter en petning: huvudet upp mot den som petar, och det följer blicken helt
  Tal kisarTid = (Tal)1.5, kisarSned = 4;        // efter en klapp: lite mer på sned, på skärmen. Servona står still
};

extern const Konstanter K;

// Huvudets hållning för ett uttryck. vrid, lut och sned är grader. fart är
// andel av axelns högsta fart. folj är hur mycket huvudet följer blicken, 0
// till 1. Hållningen blandas från Vaken efter uttryckets styrka.
struct Hallning {
  Tal vrid, lut, sned, fart, folj;
};

extern const Hallning HALLNING[ANTAL_UTTRYCK];

struct In {
  Tal blickX = 0, blickY = 0;   // önskad blick i ansiktets bildpunkter: x plus åt skärmens höger, y plus nedåt
  int uttryck = VAKEN;          // det beteendet har valt. Ett okänt tal räknas som Vaken
  Tal styrka = 1;               // uttryckets styrka, 0 till 1
  int reaktion = INGEN;         // KISAR, TITTAR eller HOPPAR i det steg den händer, annars INGEN
  bool hoppar = false;          // ansiktet visar Förvånad en kort stund
  bool beroring = false;        // ett finger ligger på skärmen
  bool valt = false;            // Lo ligger ner
};

struct Ut {
  Tal ogaX, ogaY;       // blicken på skärmen, bildpunkter. Inom K.ogaMaxX och K.ogaMaxY
  Tal flyttX, flyttY;   // så långt ögonen flyttats för huvudets skull: ogaX är blickX plus flyttX, begränsat
  Tal sned;             // ansiktets lutning på skärmen, grader. Plus är medurs. Högst K.snedMax
  Tal vridVill, lutVill;   // dit huvudet vill, grader
  Tal vridMal, lutMal;     // servonas mål just nu, grader
  bool nyttMal;         // servona fick ett nytt mål i det här steget
};

// Nollställer modulen. Nollställer inte servo.
void nollstall();

// Ett steg i tiden, dt sekunder. Anropas före servo::steg.
Ut steg(Tal dt, const In &inn);

// Det senaste som kom ut.
const Ut &ut();

// Uttryckets namn som i skissen: "vaken", "nyfiken" och så vidare.
const char *uttrycksnamn(int uttryck);

// Uttrycket med det namnet, eller -1.
int uttryckMedNamn(const char *namn);

}  // namespace rorelse
