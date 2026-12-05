// servo: puls till två servon, mjuka rörelser, gränser, släppa och ta tillbaka
// (B10, B12, B14, B18 och granskningen del 5, Servomodulen).
//
// En rak översättning av den första halvan av blocket mellan RORELSE-START och
// RORELSE-SLUT i docs/beteende-skiss.html. Raderna följer skissens kod i samma
// ordning, och test/rorelse-prov.js jämför de två steg för steg. Skissens
// servo-del har samma namn som här: K, axlar och gemensamt. Bara namn(),
// axelnamn() och kalibrering() saknas i skissen.
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen och servo.cpp är
// kopior därifrån med samma kod. Ändra i firmware/lo och kopiera hit.
//
// Ingen Arduino-kod och inget dynamiskt minne. Modulen räknar ut pulsen men
// skickar den inte: det gör en limfil (lim-esp32servo för bänken, lim-ledc för
// skärmkortet). Filen följer C++11, eftersom Arduino-kärna 2.x bygger med det.
//
// Så används den, 50 gånger per sekund:
//   servo::steg(dt);                       räknar fram läget och pulsen
//   lim::puls(servo::lage(servo::VRID).steg);   skickar den
//
// Gränser i tre lager:
//   1. Det programmet använder (K.omradeMin och K.omradeMax). rorelse håller
//      sig inom det.
//   2. Mjukvarugränsen strax utanför (K.mjukMin och K.mjukMax). Varje mål
//      begränsas hit, och pulsen räknas aldrig för en vinkel utanför.
//   3. Det servot tål i mikrosekunder (K.pulsMin och K.pulsMax). En
//      kalibrering som lägger mjukvaruområdet utanför det tas inte emot.
// Talen i K är const. Kod utanför modulen kan inte flytta gränserna.
#pragma once

