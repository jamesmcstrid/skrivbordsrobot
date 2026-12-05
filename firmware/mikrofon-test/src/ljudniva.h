// Ljudnivå ur block av ljudprov, och jämförelsen mot en sparad referens.
//
// Filen använder ingen Arduino-kod och inget dynamiskt minne, så den går att
// provköra på en dator (test/). Inget ljud sparas: bara summor och nivåer.
//
// Enheten är dB under full nivå. 0 dB är effektivvärdet för en sinus som når
// full nivå, samma sätt att räkna som i mikrofonens datablad (känslighet
// -26 dB vid 94 dB SPL, och högsta ljudtryck 120 dB SPL). En fyrkantvåg med
// full nivå ger därför +3,0 dB. Alla tal nedan är i den enheten.
#pragma once

#include <stdint.h>

namespace ljudniva {

// Proven är heltal med tecken, 24 bitar. Full nivå är toppvärdet 2^23.
constexpr int32_t FULL_NIVA = 8388608;

// Lägsta nivå som räknas ut. Tystnad och likspänning ger det här värdet.
constexpr float GOLV_DB = -120.0f;

// Mikrofonens känslighet enligt databladet: -26 dB vid 94 dB SPL. Nivån plus
// det här talet är alltså ungefär ljudtrycket i dB SPL, ovägt.
constexpr float DB_SPL_VID_FULL_NIVA = 120.0f;

constexpr int FONSTER_PER_SEKUND = 40;      // ett fönster är 25 ms
constexpr float BRYTFREKVENS_HZ = 20.0f;    // filtret som tar bort likspänning
constexpr float UPP_TID_S = 0.02f;          // utjämningens tidskonstant uppåt
constexpr float NER_TID_S = 0.5f;           // och nedåt: cirka 8,7 dB per sekund
constexpr float TOPP_HALL_S = 1.5f;         // så länge hålls toppvärdet
constexpr float TOPP_FALL_DB_S = 20.0f;     // sedan faller det så här fort

// Ett ord från I2S har provet i de 24 översta bitarna. De åtta lägsta är
// inte data (databladet: 24 bitar i ett ord på 32).
constexpr int32_t provUrOrd(int32_t ord) { return ord >> 8; }
static_assert((-256 >> 8) == -1, "högerskift av negativa tal måste behålla tecknet");

struct Niva {
  float nu;            // senaste fönstrets effektivvärde
  float jamn;          // utjämnad: snabbt upp, långsamt ner
  float topp;          // hållet toppvärde av nu
  float sekund;        // medelvärdet över den senaste hela sekunden
  uint32_t fonster;    // antal hela fönster sedan start
  uint32_t sekunder;   // antal hela sekunder sedan start. Ökar när sekund är nytt
  uint32_t klippta;    // prov med full nivå under den senaste hela sekunden
  bool ingaData;       // alla prov under den senaste hela sekunden var lika
};

// Mätaren. Fälten är mätarens egna: läs dem inte utifrån, använd niva().
struct Matare {
  int takt;              // prov per sekund
  int fonster;           // prov per fönster
  float dcR, dcG;        // likspänningsfiltrets koefficienter
  float kUpp, kNer;      // utjämningens steg per fönster
  bool forsta;
  int32_t forraProv;
  float y;               // filtrets utvärde
  int iFonster;          // prov hittills i fönstret
  float summaFonster;
  int iSekund;           // fönster hittills i sekunden
  double summaSekund;
  uint32_t klipptaNu;
  int32_t minProv, maxProv;
  float jamnEffekt;
  float toppAlder;       // sekunder sedan toppvärdet sattes
  Niva ut;
};

// Nollställer mätaren. takt är prov per sekund, minst FONSTER_PER_SEKUND.
void start(Matare &m, int takt);

// Tar emot antal prov i enheten ovan. Blocken får vara hur långa som helst:
// resultatet beror bara på proven, inte på hur de delas upp i block.
// Svarar true om minst ett fönster blev klart, alltså om nivån är ny.
bool mata(Matare &m, const int32_t *prov, int antal);

inline const Niva &niva(const Matare &m) { return m.ut; }

// Effekt är medelvärdet av proven i kvadrat, med full nivå som 1.
float effektTillDb(float effekt);
float dbTillEffekt(float db);

// ---------------------------------------------------------------------------
// Vilken kanal mikrofonen sänder i
// ---------------------------------------------------------------------------

// I2S läses i stereo. Mikrofonen sänder i en av kanalerna och släpper
// ledningen i den andra, som då läses som nollor. Enligt schemat är L/R
// draget till 3,3 V, alltså höger kanal. Kanalvalet räknar ord som inte är noll och byter
// kanal bara om den valda varit tom i en hel sekund medan den andra haft data.
constexpr int KANAL_VANSTER = 0;
constexpr int KANAL_HOGER = 1;

struct Kanalval {
  int kanal;                 // KANAL_VANSTER eller KANAL_HOGER
  uint32_t ramar;            // ramar sedan förra avgörandet
  uint32_t inteNoll[2];
  bool avgjord;              // minst en sekund har gåtts igenom
  bool harData;              // den valda kanalen hade data då
};

void start(Kanalval &k);

// stereo har ramar * 2 ord: vänster, höger, vänster, höger. Svarar true om
// kanalen just byttes. Då ska mätaren startas om.
bool kanalKoll(Kanalval &k, const int32_t *stereo, int ramar, int takt);

// ---------------------------------------------------------------------------
// Jämförelsen mot en referens
// ---------------------------------------------------------------------------

constexpr int JAMFOR_SEKUNDER = 3;      // referensen och jämförelsen är medel över så många hela sekunder
constexpr int HOPPA_SEKUNDER = 2;       // så många hela sekunder hoppas över efter ett tryck
constexpr float STADIG_DB = 1.0f;       // sekunderna får skilja högst så här mycket
constexpr float GRANS_LIKA_DB = 3.0f;   // under den här skillnaden: inget att bry sig om
constexpr float GRANS_MYCKET_DB = 6.0f; // från den här skillnaden: flytta hålet
constexpr int PRICKAR_MAX = 12;

struct Jamforelse {
  float sek[JAMFOR_SEKUNDER];   // de senaste hela sekunderna
  int antal;                    // hur många som finns, högst JAMFOR_SEKUNDER
  int plats;                    // var nästa skrivs
  int hoppa;                    // hela sekunder kvar att hoppa över
  bool mater;                   // en ny referens håller på att mätas in
  bool harReferens;
  float referens;
};

void start(Jamforelse &j);

// Sätter referensen direkt, till exempel ur kortets minne efter en omstart.
void sattReferens(Jamforelse &j, float db);
void taBortReferens(Jamforelse &j);

// Börjar mäta in en ny referens. De närmaste HOPPA_SEKUNDER hela sekunderna
// hoppas över, eftersom trycket på skärmen hörs i mikrofonen. Sedan väntar
// mätningen på JAMFOR_SEKUNDER sekunder i följd som skiljer högst STADIG_DB.
// Den gamla referensen gäller inte under tiden, men finns kvar tills en ny är
// klar eller mätningen avbryts.
void borjaMata(Jamforelse &j);
// Anropas så länge fingret är kvar på skärmen: skjuter upp mätningen.
void fingerNere(Jamforelse &j);
void avbrytMatning(Jamforelse &j);

// Tar emot medelvärdet för en ny hel sekund. Svarar true när en ny referens
// just blev klar.
bool nySekund(Jamforelse &j, float sekundDb);

// Medelvärdet (i effekt) av de senaste JAMFOR_SEKUNDER sekunderna, och
// skillnaden mellan den starkaste och den svagaste av dem. Svarar false tills
// det finns så många sekunder.
bool medel(const Jamforelse &j, float *db, float *spridning);

// Medelvärdet minus referensen. Svarar false utan referens, under en mätning
// och innan det finns JAMFOR_SEKUNDER sekunder.
bool skillnad(const Jamforelse &j, float *db);

enum Bedomning : uint8_t { LIKA, LAGRE, MYCKET_LAGRE, HOGRE };
Bedomning bedom(float skillnadDb);

// Skillnadens storlek i hela dB, högst PRICKAR_MAX.
int prickar(float skillnadDb);

}  // namespace ljudniva
