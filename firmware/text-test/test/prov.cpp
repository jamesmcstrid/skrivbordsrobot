// Prov på datorn för textritningen. Körs med make i den här mappen.
//
// 1. Typsnitten: alla tecken finns, siffrorna är lika breda, tabellerna är sorterade.
// 2. Platsen: all text ryms innanför cirkeln, med marginal till statusringen,
//    och texten i säkert läge krockar inte med ögonen.
// 3. Banden: det som ritas i band om högst 20 rader, bara där något ändrats,
//    blir exakt samma bild som en hel omritning. Säkert läge med rörligt
//    ansikte, räknare som byts och slumpad text på slumpade platser.
// 4. Bilder: en PNG per kandidat i bilder/.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "../src/ansikte.h"
#include "../src/skarmar.h"
#include "../src/text.h"
#include "../src/typsnitt.h"

#if defined(MED_ZLIB)
#include <zlib.h>
#endif

namespace {

constexpr int B = text::BREDD;
constexpr int H = text::HOJD;
constexpr int BAND = 20;

int fel = 0;

void misslyckat(const char *vad) {
  ++fel;
  printf("  FEL: %s\n", vad);
}

uint32_t fro = 12345u;
uint32_t slump() {
  fro ^= fro << 13;
  fro ^= fro >> 17;
  fro ^= fro << 5;
  return fro;
}
int slump(int a, int b) { return a + (int)(slump() % (uint32_t)(b - a + 1)); }

// ---------------------------------------------------------------- PNG

uint32_t crcTabell[256];

void crcStart() {
  for (uint32_t n = 0; n < 256; ++n) {
    uint32_t c = n;
    for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    crcTabell[n] = c;
  }
}

uint32_t crc(const uint8_t *d, size_t n, uint32_t c = 0xFFFFFFFFu) {
  for (size_t i = 0; i < n; ++i) c = crcTabell[(c ^ d[i]) & 0xFFu] ^ (c >> 8);
  return c;
}

void be32(std::vector<uint8_t> &v, uint32_t x) {
  v.push_back((uint8_t)(x >> 24));
  v.push_back((uint8_t)(x >> 16));
  v.push_back((uint8_t)(x >> 8));
  v.push_back((uint8_t)x);
}

void chunk(FILE *f, const char *typ, const std::vector<uint8_t> &data) {
  std::vector<uint8_t> v;
  be32(v, (uint32_t)data.size());
  size_t start = v.size();
  v.insert(v.end(), typ, typ + 4);
  v.insert(v.end(), data.begin(), data.end());
  uint32_t c = crc(v.data() + start, v.size() - start) ^ 0xFFFFFFFFu;
  be32(v, c);
  fwrite(v.data(), 1, v.size(), f);
}

std::vector<uint8_t> packa(const std::vector<uint8_t> &radata) {
#if defined(MED_ZLIB)
  uLongf n = compressBound(radata.size());
  std::vector<uint8_t> ut(n);
  compress2(ut.data(), &n, radata.data(), radata.size(), 9);
  ut.resize(n);
  return ut;
#else
  // Utan zlib: okomprimerade block. Filen blir stor men giltig.
  std::vector<uint8_t> ut = {0x78, 0x01};
  size_t i = 0;
  do {
    size_t n = radata.size() - i < 65535 ? radata.size() - i : 65535;
    ut.push_back(i + n >= radata.size() ? 1 : 0);
    ut.push_back((uint8_t)n);
    ut.push_back((uint8_t)(n >> 8));
    ut.push_back((uint8_t)~n);
    ut.push_back((uint8_t)(~n >> 8));
    ut.insert(ut.end(), radata.begin() + (long)i, radata.begin() + (long)(i + n));
    i += n;
  } while (i < radata.size());
  uint32_t a = 1, b = 0;
  for (uint8_t c : radata) {
    a = (a + c) % 65521u;
    b = (b + a) % 65521u;
  }
  be32(ut, (b << 16) | a);
  return ut;
#endif
}

void skrivPng(const char *namn, int w, int h, const std::vector<uint8_t> &rgb) {
  FILE *f = fopen(namn, "wb");
  if (f == nullptr) {
    printf("  Kunde inte skriva %s\n", namn);
    ++fel;
    return;
  }
  const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr;
  be32(ihdr, (uint32_t)w);
  be32(ihdr, (uint32_t)h);
  ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
  chunk(f, "IHDR", ihdr);
  std::vector<uint8_t> radata;
  radata.reserve((size_t)(w * 3 + 1) * (size_t)h);
  for (int y = 0; y < h; ++y) {
    radata.push_back(0);
    radata.insert(radata.end(), rgb.begin() + (long)y * w * 3, rgb.begin() + (long)(y + 1) * w * 3);
  }
  chunk(f, "IDAT", packa(radata));
  chunk(f, "IEND", {});
  fclose(f);
}

// ---------------------------------------------------------------- ritning

typedef std::vector<uint16_t> Bild;   // B x H, RGB565

// Ritar hela skärmen i ett enda anrop.
void helBild(const text::Skylt &s, int skarm, Bild &ut) {
  ut.assign((size_t)B * H, 0);
  skarmar::ritaRader(s, skarm, 0, H, ut.data());
}

// Ritar bara ändrade rader, i band om högst BAND rader, som på kortet.
// Ändringarna från ansiktet och texten slås ihop. Svarar med antal rader.
int andradeBand(text::Skylt &s, int skarm, Bild &skarmBild, bool allt) {
  uint8_t mask[H];
  memset(mask, allt ? 1 : 0, sizeof(mask));
  int y0, n;
  if (skarmar::medAnsikte(skarm))
    while (ansikte::nastaBand(H, &y0, &n))
      for (int y = y0; y < y0 + n; ++y) mask[y] = 1;
  while (s.nastaBand(H, &y0, &n))
    for (int y = y0; y < y0 + n; ++y) mask[y] = 1;

  static uint16_t buf[B * BAND];
  int summa = 0, y = 0;
  while (y < H) {
    if (!mask[y]) {
      ++y;
      continue;
    }
    int start = y;
    while (y < H && mask[y] && y - start < BAND) ++y;
    int rader = y - start;
    for (int i = 0; i < B * rader; ++i) buf[i] = 0xF81F;   // skräp, så att det syns om en rad inte ritas helt
    skarmar::ritaRader(s, skarm, start, rader, buf);
    memcpy(skarmBild.data() + (size_t)start * B, buf, (size_t)rader * B * sizeof(uint16_t));
    summa += rader;
  }
  return summa;
}

int skillnad(const Bild &a, const Bild &b) {
  int n = 0;
  for (size_t i = 0; i < a.size(); ++i) n += a[i] != b[i];
  return n;
}

void tillRgb(const Bild &bild, std::vector<uint8_t> &rgb, int w, int ox, int oy, bool visaCirkel) {
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < B; ++x) {
      uint16_t c = bild[(size_t)y * B + x];
      uint8_t r = (uint8_t)(((c >> 11) & 31) * 255 / 31);
      uint8_t g = (uint8_t)(((c >> 5) & 63) * 255 / 63);
      uint8_t bl = (uint8_t)((c & 31) * 255 / 31);
      float dx = (float)x + 0.5f - text::MITT, dy = (float)y + 0.5f - text::MITT;
      if (visaCirkel && dx * dx + dy * dy > text::MITT * text::MITT) {
        r = (uint8_t)(r / 3 + 40);   // utanför den synliga cirkeln
        g = (uint8_t)(g / 3 + 40);
        bl = (uint8_t)(bl / 3 + 40);
      }
      size_t i = ((size_t)(oy + y) * w + (size_t)(ox + x)) * 3;
      rgb[i] = r;
      rgb[i + 1] = g;
      rgb[i + 2] = bl;
    }
}

