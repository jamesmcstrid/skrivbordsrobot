// Los beteende. Se beteende.h.
//
// Raderna följer skissens kod i samma ordning, så att porten går att läsa
// bredvid docs/beteende-skiss.html. Skissens S heter s här.

#include "beteende.h"

#include <cmath>

namespace beteende {

Konstanter K;

namespace {

Tillstand s;

inline Tal minT(Tal a, Tal b) { return a < b ? a : b; }
inline Tal maxT(Tal a, Tal b) { return a > b ? a : b; }

// 0 vid a, 1 vid b, rakt emellan.
Tal ramp(Tal v, Tal a, Tal b) { return maxT(0, minT(1, (v - a) / (b - a))); }

// Värdet v dras mot mal. Efter tau sekunder är två tredjedelar av avståndet borta.
Tal mot(Tal v, Tal mal, Tal dt, Tal tau) { return mal + (v - mal) * std::exp(-dt / tau); }

void vack(Tal pigg) {
  s.sover = false;
  s.pigg = maxT(s.pigg, pigg);
}

Svar klapp() {
  bool sov = s.sover, ledsen = s.humor < K.ledsenFran;
  vack(K.klappVack);
  s.vantar = false;
  s.pigg = minT(1, s.pigg + K.klappPigg);
  s.humor = minT(1, s.humor + K.klappHumor * (1 + K.tryggKlapp * s.trygg));
  s.oro = maxT(0, s.oro - K.klappOro);
  s.talamod = minT(1, s.talamod + K.klappTalamod);
  return {KISAR, sov ? "Lo vaknar långsamt." : ledsen ? "Lo blir tröstad." : "Lo kisar nöjt."};
}

Svar peta() {
  bool sov = s.sover;
  Tal fore = s.talamod;
  vack(K.petaVack);
  s.vantar = false;
  s.pigg = minT(1, s.pigg + K.petaPigg);
  s.talamod = maxT(0, fore - K.petaTalamod * (1 - K.tryggPeta * s.trygg));
  s.nyfiken = fore;   // ju mer tålamod, desto mer nyfiken
  if (s.talamod < K.petaSlut && s.humor > K.ledsenFran) s.humor = maxT(K.ledsenFran, s.humor - K.petaHumor);
  return {TITTAR, sov ? "Lo vaknar och undrar vad det var."
                  : s.talamod < K.petaSlut ? "Tålamodet är slut. Lo blir skeptisk."
                  : s.talamod < K.petaTrott ? "Lo börjar tröttna på petandet."
                  : "Lo blir nyfiken."};
}

Svar knuff() {
  bool sov = s.sover;
  Tal fore = s.talamod;
  bool hard = fore < K.knuffHard;   // flera knuffar tätt: hårdhänt
  vack(K.knuffVack);
  s.pigg = minT(1, s.pigg + K.knuffPigg);
  s.talamod = maxT(0, fore - K.knuffTalamod);
  s.nyfiken = hard ? 0 : maxT(s.nyfiken, K.knuffNyfiken);
  s.humor = maxT(-1, s.humor - (hard ? K.knuffHumorHard : K.knuffHumor));
  return {HOPPAR, hard ? "Hårdhänt. Lo hoppar till och humöret sjunker."
                  : sov ? "Lo vaknar med ett ryck."
                  : "Lo hoppar till och ser sig om."};
}

Svar lyft() {
  vack(K.lyftVack);
  s.lyft = true;
  return {HOPPAR, "Lo hoppar till. Oron stiger så länge Lo är i luften."};
}

Svar ner() {
  s.lyft = false;
  return {INGEN, "Lo står igen och lugnar sig."};
}

Svar skaka() {
  vack(K.skakaVack);
  s.oro = K.skakaOro;
  s.nyfiken = 0;
  s.humor = maxT(-1, s.humor - K.skakaHumor);
  s.talamod = maxT(0, s.talamod - K.skakaTalamod);
  return {HOPPAR, "Lo blir rädd. Svett först, tårar när oron har lagt sig."};
}

Svar valt() {
  vack(K.valtVack);
  s.valt = true;
  s.lyft = false;   // den som ligger är inte i luften. Sinnena skickar ingen Ställ ner efter ett vält
  s.nyfiken = 0;
  return {HOPPAR, "Lo ligger ner och ser förvånad ut."};
}

Svar upp() {
  s.valt = false;
  s.humor = minT(s.humor, K.uppHumor);
  return {INGEN, "Lo står igen och gråter en stund."};
}

// Utifrån, över Wi-Fi (B40). Lo vet inte vad som hände, bara vad det betyder.
Svar fraga() {
  bool sov = s.sover;
  vack(K.fragaVack);
  s.vantar = true;
  s.vantat = 0;
  s.nyfiken = maxT(s.nyfiken, K.fragaNyfiken);
  return {TITTAR, sov ? "Lo vaknar: någon väntar på dig." : "Någon väntar på dig. Lo ser på dig."};
}

Svar svar() {
  s.vantar = false;
  return {INGEN, "Ingen väntar längre."};
}

Svar klart() {
  vack(K.klartVack);
  s.humor = minT(1, s.humor + K.klartHumor);
  return {KISAR, "Något blev klart. Lo kisar nöjt."};
}

Svar bra() {
  vack(K.braVack);
  s.pigg = minT(1, s.pigg + K.braPigg);
  s.humor = minT(1, s.humor + K.braHumor);
  s.oro = maxT(0, s.oro - K.braOro);
  return {KISAR, "Något gick bra. Lo blir glad."};
}

Svar illa() {
  vack(K.illaVack);
  s.humor = maxT(-1, s.humor - K.illaHumor);
  s.oro = minT(1, s.oro + K.illaOro);
  s.nyfiken = 0;
  return {TITTAR, s.humor < K.tarar ? "Det gick fel igen. Lo gråter." : "Något gick fel. Lo blir ledsen."};
}

// Inifrån: dygnet väcker Lo en stund (B41).
Svar vakna() {
  vack(K.vaknaPigg);
  return {INGEN, "Lo vaknar till av sig själv."};
}

const char *const NAMN[ANTAL_UTTRYCK] = {
    "Vaken", "Nyfiken", "Glad", "Förvånad", "Skeptisk", "Trött", "Gråter", "Svettas", "Sover"};

const char *const HANDELSER[ANTAL_HANDELSER] = {
    "Klapp", "Peta", "Knuff", "Lyft", "Ställ ner", "Skaka", "Välter", "Res upp",
    "Någon väntar", "Svarat", "Klart", "Gick bra", "Gick fel", "Vaknar till"};

}  // namespace

void nollstall() {
  s.pigg = K.piggStart;
  s.humor = 0;
  s.oro = 0;
  s.nyfiken = 0;
  s.talamod = 1;
  s.sover = false;
  s.lyft = false;
  s.valt = false;
  s.tid = 0;
  s.vantar = false;
  s.vantat = 0;
  s.natt = 0;
  s.trygg = 0;
}

void sattNatt(Tal natt) { s.natt = maxT(0, minT(1, natt)); }

void sattTrygg(Tal trygg) { s.trygg = maxT(-1, minT(1, trygg)); }

const Tillstand &tillstand() { return s; }

void tiden(Tal dt) {
  s.tid += dt;
  s.humor = mot(s.humor, 0, dt, K.humorTau);
  // Trygg: mindre oro i luften, och oron lägger sig fortare. Skygg: oron sitter i längre.
  s.oro = s.lyft ? mot(s.oro, K.oroLyft - K.tryggLyft * maxT(0, s.trygg), dt, K.oroTauLuft)
        : s.valt ? mot(s.oro, K.oroValt, dt, K.oroTauLuft)
        : mot(s.oro, 0, dt, K.oroTau * (1 - K.tryggOro * s.trygg));
  s.nyfiken = mot(s.nyfiken, s.vantar ? K.vantarNyfiken : 0, dt, K.nyfikenTau);   // nyfiken så länge någon väntar
  s.talamod = mot(s.talamod, 1, dt, K.talamodTau);
  if (s.vantar) {
    s.vantat += dt;
    if (s.vantat >= K.vantaMax) s.vantar = false;
  }
  if (!s.sover && !s.lyft && !s.valt && !s.vantar && s.oro < K.oroFran) {
    s.pigg = maxT(0, s.pigg - dt / K.somnTid * (1 + K.nattFort * s.natt));
    if (s.pigg <= K.somnar) s.sover = true;
  }
}

Svar handelse(Handelse h) {
  Svar r = {INGEN, ""};
  switch (h) {
    case KLAPP: r = klapp(); break;
    case PETA: r = peta(); break;
    case KNUFF: r = knuff(); break;
    case LYFT: r = lyft(); break;
    case NER: r = ner(); break;
    case SKAKA: r = skaka(); break;
    case VALT: r = valt(); break;
    case UPP: r = upp(); break;
    case FRAGA: r = fraga(); break;
    case SVAR: r = svar(); break;
    case KLART: r = klart(); break;
    case BRA: r = bra(); break;
    case ILLA: r = illa(); break;
    case VAKNA: r = vakna(); break;
    default: return r;
  }
  s.tid = 0;
  return r;
}

Val valj(Uttryck nu) {
  if (s.valt) return {FORVANAD, 1};
  if (s.sover) return {SOVER, 1};
  Tal oro = ramp(s.oro, K.oroFran, K.oroFull);
  if (s.oro > K.svett) return {SVETTAS, oro};

  struct Kandidat {
    Uttryck id;
    Tal styrka, vikt;
  };
  const Kandidat kand[] = {
      {SVETTAS, oro, K.viktSvettas},
      {GRATER, ramp(-s.humor, -K.ledsenFran, -K.ledsenFull), K.viktGrater},
      {SKEPTISK, ramp(1 - s.talamod, 1 - K.skeptiskFran, 1 - K.skeptiskFull), K.viktSkeptisk},
      {NYFIKEN, ramp(s.nyfiken, K.nyfikenFran, K.nyfikenFull), K.viktNyfiken},
      {TROTT, ramp(K.trottFran - s.pigg, 0, K.trottFran - K.trottFull), K.viktTrott},
      {GLAD, ramp(s.humor, K.gladFran, K.gladFull), K.viktGlad},
  };

  Val val = {VAKEN, 1};
  Tal bast = 0;
  for (const Kandidat &c : kand) {
    bool ar = c.id == nu;
    Tal p = c.styrka * c.vikt * (ar ? K.forsprang : 1);
    if (c.styrka >= (ar ? K.kvar : K.minst) && p > bast) {
      bast = p;
      val = {c.id, c.styrka};
    }
  }
  return val;
}

bool tararNu(Uttryck id) { return id == GRATER && s.humor < K.tarar; }

bool svettNu(Uttryck id) { return id == SVETTAS && s.oro > K.svett; }

const char *namn(Uttryck id) { return (id >= 0 && id < ANTAL_UTTRYCK) ? NAMN[id] : ""; }

const char *visatNamn(Uttryck id) {
  if (id == GRATER) return tararNu(id) ? "Gråter" : "Ledsen";
  if (id == SVETTAS) return svettNu(id) ? "Svettas" : "Orolig";
  return namn(id);
}

const char *namn(Handelse h) { return (h >= 0 && h < ANTAL_HANDELSER) ? HANDELSER[h] : ""; }

}  // namespace beteende
