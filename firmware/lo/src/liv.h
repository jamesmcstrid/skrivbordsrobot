// liv: det som händer Lo utan att någon rör vid den (B40, B41).
//
// Här möts tre moduler och kopplas till beteendet, på samma sätt som
// uppfattning kopplar sinnena till det:
//
//   bud    korta meddelanden utifrån, över Wi-Fi. Ett datagram blir en
//          händelse i beteendet, eller släcker och tänder Lo.
//   dygn   klockan. Ger beteendet hur mycket natt det är, och väcker en
//          sovande Lo en stund då och då på dagen.
//   minne  tryggheten, som sparas på kortet. Ges till beteendet varje bild.
//          Bara det Lo känner genom sinnen räknas, inte tangenter och bud.
//
// När dygnet väcker Lo spelas också en liten scen: Lo ser sig om, eller ser
// på dig och kisar. Vilken scen det blir beror på tryggheten. En skygg Lo
// spanar åt sidorna och ser inte på dig. En händelse avbryter scenen.
//
// main.cpp gör det som rör kortet: tar emot datagrammen (bud-kort), läser
// klockan (dygn-kort) och håller lagringen (minne-kort).
//
// Ingen Arduino-kod, så allt går att provköra på en dator (test/liv-prov.cpp
// och kedjan, test/kedja-prov.cpp).
#pragma once

#include <stdint.h>

#include "beteende.h"
#include "bud.h"
#include "dygn.h"
#include "minne.h"

namespace liv {

// Klockan som main.cpp läser varje bild.
struct Klocka {
  float sekunder = -1.0f;   // sekunder sedan midnatt i lokal tid, negativt när klockan inte är ställd
  uint32_t dag = 0;         // dagens nummer, 0 när klockan inte är ställd
};

// Scenerna Lo spelar när den vaknar till av sig själv.
enum class Scen : uint8_t { ingen, serSigOm, serPaDig, spanar, morgon };
const char *namn(Scen s);

struct Installningar {
  float skyggUnder = -0.3f;   // GISSAT. Trygghet under det: Lo spanar och ser inte på dig
  float tryggOver = 0.4f;     // GISSAT. Trygghet över det: Lo ser oftast på dig och kisar
};

// Börjar om. lagring är minnets plats, eller nullptr om inget ska sparas.
// koppling::start ska redan vara gjord. Svarar true om ett sparat minne fanns.
bool start(minne::Lagring *lagring, uint32_t fro, uint32_t nuMs);

// Ett datagram kom över nätet vid nuMs. t är ansiktets klocka.
struct Kom {
  bud::Sort sort = bud::Sort::ingen;   // budet som verkställdes, eller ingen
  bool slacktBytt = false;             // budet släckte eller tände Lo: main.cpp gör det som rör kortet
};
Kom datagram(const uint8_t *data, int langd, uint32_t nuMs, float t);

// En gång per bild, efter uppfattning::bild och före huvud::bild och
// koppling::bild. Ger beteendet natten och tryggheten, väcker Lo när dygnet
// säger det, spelar scenen och sparar minnet när det är dags.
struct Ut {
  bool vaknade = false;   // dygnet väckte Lo i den här bilden
  bool sparade = false;   // minnet skrevs i den här bilden
};
Ut bild(float t, float dt, const Klocka &k, uint32_t nuMs);

// Anropas av den som lyssnar på kopplingen, efter varje händelse. franSinnen
// är uppfattning::franSinnen(). Händelser från sinnen går till minnet, och
// alla händelser utom livets egna avbryter scenen.
void vidHandelse(beteende::Handelse h, bool franSinnen);

// Varifrån händelsen kommer, medan liv lämnar en händelse till beteendet:
// "utifrån" för ett bud och "dygnet" för en väckning. Annars nullptr.
const char *kalla();

// ---- För monitorn och proven ----

// Väcker Lo nu, som dygnet gör, och spelar en scen. morgon: som den första
// väckningen efter natten.
void vackNu(float t, bool morgon = false);

// Låtsas att det är mitt i natten, för att pröva natten på dagen.
void lataNatt(bool pa);
bool latsasNatt();

// Ändrar tryggheten med d, för att pröva. Sparas som allt annat.
void andraTrygghet(float d);

// Skriver minnet nu om något har ändrats, till exempel före en omstart.
bool spara(uint32_t nuMs);

Scen scen();                          // scenen som spelas, eller ingen
const minne::Minne &minnet();
const dygn::Rytm &rytmen();
const bud::Mottagare &mottagaren();
const Installningar &installningar();

}  // namespace liv