// ---------------------------------------------------------------- prov

const char *ALLA_TECKEN =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzÅÄÖåäö .,:-%/()+?";

uint16_t forstaKod(const char *&p) {   // enkel UTF-8 för provet
  uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return c;
  uint8_t d = (uint8_t)*p++;
  return (uint16_t)(((c & 0x1F) << 6) | (d & 0x3F));
}

void provaTypsnitt(const typsnitt::Typsnitt &ts) {
  char text_[160];
  for (const char *p = ALLA_TECKEN; *p != 0;) {
    uint16_t kod = forstaKod(p);
    const typsnitt::Tecken *t = text::hitta(ts, kod);
    if (t == nullptr || t->kod != kod) {
      snprintf(text_, sizeof(text_), "%s %d: tecknet U+%04X saknas", ts.namn, ts.storlek, kod);
      misslyckat(text_);
    }
  }
  const typsnitt::Tecken *noll = text::hitta(ts, '0');
  for (char c = '1'; c <= '9'; ++c)
    if (text::hitta(ts, (uint16_t)c)->steg != noll->steg) misslyckat("siffrorna är inte lika breda");
  for (int i = 1; i < ts.antalTecken; ++i)
    if (ts.tecken[i].kod <= ts.tecken[i - 1].kod) misslyckat("tecknen är inte sorterade");
  for (int i = 1; i < ts.antalKern; ++i) {
    uint32_t a = ((uint32_t)ts.kern[i - 1].forsta << 16) | ts.kern[i - 1].andra;
    uint32_t b = ((uint32_t)ts.kern[i].forsta << 16) | ts.kern[i].andra;
    if (b <= a) misslyckat("kerningen är inte sorterad");
  }
}

