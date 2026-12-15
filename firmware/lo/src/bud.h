// bud: korta meddelanden till Lo utifrån, över Wi-Fi (B40).
//
// Ett bud är ett UDP-datagram med en rad text:
//
//   lo1 <ord>
//   lo1 <ord> <nummer>
//
// lo1 är protokollets namn och version. Lo vet inte vad som hände hos
// avsändaren, bara vad det betyder för Lo:
//
//   fraga   någon väntar på dig. Lo ser på dig och väntar tills du svarat
//   svar    du har svarat. Lo slutar vänta
//   klart   något blev klart. Lo kisar nöjt
//   bra     något gick bra. Lo blir glad
//   illa    något gick fel. Lo blir ledsen
//   slack   släck Lo, till exempel under ett möte
//   tand    tänd Lo igen, om det var ett bud som släckte (slackt::bud)
//
// Numret, 0 till 65535, gör att samma bud kan skickas två gånger för
// säkerhets skull: ett bud med samma ord och nummer som det förra inom
// dubblettMs räknas en gång. verktyg/bud.py skickar så.
//
// Buden är inte skyddade. Vem som helst på samma nät kan skicka dem, men ett
// bud kan bara ändra Los min och släcka skärmen. Spärren håller antalet nere:
// högst hog bud i följd, och sedan ett nytt var paMs millisekund.
//
// Ingen Arduino-kod: tolkningen och spärren provas på datorn (test/bud-prov.cpp).
// Uttaget på kortet ligger i bud-kort.cpp.
#pragma once

#include <stdint.h>

#include "beteende.h"

namespace bud {

constexpr uint16_t PORT = 4210;   // UDP-porten Lo lyssnar på
constexpr int LANGST = 24;        // byte. Längre datagram är inga bud

enum class Sort : uint8_t { ingen, fraga, svar, klart, bra, illa, slack, tand };
constexpr int ANTAL = 8;

const char *ord(Sort s);    // ordet i datagrammet, "" för ingen
const char *namn(Sort s);   // för loggen: "någon väntar", "klart", ...

// Tolkar ett datagram. Allt som inte är exakt en av formerna ovan, med
// högst ett radslut efter, ger Sort::ingen. harNummer och nummer får vara
// nullptr.
Sort tolka(const uint8_t *data, int langd, bool *harNummer = nullptr, uint16_t *nummer = nullptr);

// Händelsen i beteendet för budet. Svarar false för slack, tand och ingen:
// de ändrar inte beteendet.
bool tillBeteende(Sort s, beteende::Handelse *h);

struct Installningar {
  int hog = 8;                  // så många bud får komma i följd
  uint32_t paMs = 4000;         // sedan ett nytt bud var paMs millisekund
  uint32_t dubblettMs = 3000;   // samma ord och nummer inom den tiden räknas en gång
};

// Tar emot datagram, sorterar bort dubbletter och håller antalet nere.
class Mottagare {
 public:
  explicit Mottagare(const Installningar &s = Installningar());
  void nollstall();

  // Ett datagram kom vid nuMs. Svarar budet som ska verkställas, eller
  // Sort::ingen om datagrammet inte var ett bud, var en dubblett eller
  // stoppades av spärren.
  Sort tag(const uint8_t *data, int langd, uint32_t nuMs);

  uint32_t godkanda() const { return godkanda_; }
  uint32_t ogiltiga() const { return ogiltiga_; }
  uint32_t dubbletter() const { return dubbletter_; }
  uint32_t sparrade() const { return sparrade_; }

 private:
  Installningar s_;
  int polletter_ = 0;
  bool borjat_ = false;
  uint32_t fylldVid_ = 0;       // när polletterna senast räknades upp
  bool harForra_ = false;       // det senast godkända budet hade ett nummer
  Sort forraSort_ = Sort::ingen;
  uint16_t forraNummer_ = 0;
  uint32_t forraVid_ = 0;
  uint32_t godkanda_ = 0, ogiltiga_ = 0, dubbletter_ = 0, sparrade_ = 0;
};

}  // namespace bud
