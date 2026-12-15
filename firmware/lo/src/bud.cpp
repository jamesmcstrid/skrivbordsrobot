// bud: korta meddelanden till Lo utifrån. Se bud.h.

#include "bud.h"

namespace bud {

namespace {

const char *const ORD[ANTAL] = {"", "fraga", "svar", "klart", "bra", "illa", "slack", "tand"};
const char *const NAMN[ANTAL] = {"inget", "någon väntar", "svarat", "klart", "gick bra", "gick fel", "släck", "tänd"};

bool lika(const uint8_t *a, int n, const char *b) {
  for (int i = 0; i < n; ++i)
    if (b[i] == 0 || a[i] != static_cast<uint8_t>(b[i])) return false;
  return b[n] == 0;
}

}  // namespace

const char *ord(Sort s) { return static_cast<int>(s) < ANTAL ? ORD[static_cast<int>(s)] : ""; }
const char *namn(Sort s) { return static_cast<int>(s) < ANTAL ? NAMN[static_cast<int>(s)] : ""; }

Sort tolka(const uint8_t *data, int langd, bool *harNummer, uint16_t *nummer) {
  if (harNummer != nullptr) *harNummer = false;
  if (nummer != nullptr) *nummer = 0;
  if (data == nullptr || langd < 5 || langd > LANGST) return Sort::ingen;
  // Högst ett radslut sist: "\n" eller "\r\n".
  if (data[langd - 1] == '\n') {
    --langd;
    if (langd > 0 && data[langd - 1] == '\r') --langd;
  }
  if (langd < 5 || data[0] != 'l' || data[1] != 'o' || data[2] != '1' || data[3] != ' ') return Sort::ingen;

  int i = 4, borjan = 4;
  while (i < langd && data[i] >= 'a' && data[i] <= 'z') ++i;
  int ordLangd = i - borjan;
  if (ordLangd == 0) return Sort::ingen;
  Sort s = Sort::ingen;
  for (int k = 1; k < ANTAL; ++k)
    if (lika(data + borjan, ordLangd, ORD[k])) s = static_cast<Sort>(k);
  if (s == Sort::ingen) return Sort::ingen;
  if (i == langd) return s;

  // Ett mellanslag och ett nummer, 0 till 65535, utan inledande nollor.
  if (data[i] != ' ') return Sort::ingen;
  ++i;
  int siffror = langd - i;
  if (siffror < 1 || siffror > 5) return Sort::ingen;
  if (siffror > 1 && data[i] == '0') return Sort::ingen;
  uint32_t v = 0;
  for (; i < langd; ++i) {
    if (data[i] < '0' || data[i] > '9') return Sort::ingen;
    v = v * 10 + static_cast<uint32_t>(data[i] - '0');
  }
  if (v > 65535) return Sort::ingen;
  if (harNummer != nullptr) *harNummer = true;
  if (nummer != nullptr) *nummer = static_cast<uint16_t>(v);
  return s;
}

bool tillBeteende(Sort s, beteende::Handelse *h) {
  beteende::Handelse v;
  switch (s) {
    case Sort::fraga: v = beteende::FRAGA; break;
    case Sort::svar: v = beteende::SVAR; break;
    case Sort::klart: v = beteende::KLART; break;
    case Sort::bra: v = beteende::BRA; break;
    case Sort::illa: v = beteende::ILLA; break;
    default: return false;
  }
  if (h != nullptr) *h = v;
  return true;
}

Mottagare::Mottagare(const Installningar &s) : s_(s) { nollstall(); }

void Mottagare::nollstall() {
  polletter_ = s_.hog;
  borjat_ = false;
  fylldVid_ = 0;
  harForra_ = false;
  forraSort_ = Sort::ingen;
  forraNummer_ = 0;
  forraVid_ = 0;
  godkanda_ = ogiltiga_ = dubbletter_ = sparrade_ = 0;
}

Sort Mottagare::tag(const uint8_t *data, int langd, uint32_t nuMs) {
  bool harNummer = false;
  uint16_t nummer = 0;
  Sort s = tolka(data, langd, &harNummer, &nummer);
  if (s == Sort::ingen) {
    ++ogiltiga_;
    return Sort::ingen;
  }
  // Samma bud en gång till, skickat för säkerhets skull. Kostar ingen pollett.
  if (harNummer && harForra_ && s == forraSort_ && nummer == forraNummer_ && nuMs - forraVid_ < s_.dubblettMs) {
    ++dubbletter_;
    return Sort::ingen;
  }

  // Spärren: en pollett per bud, en ny var paMs millisekund, högst hog sparade.
  if (!borjat_) {
    borjat_ = true;
    fylldVid_ = nuMs;
  }
  uint32_t nya = s_.paMs > 0 ? (nuMs - fylldVid_) / s_.paMs : static_cast<uint32_t>(s_.hog);
  if (nya > 0) {
    if (nya >= static_cast<uint32_t>(s_.hog - polletter_)) {
      polletter_ = s_.hog;
      fylldVid_ = nuMs;   // full: tiden före räknas inte
    } else {
      polletter_ += static_cast<int>(nya);
      fylldVid_ += nya * s_.paMs;
    }
  }
  if (polletter_ <= 0) {
    ++sparrade_;
    return Sort::ingen;
  }
  if (polletter_ == s_.hog) fylldVid_ = nuMs;   // nästa pollett räknas från nu
  --polletter_;

  harForra_ = harNummer;
  forraSort_ = s;
  forraNummer_ = nummer;
  forraVid_ = nuMs;
  ++godkanda_;
  return s;
}

}  // namespace bud