// Lägsta raden där ögonen ritar något, under 20 sekunder av uttrycket Vaken.
int ogonensNedersta() {
  ansikte::start(777u);
  ansikte::valj(0, 0.0f);
  ansikte::allaRader();
  Bild bild((size_t)B * H);
  int nedersta = 0;
  float t = 0.0f;
  for (int f = 0; f < 600; ++f) {
    t += 1.0f / 30.0f;
    ansikte::steg(t, 1.0f / 30.0f);
    if (f % 3 != 0) continue;
    ansikte::ritaRader(0, H, bild.data());
    for (int y = H - 1; y > nedersta; --y) {
      bool nagot = false;
      for (int x = 0; x < B && !nagot; ++x) {
        float dx = (float)x + 0.5f - text::MITT, dy = (float)y + 0.5f - text::MITT;
        if (dx * dx + dy * dy < 190.0f * 190.0f && bild[(size_t)y * B + x] != 0) nagot = true;
      }
      if (nagot) {
        nedersta = y;
        break;
      }
    }
  }
  return nedersta;
}

void provaPlats(const typsnitt::Kandidat &k, int ogonSlut) {
  static text::Skylt s;
  skarmar::Raknare stora = {99999, 99999, 99999, 99999};
  for (int skarm = 0; skarm < skarmar::ANTAL_SKARMAR; ++skarm) {
    skarmar::bygg(s, skarm, k, stora);
    float r = s.ytterstaRadie();
    int x0, y0, x1, y1, overst = H;
    for (int i = 0; i < s.antalBitar(); ++i)
      if (s.ruta(i, &x0, &y0, &x1, &y1) && y0 < overst) overst = y0;
    printf("  %-12s yttersta teckenhörn %5.1f av %.0f", skarmar::namn(skarm), r, text::TEXT_RADIE);
    if (skarm == skarmar::SAKERT_LAGE) printf(", texten börjar rad %d, ögonen slutar rad %d", overst, ogonSlut);
    printf("\n");
    if (!s.ryms()) misslyckat("texten går utanför cirkeln");
    if (skarm == skarmar::SAKERT_LAGE && overst <= ogonSlut + 4) misslyckat("texten ligger för nära ögonen");
  }
  // Andra texter på rad 2 i säkert läge.
  const char *andra[3] = {"Väntar på ny version", "3 omstarter", "Uppdatera via Wi-Fi"};
  skarmar::Raknare noll = {0, 0, 0, 0};
  {
    skarmar::bygg(s, skarmar::SAKERT_LAGE, k, noll);
    int x0, y0, x1, y1;
    s.ruta(1, &x0, &y0, &x1, &y1);
    printf("  Rad 2 i säkert läge har plats för %.0f bildpunkter\n", text::platsBredd(y0, y1));
  }
  for (const char *t : andra) {
    skarmar::bygg(s, skarmar::SAKERT_LAGE, k, noll);
    s.byt(1, t);
    printf("  Rad 2 i säkert läge: \"%s\" %.0f bildpunkter, %s\n", t, text::bredd(*k.liten, t),
           s.ryms() ? "ryms" : "ryms inte");
  }
  // Räknarnas tal ryms också när de är stora, och etikett och tal krockar inte.
  skarmar::bygg(s, skarmar::RAKNARE, k, stora);
  for (int i = 1; i + 1 < s.antalBitar(); i += 2) {
    int ax0, ay0, ax1, ay1, bx0, by0, bx1, by1;
    if (s.ruta(i, &ax0, &ay0, &ax1, &ay1) && s.ruta(i + 1, &bx0, &by0, &bx1, &by1) && ax1 + 8 > bx0)
      misslyckat("etikett och tal krockar på räknarskärmen");
  }
}

