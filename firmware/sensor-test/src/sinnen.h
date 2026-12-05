// sinnen: pekytan och rörelsesensorn blir händelser (B15, B16, B18, F3).
//
// Ren C++ utan Arduino-kod och utan dynamiskt minne, så att modulen går att
// provköra på en dator med konstgjorda signaler (test/prov.cpp) och spela upp
// inspelade loggar (test/spela-upp.cpp).
//
// Modulens hem är firmware/lo sedan 2026-12-05. Den här filen och sinnen.cpp
// är kopior av firmware/lo/src från samma dag, så att inspelningen görs med
// samma regler som roboten använder. Ändra i firmware/lo och kopiera hit.
//
// In: pekprov (nere eller uppe, x, y, tid) och sensorprov (acceleration i g,
// vinkelhastighet i grader per sekund, tid), samt en flagga som säger att
// servona rör sig.
// Ut: händelserna peta, klapp, knuff, lyft, ner, skaka, valt och upp, i en kö.
//
// Alla trösklar och tider ligger i Installningar. De är GISSADE tills de är
// satta efter mätning med loggprogrammet i den här mappen.

#pragma once

#include <stdint.h>

namespace sinnen {

enum class Handelse : uint8_t {
  ingen = 0,
  peta,    // fingret landar och lyfter utan att ha rört sig långt
  klapp,   // fingret dras över skärmen: första efter 90 px, sedan var 220:e
  knuff,   // kort stöt medan Lo annars står still, till exempel ett knack i bordet
  lyft,    // Lo lämnar bordet
  ner,     // Lo står still och upprätt igen efter ett lyft
  skaka,   // kraftiga växlande rörelser en stund
  valt,    // tyngdkraften pekar mer än valtVinkel fel i valtTid
  upp,     // Lo står still och upprätt igen efter en vält
};

const char *namn(Handelse h);

// Alla tal är GISSADE. De sätts efter inspelningen (se README.md).
struct Installningar {
  // --- Pekytan (bildpunkter och sekunder) ---
  float klappForst = 90.0f;       // drag innan första klappen. Från beteendeskissen
  float klappSteg = 220.0f;       // drag mellan följande klappar. Från beteendeskissen
  float darrRadie = 15.0f;        // GISSAT. Fingret ska lämna en cirkel med den radien runt landningen innan drag räknas
  float dragSteg = 6.0f;          // GISSAT. Drag räknas i steg om minst så många bildpunkter (darrigt finger)
  float pekTau = 0.03f;           // GISSAT. s. Fingrets läge jämnas ut innan drag räknas
  float petaMaxAvstand = 25.0f;   // GISSAT. Längre bort från landningen blir det ingen petning
  float petaMaxTid = 1.0f;        // GISSAT. Längre stilla beröring blir ingen petning
  float slappTid = 0.12f;         // GISSAT. Så länge pekytan får vara tyst innan fingret räknas som lyft

  // --- Rörelsesensorn: filter ---
  float tauSnabb = 0.08f;         // GISSAT. Tidskonstant för tyngdkraften som stötar mäts mot
  float tauLangsam = 0.30f;       // GISSAT. Tidskonstant för tyngdkraften som vält mäts med
  float tauBias = 5.0f;           // GISSAT. Hur fort gyrots nollpunkt följer med när Lo står still

  // --- Stilla och aktiv ---
  float stillaAcc = 0.015f;       // GISSAT. g. Under det, och under stillaGyro, står Lo still
  float stillaGyro = 2.0f;        // GISSAT. grader/s
  float aktivAcc = 0.025f;        // GISSAT. g. Över det, eller över aktivGyro, rör sig något
  float aktivGyro = 4.0f;         // GISSAT. grader/s
  float skurTyst = 0.10f;         // GISSAT. s. Så länge det får vara lugnt innan en skur av rörelse är slut

  // --- Knuff ---
  float knuffStillaFore = 0.5f;   // GISSAT. s. Lo ska ha stått still så länge före stöten
  float knuffUppgang = 0.05f;     // GISSAT. s. Stillheten får ha brutits så kort före skuren. Sensorns eget filter gör stötens början mjuk
  float knuffMaxTid = 0.25f;      // GISSAT. s. Längre skurar är inte en knuff
  float knuffAcc = 0.04f;         // GISSAT. g. Svagare stötar räknas inte (tangentbord, kopp)
  float pekSparr = 0.30f;         // GISSAT. s. En stöt nära en beröring är fingret, inte en knuff

