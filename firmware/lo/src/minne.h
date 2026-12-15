// minne: det Lo minns över tid (B41).
//
// Ett värde, tryggheten, från -1 (skygg) till 1 (trygg). Den växer långsamt av
// klappar och sjunker av skakningar, vält, hårda knuffar och tjat. Utan något
// av det glider den tillbaka mot 0 på ett par månader. Värdet går till
// beteendet varje bild (beteende::sattTrygg), där det ändrar hur Lo svarar.
// Bara det Lo känner genom sinnen ska räknas: tangenterna i monitorn och buden
// utifrån lämnas inte hit (modulen liv sköter det).
//
// Två räknare följer med: hur många klappar Lo har fått, och hur många dagar
// Lo har varit igång (räknas bara när klockan är ställd).
//
// Allt sparas i en post på 16 byte, med kontrollsumma. Posten skrivs högst en
// gång per sparaMellanMs, och bara när en händelse har ändrat tryggheten, en
// ny dag har börjat eller glömskan har hunnit ändra tryggheten märkbart. Går
// posten inte att läsa börjar Lo om från noll.
//
// Ingen Arduino-kod: reglerna och lagringen provas på datorn
// (test/minne-prov.cpp). Lagringen på kortet ligger i minne-kort.cpp.
#pragma once

#include <stdint.h>

#include "beteende.h"

namespace minne {

constexpr int POST_LANGD = 16;

// En plats för posten. På kortet NVS, i provet vanligt minne.
class Lagring {
 public:
  virtual ~Lagring() {}
  // Läser posten till data, högst storlek byte. Svarar antalet byte, 0 om ingen post finns.
  virtual int las(uint8_t *data, int storlek) = 0;
  virtual bool skriv(const uint8_t *data, int langd) = 0;
};

struct Installningar {
  // Takten är vald så att en Lo som får åtta klappar om dagen blir trygg på
  // ungefär en månad, och så att det inte går att klappa upp tryggheten på en
  // kväll: högst en klapp räknas per klappVila.
  float klapp = 0.004f;                      // GISSAT. Så mycket växer tryggheten av en klapp
  float klappVila = 300.0f;                  // GISSAT. Sekunder: högst en klapp räknas per så lång tid
  float skaka = -0.060f;                     // GISSAT. En skakning: som femton klappar
  float valt = -0.020f;                      // GISSAT. Lo välter
  float hard = -0.030f;                      // GISSAT. En hårdhänt knuff: flera knuffar tätt
  float tjat = -0.002f;                      // GISSAT. En petning när tålamodet redan är slut
  float glomska = 60.0f * 86400.0f;          // GISSAT. Sekunder tills två tredjedelar av tryggheten är borta
  float glomSteg = 600.0f;                   // sekunder mellan två steg av glömskan
  float sparaSteg = 0.02f;                   // glömskan sparas först när den har ändrat tryggheten så mycket
  uint32_t sparaKlappar = 5;                 // klappar som inte räknas i tryggheten sparas var femte
  uint32_t sparaMellanMs = 10u * 60u * 1000u;   // högst en skrivning per så lång tid
};

struct Post {
  float trygghet = 0.0f;       // -1 till 1
  uint32_t klappar = 0;        // alla klappar genom tiderna
  uint16_t dagar = 0;          // dagar Lo har varit igång
  uint32_t senasteDag = 0;     // dagens nummer senast klockan var ställd, 0 om aldrig
};

// Posten som byte, och tillbaka. tolka svarar false om längden, märket,
// versionen eller kontrollsumman är fel.
void packa(const Post &p, uint8_t ut[POST_LANGD]);
bool tolka(const uint8_t *data, int langd, Post *p);

class Minne {
 public:
  explicit Minne(const Installningar &s = Installningar());

  // Läser posten ur lagringen. Svarar true om en giltig post fanns, annars
  // börjar Lo från noll. Med nullptr sparas ingenting: minnet finns bara
  // tills strömmen bryts.
  bool start(Lagring *lagring, uint32_t nuMs);

  // En händelse i beteendet, efter att den har verkat. efter är modellens
  // tillstånd efteråt: där syns om en knuff var hårdhänt och om tålamodet tog slut.
  void handelse(beteende::Handelse h, const beteende::Tillstand &efter);

  // Var knuffen hårdhänt, och var petningen tjat? Samma gränser som modellen
  // använder (beteende.cpp, knuff och peta), räknade ur tillståndet efteråt.
  static bool hardKnuff(const beteende::Tillstand &efter);
  static bool tjat(const beteende::Tillstand &efter);

  // En bild. dag är dagens nummer ur klockan, 0 när klockan inte är ställd.
  // Svarar true i den bild posten skrevs.
  bool bild(float dt, uint32_t dag, uint32_t nuMs);

  // Skriver posten nu om något har ändrats, till exempel före en omstart.
  bool spara(uint32_t nuMs);

  // Sätter tryggheten direkt, för att pröva från monitorn. Sparas som vanligt.
  void sattTrygghet(float v);

  float trygghet() const { return p_.trygghet; }
  uint32_t klappar() const { return p_.klappar; }
  uint16_t dagar() const { return p_.dagar; }
  bool fannsPost() const { return fanns_; }
  bool lagringsfel() const { return fel_; }
  uint32_t skrivningar() const { return skrivningar_; }
  const Installningar &installningar() const { return s_; }

 private:
  void andra(float d);
  bool andrad() const;

  Lagring *lagring_ = nullptr;
  Installningar s_;
  Post p_;
  Post sparad_;             // det som ligger i lagringen
  bool fanns_ = false;
  bool fel_ = false;
  bool handelseAndrad_ = false;   // en händelse har ändrat tryggheten sedan posten skrevs
  float klappVila_ = 0.0f;  // sekunder tills nästa klapp räknas
  float glomTid_ = 0.0f;    // sekunder sedan förra steget av glömskan
  uint32_t senastSkrivet_ = 0;
  uint32_t skrivningar_ = 0;
};

}  // namespace minne