// Säkert läge: rörligt ansikte, en text som byts då och då.
int provaSakertLage(const typsnitt::Kandidat &k, int bilder) {
  static text::Skylt s;
  skarmar::Raknare r = {0, 0, 0, 0};
  ansikte::start(4242u);
  ansikte::valj(0, 0.0f);
  ansikte::allaRader();
  skarmar::bygg(s, skarmar::SAKERT_LAGE, k, r);
  Bild skarm((size_t)B * H, 0), facit;
  const char *andra[4] = {"Servona är av", "Väntar på ny version", "3 omstarter", "Servona är av"};
  float t = 0.0f;
  int felBilder = 0, rader = 0;
  for (int f = 0; f < bilder; ++f) {
    t += 1.0f / 30.0f;
    if (f % 45 == 44) s.byt(1, andra[(f / 45) % 4]);
    if (f % 200 == 199) s.bytFarg(0, (f / 200) % 2 ? skarmar::LJUS : skarmar::GUL);
    ansikte::steg(t, 1.0f / 30.0f);
    rader += andradeBand(s, skarmar::SAKERT_LAGE, skarm, f == 0);
    helBild(s, skarmar::SAKERT_LAGE, facit);
    if (skillnad(skarm, facit) != 0) ++felBilder;
  }
  if (felBilder) misslyckat("säkert läge: banden gav en annan bild än en hel omritning");
  printf("  Säkert läge: %d bilder, %d olika, i snitt %d rader per bild\n", bilder, felBilder, rader / bilder);
  return felBilder;
}

// Räknarna byts en i taget, bara de ändrade raderna ritas.
void provaRaknare(const typsnitt::Kandidat &k, int varv) {
  static text::Skylt s;
  skarmar::Raknare r = {2, 0, 1, 37};
  skarmar::bygg(s, skarmar::RAKNARE, k, r);
  Bild skarm((size_t)B * H, 0), facit;
  andradeBand(s, skarmar::RAKNARE, skarm, true);
  int felBilder = 0, rader = 0;
  for (int v = 0; v < varv; ++v) {
    switch (slump() % 5) {
      case 0: r.stromfall += 1; break;
      case 1: r.vakthund += (uint32_t)slump(1, 3); break;
      case 2: r.krasch += 1; break;
      case 3: r.vanlig = (r.vanlig * 7u + 1u) % 100000u; break;
      default: break;   // ingen ändring
    }
    skarmar::visaRaknare(s, r);
    rader += andradeBand(s, skarmar::RAKNARE, skarm, false);
    helBild(s, skarmar::RAKNARE, facit);
    if (skillnad(skarm, facit) != 0) ++felBilder;
  }
  if (felBilder) misslyckat("räknare: banden gav en annan bild än en hel omritning");
  printf("  Räknare: %d byten, %d olika, i snitt %.1f rader per byte\n", varv, felBilder, (double)rader / varv);
}