  // --- Lyft och ner ---
  float lyftTid = 0.40f;          // GISSAT. s. Så länge rörelsen ska hålla på
  float lyftVrid = 4.0f;          // GISSAT. grader. Lo ska ha vridits så mycket under skuren ...
  float lyftAcc = 0.15f;          // GISSAT. g. ... eller fått en så stark stöt
  float lyftMaxVinkel = 40.0f;    // GISSAT. grader. Lutar Lo mer håller den på att välta, inte lyftas
  float nerTid = 1.0f;            // GISSAT. s. Still och upprätt så länge, så har Lo ställts ner

  // --- Vält och upp ---
  // Vältvinkeln är ett öppet beslut (45 eller 60 grader, docs/decisions.md).
  // Talet står bara här. Allt annat läser valtVinkel.
  float valtVinkel = 60.0f;       // grader från upprätt. Från uppdraget, granskningen sa 45
  float valtTid = 0.5f;           // s. Från uppdraget och granskningen
  float uppVinkel = 30.0f;        // GISSAT. grader. Under det står Lo upprätt
  float uppTid = 1.0f;            // GISSAT. s. Still och upprätt så länge, så står Lo igen
  float uppLarTid = 1.0f;         // GISSAT. s. Still så länge efter start, så sparas upprätt läge

  // --- Skakning ---
  float skakaAcc = 0.8f;          // GISSAT. g. Starkare stöt än så räknas i en skakning
  float skakaGyro = 250.0f;       // GISSAT. grader/s
  int skakaVandningar = 4;        // GISSAT. Så många riktningsbyten ...
  float skakaFonster = 1.0f;      // GISSAT. s. ... inom den här tiden ...
  float skakaMinSpann = 0.25f;    // GISSAT. s. ... utspridda över minst så lång tid
  float skakaPaus = 1.0f;         // GISSAT. s. Lugnt så länge innan en ny skakning kan räknas

  // --- Servona (B15) ---
  float servoEfter = 0.30f;       // GISSAT. s. Knuff och lyft läses inte förrän så länge efter att servona stannat

  // Upprätt läge i sensorns axlar. Noll betyder att det lärs in vid start,
  // när Lo stått still i uppLarTid. Sätts fast när kortet sitter i huvudet.
  float uppX = 0.0f, uppY = 0.0f, uppZ = 0.0f;
};

struct Pekprov {
  bool nere;
  float x, y;       // bildpunkter, 0 till 411
  uint32_t tidMs;
};

struct Sensorprov {
  float ax, ay, az; // g
  float gx, gy, gz; // grader per sekund
  uint32_t tidMs;
};

// Fingret just nu. Blicken kan följa det medan det är nere.
struct Finger {
  bool nere;
  float x, y;
  uint32_t landadeMs;   // när fingret landade
};

// Mellanvärden, för loggen och felsökning.
struct Lage {
  bool redo;            // nollpunkten är inlärd och upprätt läge känt
  bool lyft;            // Lo är i luften
  bool valt;            // Lo ligger
  bool skakar;          // en skakning pågår
  float stot;           // g, avvikelse från tyngdkraften
  float vrid;           // grader/s, gyrot med nollpunkten borttagen
  float vinkel;         // grader från upprätt (långsamt filter)
  float stillaS;        // så länge Lo stått still
  float biasX, biasY, biasZ;  // gyrots nollpunkt, grader/s
  float skurTid;        // s. Så länge den pågående skuren av rörelse har hållit på, 0 utan skur
  float skurTopp;       // g. Starkaste stöten i skuren
  float skurVrid;       // grader. Vridningen i skuren
  int vandningar;       // riktningsbyten som räknas mot en skakning just nu
};

// Varför en skur av rörelse blev en knuff eller inte. För loggen.
enum class Skurdom : uint8_t {
  knuff,        // kort, stark nog och efter stillhet
  lyft,         // Lo är lyft
  finger,       // ett finger rörde skärmen nära skuren (pekSparr)
  inteStilla,   // Lo stod inte still länge nog före (knuffStillaFore)
  forLang,      // längre än knuffMaxTid
  forSvag,      // svagare än knuffAcc
  lutar,        // Lo lutar mer än valtVinkel
};

// En avslutad skur av rörelse.
struct Skur {
  uint32_t slutMs;
  float langd;          // s, från första till sista provet med rörelse
  float topp;           // g
  float vridning;       // grader
  Skurdom dom;
};

// Vad en avslutad beröring blev. För loggen.
enum class Beroringsdom : uint8_t {
  peta,
  klapp,
  forLang,      // fingret låg kvar längre än petaMaxTid
  forLangt,     // fingret flyttade sig längre än petaMaxAvstand, men för kort för en klapp
};

// En avslutad beröring.
struct Beroring {
  uint32_t slutMs;
  float langd;          // s, från landningen till det sista provet med fingret nere
  float avstand;        // bildpunkter, längst från landningen
  float drag;           // bildpunkter, räknat drag
  Beroringsdom dom;
};

class Sinnen {
 public:
  explicit Sinnen(const Installningar &s = Installningar());

