// rorelse: blicken leder, huvudet följer. Se rorelse.h.
//
// Raderna följer skissens kod i samma ordning, med samma namn.

#include "rorelse.h"

#include <cmath>
#include <cstring>

namespace rorelse {

using servo::LUT;
using servo::VRID;

const Konstanter K = Konstanter();

const Hallning HALLNING[ANTAL_UTTRYCK] = {
    {0, 10, 0, (Tal)0.5, 1},            // Vaken: viloläget, ser upp mot den som sitter vid bordet
    {0, 16, 9, (Tal)0.7, 1},            // Nyfiken: sträcker sig upp, huvudet på sned
    {0, 14, 0, (Tal)0.6, (Tal)0.7},     // Glad: lyfter ansiktet mot dig
    {0, 17, 0, 1, (Tal)0.5},            // Förvånad: rycker upp huvudet. Används också när Lo hoppar till
    {-12, 6, -5, (Tal)0.4, (Tal)0.3},   // Skeptisk: vänder bort huvudet och sänker det lite
    {0, 3, -3, (Tal)0.3, (Tal)0.5},     // Trött: huvudet sjunker
    {0, -3, 0, (Tal)0.3, (Tal)0.3},     // Gråter: hänger med huvudet
    {0, 13, 0, (Tal)0.6, 0},            // Svettas: spänd, upp och stilla. Darrningen görs på skärmen
    {0, 14, 0, (Tal)0.5, (Tal)0.5},     // Pratar: vänd mot dig
    {0, 16, 6, (Tal)0.5, 0},            // Lyssnar: huvudet på sned och stilla, servona tysta (B8)
    {0, -4, -4, (Tal)0.3, 0},           // Sover: nedsjunket, vridningen i mitten
};

namespace {

const char *const NAMN[ANTAL_UTTRYCK] = {"vaken", "nyfiken", "glad", "forvanad", "skeptisk", "trott",
                                         "grater", "svettas", "pratar", "lyssnar", "sover"};

struct Tillstand {
  Tal sned;                // ansiktets lutning på skärmen just nu
  Tal hallVrid, hallLut;   // hållningen så som ögonen har hunnit se den
  bool vantar;             // blicken har gått före, huvudet väntar på sin tur
  Tal fordrojning;         // sekunder kvar av väntan
  bool bratt;              // en reaktion kom i det här steget
  Tal vilat;               // sekunder sedan servona senast rörde sig
  Tal tittar, kisar;       // sekunder kvar av reaktionerna
  bool valt, beroring;
};

Tillstand s;
Ut u;

inline Tal storst(Tal a, Tal b) { return a > b ? a : b; }
inline Tal klamp(Tal v, Tal a, Tal b) { return v < a ? a : v > b ? b : v; }
inline Tal belopp(Tal v) { return v < 0 ? -v : v; }
inline bool andligt(Tal v) { return std::isfinite(v); }
// Två tredjedelar av vägen på tau sekunder.
inline Tal narma(Tal v, Tal mal, Tal dt, Tal tau) { return mal + (v - mal) * std::exp(-dt / tau); }

}  // namespace

void nollstall() {
  s.sned = 0;
  s.hallVrid = HALLNING[VAKEN].vrid;
  s.hallLut = HALLNING[VAKEN].lut;
  s.vantar = false;
  s.fordrojning = 0;
  s.bratt = false;
  s.vilat = K.vilaMinst;
  s.tittar = 0;
  s.kisar = 0;
  s.valt = false;
  s.beroring = false;
  u.ogaX = 0;
  u.ogaY = 0;
  u.flyttX = 0;
  u.flyttY = 0;
  u.sned = 0;
  u.vridVill = servo::K.vila[VRID];
  u.lutVill = servo::K.vila[LUT];
  u.vridMal = servo::K.vila[VRID];
  u.lutMal = servo::K.vila[LUT];
  u.nyttMal = false;
}

Ut steg(Tal dt, const In &inn) {
  const servo::Konstanter &SK = servo::K;
  if (!(dt > 0)) dt = 0;
  if (dt > SK.maxDt) dt = SK.maxDt;
  Tal bx = andligt(inn.blickX) ? klamp(inn.blickX, -K.ogaMaxX, K.ogaMaxX) : 0;
  Tal by = andligt(inn.blickY) ? klamp(inn.blickY, -K.ogaMaxY, K.ogaMaxY) : 0;
  Tal st = inn.hoppar ? 1 : andligt(inn.styrka) ? klamp(inn.styrka, 0, 1) : 1;
  int id = inn.hoppar ? (int)FORVANAD : inn.uttryck;
  if (id < 0 || id >= ANTAL_UTTRYCK) id = VAKEN;   // okänt uttryck: Vakens hållning
  const Hallning &v = HALLNING[VAKEN], &h = HALLNING[id];

  // Reaktionerna. Efter Hoppar och Tittar väntar huvudet inte på att ha vilat.
  s.tittar = storst(0, s.tittar - dt);
  s.kisar = storst(0, s.kisar - dt);
  if (inn.reaktion == HOPPAR) {
    s.bratt = true;
  } else if (inn.reaktion == TITTAR) {
    s.bratt = true;
    s.tittar = K.tittarTid;
  } else if (inn.reaktion == KISAR) {
    s.kisar = K.kisarTid;
  }

  // Hållningen blandas mellan Vaken och uttrycket efter styrkan, som ansiktets form.
  Tal vrid = v.vrid + st * (h.vrid - v.vrid), lut = v.lut + st * (h.lut - v.lut), sned = v.sned + st * (h.sned - v.sned);
  Tal fart = v.fart + st * (h.fart - v.fart), folj = v.folj + st * (h.folj - v.folj);
  if (s.tittar > 0) {
    lut += K.tittarLut;
    folj = 1;
  }
  if (s.kisar > 0) sned += K.kisarSned;

  // Dit huvudet vill: hållningen och sin del av blicken, inom det område programmet använder.
  Tal villVrid = klamp(vrid + folj * K.andel * bx * K.gradPerPx, SK.omradeMin[VRID], SK.omradeMax[VRID]);
  Tal villLut = klamp(lut - folj * K.andel * by * K.gradPerPx, SK.omradeMin[LUT], SK.omradeMax[LUT]);

  // Huvudet på sned görs på skärmen.
  s.sned = narma(s.sned, klamp(sned, -K.snedMax, K.snedMax), dt, K.snedTau);

  u.nyttMal = false;
  if (inn.valt) {   // vält: allt stannar tills Lo står igen
    if (!s.valt) {
      s.valt = true;
      servo::nodstopp();
    }
    s.vantar = false;
  } else {
    if (s.valt) {
      s.valt = false;
      servo::aterstall();
      s.vilat = K.vilaMinst;
    }
    if (inn.beroring) {   // finger på skärmen: servona håller emot. En pågående rörelse går klart
      if (!s.beroring) {
        s.beroring = true;
        servo::hall(VRID, true);
        servo::hall(LUT, true);
      }
      s.vantar = false;
    } else {
      if (s.beroring) {
        s.beroring = false;
        servo::hall(VRID, false);
        servo::hall(LUT, false);
      }
      bool ror = servo::ror();
      s.vilat = ror ? 0 : s.vilat + dt;
      Tal dv = belopp(villVrid - servo::lage(VRID).mal), dl = belopp(villLut - servo::lage(LUT).mal);
      bool stor = dv >= K.troskelVrid || dl >= K.troskelLut, liten = dv >= K.troskelBratt || dl >= K.troskelBratt;
      if (s.vantar) {   // blicken har gått före, huvudet väntar på sin tur
        s.fordrojning -= dt;
        if (s.fordrojning <= 0) {
          s.vantar = false;
          if (liten) {   // båda axlarna får målet. Den som har för kort väg står kvar utan puls
            servo::gaTill(VRID, villVrid, storst(servo::minFart(), fart * SK.maxFart[VRID]));
            servo::gaTill(LUT, villLut, storst(servo::minFart(), fart * SK.maxFart[LUT]));
            u.nyttMal = true;
            s.vilat = 0;
          }
        }
      } else if (s.bratt && liten) {
        s.vantar = true;
        s.fordrojning = K.ledSnabb;
      } else if (stor && (ror || s.vilat >= K.vilaMinst)) {
        s.vantar = true;
        s.fordrojning = K.ledLugn;
      }
    }
  }
  s.bratt = false;

  // Ögonen visar det huvudet inte har hunnit med eller inte gör: blicken leder, och små rörelser görs här.
  // Hållningen når ögonen mjukt men fort, huvudets egen rörelse dras ifrån. Vid vält följer de huvudet.
  Tal vinkelVrid = servo::lage(VRID).vinkel, vinkelLut = servo::lage(LUT).vinkel;
  s.hallVrid = narma(s.hallVrid, s.valt ? vinkelVrid : vrid, dt, K.blickTau);
  s.hallLut = narma(s.hallLut, s.valt ? vinkelLut : lut, dt, K.blickTau);
  Tal fx = (s.hallVrid - vinkelVrid) / K.gradPerPx, fy = -(s.hallLut - vinkelLut) / K.gradPerPx;
  u.flyttX = fx;
  u.flyttY = fy;
  u.ogaX = klamp(bx + fx, -K.ogaMaxX, K.ogaMaxX);
  u.ogaY = klamp(by + fy, -K.ogaMaxY, K.ogaMaxY);
  u.sned = s.sned;
  u.vridVill = villVrid;
  u.lutVill = villLut;
  u.vridMal = servo::lage(VRID).mal;
  u.lutMal = servo::lage(LUT).mal;
  return u;
}

const Ut &ut() { return u; }

const char *uttrycksnamn(int uttryck) {
  if (uttryck < 0 || uttryck >= ANTAL_UTTRYCK) return "";
  return NAMN[uttryck];
}

int uttryckMedNamn(const char *namn) {
  if (namn == nullptr) return -1;
  for (int i = 0; i < ANTAL_UTTRYCK; ++i)
    if (strcmp(namn, NAMN[i]) == 0) return i;
  return -1;
}

}  // namespace rorelse