// Slumpad text på slumpade platser, också utanför skärmen.
void provaSlump(const typsnitt::Kandidat &k, int varv) {
  static text::Skylt s;
  skarmar::Raknare r = {0, 0, 0, 0};
  skarmar::bygg(s, skarmar::TECKENTAVLA, k, r);   // tom svart botten att börja från
  s.tom();
  const char *delar[] = {"a", "Å", "ä", "Ö", "T", "V", "y", "j", "1", "0", " ", ".", "%", "/", "(", ")", "+",
                         "-", ":", "W", "g", "Q", "f", "\xff", "\xc3", "\xe2\x82\xac"};   // de sista är fel eller saknas
  const int antalDelar = (int)(sizeof(delar) / sizeof(delar[0]));
  for (int i = 0; i < text::MAX_BITAR; ++i) {
    const typsnitt::Typsnitt &ts = (i % 2) ? *k.stor : *k.liten;
    s.lagg(ts, "Hej", slump(-40, B + 40), slump(-30, H + 40), (text::Justering)(i % 3), skarmar::LJUS);
  }
  Bild skarm((size_t)B * H, 0), facit;
  andradeBand(s, skarmar::TECKENTAVLA, skarm, true);
  int felBilder = 0;
  for (int v = 0; v < varv; ++v) {
    std::string t;
    int n = slump(0, 30);
    for (int j = 0; j < n; ++j) t += delar[slump(0, antalDelar - 1)];
    int bit = slump(0, text::MAX_BITAR - 1);
    if (slump() % 4 == 0) s.bytFarg(bit, (uint16_t)slump());
    else s.byt(bit, t.c_str());
    andradeBand(s, skarmar::TECKENTAVLA, skarm, false);
    helBild(s, skarmar::TECKENTAVLA, facit);
    if (skillnad(skarm, facit) != 0) ++felBilder;
  }
  if (felBilder) misslyckat("slumpad text: banden gav en annan bild än en hel omritning");
  printf("  Slumpad text: %d byten, %d olika\n", varv, felBilder);
}

// Hel omritning i ett anrop mot band om 20 och om 7 rader.
void provaBandstorlek(const typsnitt::Kandidat &k) {
  static text::Skylt s;
  skarmar::Raknare r = {2, 0, 1, 37};
  for (int skarm = 0; skarm < skarmar::ANTAL_SKARMAR; ++skarm) {
    ansikte::start(99u);
    ansikte::allaRader();
    ansikte::steg(0.5f, 0.03f);
    skarmar::bygg(s, skarm, k, r);
    Bild hel, delad((size_t)B * H);
    helBild(s, skarm, hel);
    const int storlekar[2] = {20, 7};
    for (int st : storlekar) {
      for (int y = 0; y < H; y += st) {
        int n = H - y < st ? H - y : st;
        skarmar::ritaRader(s, skarm, y, n, delad.data() + (size_t)y * B);
      }
      if (skillnad(hel, delad) != 0) misslyckat("band och hel bild skiljer sig");
    }
  }
}