  void nollstall();
  const Installningar &installningar() const { return s_; }

  void pek(const Pekprov &p);
  void sensor(const Sensorprov &p, bool servonRor);

  // Tar ut nästa händelse ur kön. Svarar false när kön är tom.
  bool nasta(Handelse *h, uint32_t *tidMs);

  Finger finger() const;
  Lage lage() const;

  // Den senaste avslutade skuren och beröringen, för loggen. Svarar true en
  // gång för var och en.
  bool senasteSkur(Skur *s);
  bool senasteBeroring(Beroring *b);

  // Sparar nuvarande tyngdkraft som upprätt läge. Lo ska stå upprätt och still.
  void sattUpprattNu();

 private:
  struct Vandningar {
    float rikt[3] = {0, 0, 0};
    bool harRikt = false;
    uint32_t senastStark = 0;
    uint32_t tider[16] = {};
    int antal = 0;
  };

  static constexpr int KO = 16;

  // Allt som ändras medan modulen går. nollstall() sätter tillbaka det.
  struct Tillstand {
    // Kö
    Handelse ko[KO] = {};
    uint32_t koTid[KO] = {};
    int koForst = 0, koAntal = 0;

    // Fingret
    bool nere = false;
    float fx = 0, fy = 0, jx = 0, jy = 0, landX = 0, landY = 0, ankX = 0, ankY = 0;
    float drag = 0, nastaKlapp = 0, maxAvst = 0;
    bool klappad = false;
    uint32_t landMs = 0, sedd = 0;
    bool fingerNagonGang = false;
    uint32_t fingerSenast = 0;    // senaste prov med fingret nere

    // Sensorn
    bool forsta = true;
    uint32_t senast = 0;
    float gSnabb[3] = {0, 0, 0}, gLangsam[3] = {0, 0, 0};
    float bias[3] = {0, 0, 0};
    float biasLart = 0;           // sekunder av inlärning
    float accStilla = 0;          // sekunder i rad med lugn acceleration
    float upp[3] = {0, 0, 0};
    bool harUpp = false;
    float stilla = 0;             // sekunder i rad helt stilla
    float stillaBrot = 0;         // hur lång stillheten var när den senast bröts
    uint32_t stillaBrotMs = 0;    // och när
    float stot = 0, vrid = 0, vinkel = 0, vinkelSnabb = 0;

    bool iSkur = false;
    uint32_t skurStart = 0, skurSenast = 0;
    bool skurStillaFore = false, skurFinger = false;
    float skurTopp = 0, skurVrid = 0;

    bool lyft = false, valt = false;
    bool valtKandidat = false;
    uint32_t valtSedan = 0;

    bool servoNagonGang = false;
    uint32_t servoSlut = 0;

    Vandningar vAcc, vGyro;
    bool skakar = false;
    uint32_t skakaSenast = 0;

    // För loggen
    Skur skur = {};
    bool nySkur = false;
    Beroring beroring = {};
    bool nyBeroring = false;
  };

  void lagg(Handelse h, uint32_t t);
  void vandning(Vandningar &v, const float vek[3], float storlek, float troskel, uint32_t nu);
  bool skakningI(const Vandningar &v, uint32_t nu) const;
  int vandningarI(const Vandningar &v, uint32_t nu) const;
  float vinkelTill(const float g[3]) const;
  void rorelse(uint32_t nu, float dt, const float h[3], const float w[3], float stillaFore, bool servoSparr);

  Installningar s_;
  Tillstand t_;
};

}  // namespace sinnen
