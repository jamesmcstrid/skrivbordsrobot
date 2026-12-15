// slackt: trippeltryck på skärmen släcker Lo, och tänder Lo igen (B39).
//
// Släckt betyder: skärmen svart, servona utan puls och inga läten. Wi-Fi,
// uppdatering via nätet, skyddet, rörelsesensorn och beteendet går som
// vanligt, så att Lo går att uppdatera och har ett rimligt ansikte när den
// tänds. Lo känner inte fingret medan den är släckt.
//
// Den här modulen räknar trycken och håller läget. main.cpp gör det som rör
// kortet: bakgrundsljuset och servospärren.
//
// Trycken räknas på pekytans råa prov, inte på petningarna från sinnen.
// sinnen väntar 0,12 s innan ett finger räknas som lyft, och tre snabba tryck
// blir där en enda beröring.
//
// Ren C++ utan Arduino-kod och utan dynamiskt minne. Provas i
// test/slackt-prov.cpp och i kedjan (test/kedja-prov.cpp).

#pragma once

#include <stdint.h>

namespace slackt {

// Alla tider och mått är GISSADE. De sätts när trippeltrycket är provat på
// kortet.
struct Installningar {
  int antal = 3;             // så många tryck i följd byter läget
  float tryckMax = 0.30f;    // GISSAT. s. En beröring som varar längre är inget tryck
  float mellanMax = 0.40f;   // GISSAT. s. Längsta tid från att ett tryck landar till att nästa landar
  // GISSAT. s. Ett uppehåll som är kortare än så räknas som samma beröring.
  // Pekytan läses cirka var 33:e millisekund, så ett enda prov utan finger
  // ger ett uppehåll på cirka 66 ms och räknas som ett släpp. Tappar pekytan
  // enstaka prov medan fingret ligger kvar: höj till 0,09, som kräver två
  // prov i rad utan finger.
  float glappMin = 0.05f;
  float flyttMax = 60.0f;    // GISSAT. Bildpunkter. Flyttar sig fingret längre under en beröring är det ett drag
  float sparr = 1.0f;        // GISSAT. s. Så länge efter ett byte räknas inga tryck
};

// Räknar tryck i följd på pekytans prov.
class Trippel {
 public:
  explicit Trippel(const Installningar &s = Installningar());

  void nollstall();
  const Installningar &installningar() const { return s_; }

  // Ett prov från pekytan: fingret nere eller inte, var, och tiden i
  // millisekunder. Svarar true i det prov där det sista trycket i följden
  // räknas som släppt. Tiden får slå runt.
  bool pek(bool nere, float x, float y, uint32_t tidMs);

  int tryck() const { return t_.rad; }          // tryck i följd hittills
  bool sparrad() const { return t_.sparrad; }   // inga tryck räknas just nu

 private:
  struct Tillstand {
    bool nere = false;      // en beröring pågår, också under ett uppehåll som inte är avgjort
    bool tyst = false;      // minst ett prov utan finger sedan det senaste med finger
    bool giltig = false;    // beröringen kan fortfarande bli ett tryck
    uint32_t land = 0;      // när beröringen landade
    uint32_t sedd = 0;      // det senaste provet med fingret nere
    float landX = 0, landY = 0;
    int rad = 0;            // tryck i följd
    uint32_t forraLand = 0; // när det senast räknade trycket landade
    bool sparrad = false;   // efter ett byte
    uint32_t sparrFran = 0;
  };

  bool slut(uint32_t nu);   // beröringen är slut. Svarar true om den var det sista trycket i följden

  Installningar s_;
  Tillstand t_;
};

// ---- Läget: släckt eller tänd ----

// Börjar om. Lo startar tänd om inget annat sägs.
void start(bool slackt = false);

// Ett prov från pekytan, som Trippel::pek. Svarar true i det prov där läget
// byttes av ett trippeltryck. Anropas före uppfattning::pek.
bool pek(bool nere, float x, float y, uint32_t tidMs);

// Sätter läget direkt, till exempel från en tangent.
void satt(bool slackt);

// Ett bud utifrån, över Wi-Fi (B40). Med slack släcks Lo om den är tänd, och
// det noteras att ett bud gjorde det. Utan slack tänds Lo bara om det var
// ett bud som släckte: den som har släckt själv, med trippeltryck eller
// tangent, får ha Lo släckt tills den själv tänder. Ett trippeltryck eller en
// tangent tar över läget från budet. Svarar true när läget byttes.
bool bud(bool slack);
bool avBud();   // släckt just nu, och det var ett bud som släckte

bool ar();   // släckt just nu

}  // namespace slackt