// En bild per kandidat: säkert läge, räknarna, teckentavlan och en förstoring.
void skrivBilder(const typsnitt::Kandidat &k, const char *filnamn) {
  constexpr int RUBRIK = 52, LUCKA = 16, PANELER = 4;
  const int w = PANELER * B + (PANELER - 1) * LUCKA, h = RUBRIK + H;
  std::vector<uint8_t> rgb((size_t)w * h * 3, 24);
  static text::Skylt s, rubrik;
  skarmar::Raknare r = {2, 0, 1, 37};
  Bild bild, ruta;

  ansikte::start(4242u);
  ansikte::valj(0, 0.0f);
  ansikte::allaRader();
  float t = 0.0f;
  for (int f = 0; f < 75; ++f) {   // till en stund då ögonen är öppna och tittar ner lite
    t += 1.0f / 30.0f;
    ansikte::steg(t, 1.0f / 30.0f);
  }
  Bild sakert;
  for (int skarm = 0; skarm < skarmar::ANTAL_SKARMAR; ++skarm) {
    skarmar::bygg(s, skarm, k, r);
    helBild(s, skarm, bild);
    if (skarm == skarmar::SAKERT_LAGE) sakert = bild;
    tillRgb(bild, rgb, w, skarm * (B + LUCKA), RUBRIK, true);
  }

  // Förstoring 4 gånger av början på "Säkert läge".
  skarmar::bygg(s, skarmar::SAKERT_LAGE, k, r);
  int x0, y0, x1, y1;
  s.ruta(0, &x0, &y0, &x1, &y1);
  const int sida = B / 4, fx = x0 - 6, fy = (y0 + y1) / 2 - sida / 2 + 14;
  Bild stor((size_t)B * H, 0);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < B; ++x) {
      int sx = fx + x / 4, sy = fy + y / 4;
      if (sx >= 0 && sx < B && sy >= 0 && sy < H) stor[(size_t)y * B + x] = sakert[(size_t)sy * B + sx];
    }
  tillRgb(stor, rgb, w, 3 * (B + LUCKA), RUBRIK, false);

  // Rubriker, ritade med kandidatens eget lilla typsnitt.
  const char *rubriker[PANELER] = {k.namn, "Räknare", "Teckentavla", "Förstorat 4 gånger"};
  for (int p = 0; p < PANELER; ++p) {
    rubrik.tom();
    rubrik.lagg(*k.liten, rubriker[p], 8, 34, text::VANSTER, skarmar::LJUS);
    Bild rb((size_t)B * H, text::rgb(24, 24, 24));
    rubrik.ritaRader(0, RUBRIK, rb.data());
    for (int y = 0; y < RUBRIK; ++y)
      for (int x = 0; x < B; ++x) {
        uint16_t c = rb[(size_t)y * B + x];
        size_t i = ((size_t)y * w + (size_t)(p * (B + LUCKA) + x)) * 3;
        rgb[i] = (uint8_t)(((c >> 11) & 31) * 255 / 31);
        rgb[i + 1] = (uint8_t)(((c >> 5) & 63) * 255 / 63);
        rgb[i + 2] = (uint8_t)((c & 31) * 255 / 31);
      }
  }
  skrivPng(filnamn, w, h, rgb);
  printf("  Skrev %s\n", filnamn);
}

}  // namespace

int main(int argc, char **argv) {
  crcStart();
  bool snabb = argc > 1 && strcmp(argv[1], "snabb") == 0;
  int ogonSlut = ogonensNedersta();

  for (int i = 0; i < typsnitt::ANTAL_KANDIDATER; ++i) {
    const typsnitt::Kandidat &k = typsnitt::KANDIDATER[i];
    printf("%s: stor %d och liten %d bildpunkter per em, %u + %u = %u byte flash\n", k.namn, k.stor->storlek,
           k.liten->storlek, (unsigned)k.stor->flash, (unsigned)k.liten->flash,
           (unsigned)(k.stor->flash + k.liten->flash));
    provaTypsnitt(*k.stor);
    provaTypsnitt(*k.liten);
    provaPlats(k, ogonSlut);
    provaBandstorlek(k);
    provaSakertLage(k, snabb ? 300 : 3000);
    provaRaknare(k, snabb ? 200 : 2000);
    provaSlump(k, snabb ? 200 : 3000);
    if (!snabb) {
      char namn[64];
      std::string id = k.namn;
      for (char &c : id) c = (c == ' ') ? '-' : (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
      snprintf(namn, sizeof(namn), "bilder/%s.png", id.c_str());
      skrivBilder(k, namn);
    }
    printf("\n");
  }

  if (fel == 0) printf("Alla prov gick igenom.\n");
  else printf("%d prov misslyckades.\n", fel);
  return fel == 0 ? 0 : 1;
}
