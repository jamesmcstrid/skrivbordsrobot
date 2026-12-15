// Los beteende: ett inre tillstånd som väljer uttryck (förslag F3).
//
// En port av blocket mellan MODELL-START och MODELL-SLUT i
// docs/beteende-skiss.html. Tre värden ändras långsamt (pigghet, humör, oro)
// och två är kortlivade (nyfikenhet, tålamod). Händelser knuffar värdena,
// tiden drar dem tillbaka, och uttrycket väljs ur värdena med en styrka.
//
// Sedan 2026-12-14 (B40, B41) kommer också händelser utifrån, över Wi-Fi
// (FRAGA till ILLA), och två värden sätts utifrån varje bild: natt, ur
// klockan (modulen dygn), och trygg, det Lo minns av hur den har blivit
// behandlad (modulen minne). Med natt 0 och trygg 0 räknar modellen exakt
// som förut.
//
// Ingen Arduino-kod och ingen dynamisk minnesallokering, så modellen går att
// provköra på en dator mot skissen. Den ritar ingenting.
#pragma once

namespace beteende {

// Talen räknas i float på kortet. Proven på datorn bygger också med double
// (BETEENDE_DOUBLE), för att jämföra exakt mot skissens JavaScript.
#ifdef BETEENDE_DOUBLE
using Tal = double;
#else
using Tal = float;
#endif

// Alla tal i modellen. Det är startvärden att pröva och ändra, inte beslut.
// Den första delen har samma namn och värden som K i skissen. Den andra
// delen står som tal direkt i skissens kod och har fått namn här.
struct Konstanter {
  // Som K i skissen.
  Tal piggStart = 0.8, somnar = 0.1, trottFran = 0.5, trottFull = 0.15;
  Tal somnTid = 240;                 // sekunder för piggheten att gå från 1 till 0
  Tal humorTau = 45, oroTau = 8, nyfikenTau = 5, talamodTau = 20;   // sekunder tills två tredjedelar är borta
  Tal gladFran = 0.2, gladFull = 0.7, ledsenFran = -0.25, ledsenFull = -0.75, tarar = -0.5;
  Tal oroFran = 0.3, oroFull = 0.75, svett = 0.5, oroLyft = 0.85, oroValt = 0.4;
  Tal nyfikenFran = 0.15, nyfikenFull = 0.6;
  Tal skeptiskFran = 0.5, skeptiskFull = 0.1;   // tålamod, lägre är mer skeptisk
  Tal minst = 0.15, kvar = 0.08, forsprang = 1.1;   // så att uttrycket inte fladdrar
  Tal hoppTid = 0.7, fort = 30;
  Tal nattFort = 3;                  // mitt i natten sjunker piggheten så många gånger fortare till
  Tal tryggKlapp = 0.4, tryggPeta = 0.3, tryggOro = 0.5, tryggLyft = 0.4;   // hur mycket tryggheten ändrar svaren
  Tal vantarNyfiken = 0.45, vantaMax = 600;   // medan någon väntar på dig, och hur länge Lo väntar