namespace servo {

// Talen räknas i float på kortet. Proven på datorn bygger också med double
// (RORELSE_DOUBLE), för att jämföra exakt mot skissens JavaScript.
#ifdef RORELSE_DOUBLE
typedef double Tal;
#else
typedef float Tal;
#endif

enum Axel { VRID = 0, LUT = 1, ANTAL_AXLAR = 2 };

// Svaret på ett kommando.
enum Svar {
  OK = 0,
  BEGRANSAT,     // målet låg utanför mjukvarugränsen och flyttades till den
  FOR_LITEN,     // rörelsen skulle aldrig nå minFart: den görs inte (B10)
  FOR_LANGSAM,   // den begärda farten är under minFart: den görs inte (B10)
  STOPPAT,       // nödstoppet gäller, inga kommandon tas emot
  OGILTIGT       // okänd axel, inte ett tal, eller ingen fart
};

// Samma namn och värden som K i skissens servo-del. Vinklar i grader: vrid plus är åt
// betraktarens höger (skärmens högra sida), lut plus är uppåt och 0 är lodrät
// skärm (B10).
struct Konstanter {
  Tal omradeMin[2] = {-40, -5}, omradeMax[2] = {40, 18};   // det programmet använder (B10)
  Tal mjukMin[2] = {-45, -8}, mjukMax[2] = {45, 20};       // mjukvarugränsen: inget kommando kommer utanför (B12)
  Tal pulsMin = 500, pulsMax = 2400;                       // mikrosekunder: det servot tål, som i servotestet
  Tal maxFart[2] = {60, 40};                               // grader per sekund (B10)
  Tal acc[2] = {200, 150};                                 // grader per sekund i kvadrat. Förslag
  Tal vila[2] = {0, 10};                                   // viloläget (B10)
  Tal mittUs[2] = {1566, 1545};                            // pulsen vid 0 grader: testbänkens 101 (V) och 99 (L)
  Tal usPerGrad[2] = {(Tal)1900 / 180, (Tal)1900 / 180};   // servotestets skala: 500 till 2400 över 180 grader
  Tal usPerGradMin = 6, usPerGradMax = 15;                 // en skala utanför det här är fel mätt
  Tal periodUs = 20000, stegPerPeriod = 16384;             // 50 Hz och 14 bitar: 1,22 mikrosekunder per steg
  Tal slappVanta = (Tal)0.3;                               // sekunder stilla innan pulsen tas bort (B14)
  Tal maxDt = (Tal)0.1;                                    // längsta tidssteget, sekunder
  Tal minFart = 10, minFartLagst = 1;                      // under minFart rör sig servot i synliga steg (B10)
  bool slappIVila = true;                                  // false: servona hålls i stället (B14, om bänkprovet misslyckas)
};

extern const Konstanter K;

// En axel just nu.
struct Lage {
  Tal vinkel;   // grader. Utan puls: där huvudet senast stod, eller där det mättes
  Tal fart;     // grader per sekund
  Tal mal;      // dit rörelsen är på väg. Stilla: samma som vinkel
  bool puls;    // servot får puls
  bool ror;     // en rörelse pågår
  bool hall;    // håll emot är begärt
  int steg;     // pulsen i steg av K.stegPerPeriod per period. 0 är ingen puls
  Tal us;       // samma puls i mikrosekunder, avrundad till hela steg
};

// Nollställer allt. Båda axlarna är utan puls och antas stå i viloläget.
void nollstall();

// Går mjukt till vinkeln grader med högst farten fart (grader per sekund).
// Farten begränsas till axelns högsta. Ett nytt mål mitt i en rörelse böjer av
// kurvan utan hack. Utan puls tas servot först tillbaka: första pulsen läggs
// där huvudet står.
Svar gaTill(int axel, Tal grader, Tal fart);

// Håll emot: servot får puls där huvudet står och släpps inte förrän pa är
// false (B14, vid beröring). Används också för att bara ta tillbaka pulsen.
void hall(int axel, bool pa);

// Släpp: pulsen tas bort när servot har stått still i K.slappVanta sekunder.
// Behövs bara när slappIVila är av, annars släpps servot av sig självt.
void slapp(int axel);

// Var huvudet står, mätt utifrån. Lutningen kommer från rörelsesensorn (B14,
// B15). Gäller bara utan puls: första pulsen vid nästa återtag läggs där.
// Vridningen kan inte mätas, där gäller det senast kända läget.
void matt(int axel, Tal grader);

// Vält: pulsen tas bort direkt, och inga kommandon tas emot förrän aterstall
// (granskningen, fråga 9).
void nodstopp();
void aterstall();
bool stoppad();

// Mittläget i mikrosekunder, skalan i mikrosekunder per grad och riktningen
// (1 eller -1) för ett servo. Mäts om när hornen monteras (B18). Svarar false
// och behåller den gamla om värdena är orimliga, om mjukvaruområdet inte ryms
// i det servot tål, eller om axeln rör sig.
bool kalibrera(int axel, Tal mittUs, Tal usPerGrad, int riktning);
void kalibrering(int axel, Tal *mittUs, Tal *usPerGrad, int *riktning);

// De två inställningar som går att ändra medan programmet går.
void sattMinFart(Tal fart);     // hålls mellan K.minFartLagst och den långsammaste axelns högsta fart
Tal minFart();
void sattSlappIVila(bool pa);
bool slappIVila();

// Ett steg i tiden, dt sekunder. Anropas 50 gånger per sekund, en gång per puls.
void steg(Tal dt);

Lage lage(int axel);
bool ror();                     // någon axel rör sig. sinnen läser inte knuff och lyft då (B15)
bool harPuls();                 // någon axel får puls

// Pulsen för en vinkel med axelns kalibrering, i steg. Vinkeln begränsas som
// vanligt. Används av proven och av loggen.
int stegFor(int axel, Tal grader);

const char *namn(Svar s);       // en kort text för loggen
const char *axelnamn(int axel); // "vrid" eller "lut"

}  // namespace servo