  // Tal som står direkt i skissens kod.
  Tal oroTauLuft = 1.2;              // så fort oron når oroLyft eller oroValt
  Tal klappVack = 0.3, klappPigg = 0.05, klappHumor = 0.22, klappOro = 0.1, klappTalamod = 0.1;
  Tal petaVack = 0.3, petaPigg = 0.06, petaTalamod = 0.22;
  Tal petaSlut = 0.25, petaHumor = 0.08;   // under petaSlut sjunker humöret lite
  Tal petaTrott = 0.5;               // bara för texten
  Tal knuffHard = 0.45;              // tålamod under det: knuffarna är hårdhänta
  Tal knuffVack = 0.55, knuffPigg = 0.3, knuffTalamod = 0.3, knuffNyfiken = 0.9;
  Tal knuffHumor = 0.05, knuffHumorHard = 0.3;
  Tal lyftVack = 0.7;
  Tal skakaVack = 1, skakaOro = 1, skakaHumor = 0.75, skakaTalamod = 0.5;
  Tal valtVack = 0.7;
  Tal uppHumor = -0.8;               // humöret när Lo rests upp, högst så här
  Tal viktSvettas = 1.5, viktGrater = 1.5, viktSkeptisk = 1.1, viktNyfiken = 1.1;
  Tal viktTrott = 1, viktGlad = 1;
  Tal fragaVack = 0.5, fragaNyfiken = 0.7;
  Tal klartVack = 0.3, klartHumor = 0.12;
  Tal braVack = 0.4, braPigg = 0.1, braHumor = 0.35, braOro = 0.2;
  Tal illaVack = 0.4, illaHumor = 0.4, illaOro = 0.2;
  Tal vaknaPigg = 0.45;
};

extern Konstanter K;

// Uttrycken modellen kan välja. Pratar och Lyssnar är inte med.
enum Uttryck { VAKEN, NYFIKEN, GLAD, FORVANAD, SKEPTISK, TROTT, GRATER, SVETTAS, SOVER, ANTAL_UTTRYCK };

// KLAPP till UPP kommer från sinnen eller tangenterna. FRAGA till ILLA kommer
// utifrån, över Wi-Fi (modulen bud): någon väntar på dig, du har svarat,
// något blev klart, något gick bra, något gick fel. VAKNA kommer inifrån:
// dygnet väcker Lo en stund (modulen dygn).
enum Handelse {
  KLAPP, PETA, KNUFF, LYFT, NER, SKAKA, VALT, UPP,
  FRAGA, SVAR, KLART, BRA, ILLA,
  VAKNA,
  ANTAL_HANDELSER
};

// Den korta reaktion ansiktet visar efter en händelse.
enum Reaktion { INGEN, KISAR, TITTAR, HOPPAR };

struct Tillstand {
  Tal pigg, humor, oro, nyfiken, talamod;
  bool sover, lyft, valt;
  double tid;                        // sekunder utan händelse. Alltid double, så att den håller i dagar
  bool vantar;                       // någon väntar på dig (FRAGA), tills SVAR, klapp, petning eller K.vantaMax
  Tal vantat;                        // sekunder Lo har väntat
  Tal natt;                          // 0 dag till 1 mitt i natten. Sätts utifrån med sattNatt
  Tal trygg;                         // -1 skygg till 1 trygg. Sätts utifrån med sattTrygg
};

struct Val {
  Uttryck id;
  Tal styrka;                        // 0 till 1
};

struct Svar {
  Reaktion reaktion;
  const char *text;                  // en rad som beskriver vad som hände
};

void nollstall();                    // skissens nytt(). natt och trygg blir 0 tills de sätts igen

// Dygnet och minnet, utifrån. Sätts varje bild. natt hålls inom 0 till 1
// och trygg inom -1 till 1.
void sattNatt(Tal natt);
void sattTrygg(Tal trygg);
const Tillstand &tillstand();

// Tiden drar värdena tillbaka. dt är sekunder.
void tiden(Tal dt);

// En händelse knuffar värdena. Som hand() i skissen nollar den också tiden
// utan händelse.
Svar handelse(Handelse h);

// Väljer uttryck ur värdena. nu är uttrycket som visas, det får ett litet
// försprång så att uttrycket inte fladdrar.
Val valj(Uttryck nu);

bool tararNu(Uttryck id);            // gråter, och humöret är under K.tarar
bool svettNu(Uttryck id);            // svettas, och oron är över K.svett

const char *namn(Uttryck id);        // Vaken, Nyfiken, ...
const char *visatNamn(Uttryck id);   // som namn, men Ledsen och Orolig under trösklarna
const char *namn(Handelse h);        // Klapp, Peta, ...

}  // namespace beteende
