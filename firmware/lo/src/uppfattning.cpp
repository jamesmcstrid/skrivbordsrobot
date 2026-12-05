// uppfattning: sinnena kopplade till beteendet. Se uppfattning.h.

#include "uppfattning.h"

#include <stdarg.h>
#include <stdio.h>

#include "koppling.h"

namespace uppfattning {
namespace {

sinnen::Sinnen sinne;
sensorlasning::Lasare lasare;
bool harSensor = false;
bool skickar = false;   // bild() lämnar en händelse till beteendet just nu
sensorlasning::Prov senaste = {0, 0, 0, 0, 0, 0};

// Sinnens klocka. Mikrosekunderna läggs ihop, så att millisekunderna inte
// hoppar när micros() slår runt.
uint32_t klockaUs = 0, klockaMs = 0, restUs = 0;

uint32_t tillMs(uint32_t nuUs) {
  int32_t d = static_cast<int32_t>(nuUs - klockaUs);
  if (d <= 0) return klockaMs;   // en tid som tagits före den förra flyttar inte klockan bakåt
  klockaUs = nuUs;
  restUs += static_cast<uint32_t>(d);
  klockaMs += restUs / 1000u;
  restUs %= 1000u;
  return klockaMs;
}

// Lägger till text i buf. Håller räkningen på var texten slutar.
struct Rad {
  char *buf;
  size_t n, len;
  // Som printf. Attributet låter kompilatorn kontrollera formatet (this räknas som 1).
  __attribute__((format(printf, 2, 3))) void lagg(const char *fmt, ...) {
    if (len + 1 >= n) return;
    va_list a;
    va_start(a, fmt);
    int k = vsnprintf(buf + len, n - len, fmt, a);
    va_end(a);
    if (k > 0) len = (len + static_cast<size_t>(k) < n) ? len + static_cast<size_t>(k) : n - 1;
  }
  // Ett tal med decimalkomma, högerställt i bredd tecken.
  void tal(float v, int bredd, int decimaler) {
    size_t fore = len;
    lagg("%*.*f", bredd, decimaler, static_cast<double>(v));
    for (size_t i = fore; i < len; ++i)
      if (buf[i] == '.') buf[i] = ',';
  }
};

const char *skurNamn(sinnen::Skurdom d) {
  switch (d) {
    case sinnen::Skurdom::knuff: return "knuff";
    case sinnen::Skurdom::lyft: return "ingen knuff, Lo är lyft";
    case sinnen::Skurdom::finger: return "ingen knuff, ett finger rörde skärmen";
    case sinnen::Skurdom::inteStilla: return "ingen knuff, Lo stod inte still före";
    case sinnen::Skurdom::forLang: return "ingen knuff, för lång";
    case sinnen::Skurdom::forSvag: return "ingen knuff, för svag";
    case sinnen::Skurdom::lutar: return "ingen knuff, Lo lutar för mycket";
  }
  return "";
}

const char *beroringNamn(sinnen::Beroringsdom d) {
  switch (d) {
    case sinnen::Beroringsdom::peta: return "petning";
    case sinnen::Beroringsdom::klapp: return "klapp";
    case sinnen::Beroringsdom::forLang: return "ingen petning, fingret låg kvar för länge";
    case sinnen::Beroringsdom::forLangt: return "ingen petning, fingret flyttade sig för långt för en petning och för kort för en klapp";
  }
  return "";
}

}  // namespace

void start(uint32_t nuUs, bool sensorFinns) {
  sinne.nollstall();
  lasare.start(nuUs);
  harSensor = sensorFinns;
  skickar = false;
  senaste = {0, 0, 0, 0, 0, 0};
  klockaUs = nuUs;
  klockaMs = 0;
  restUs = 0;
}

bool sensorFinns() { return harSensor && !lasare.tappad(); }

bool dags(uint32_t nuUs) { return sensorFinns() && lasare.dags(nuUs); }

bool behoverOmlasning(const int16_t ra[6]) { return lasare.misstankt(ra); }

void sensor(int16_t ra[6], const int16_t *igen, uint32_t nuUs, bool servonRor) {
  lasare.lyckad(ra, igen, nuUs);
  senaste = sensorlasning::skala(ra);
  sinnen::Sensorprov p{senaste.ax, senaste.ay, senaste.az, senaste.gx, senaste.gy, senaste.gz, tillMs(nuUs)};
  sinne.sensor(p, servonRor);
}

bool sensorFel() { return lasare.misslyckad(); }

void pek(bool nere, float x, float y, uint32_t nuUs) {
  sinnen::Pekprov p{nere, x, y, tillMs(nuUs)};
  sinne.pek(p);
}

beteende::Handelse tillBeteende(sinnen::Handelse h) {
  switch (h) {
    case sinnen::Handelse::peta: return beteende::PETA;
    case sinnen::Handelse::klapp: return beteende::KLAPP;
    case sinnen::Handelse::knuff: return beteende::KNUFF;
    case sinnen::Handelse::lyft: return beteende::LYFT;
    case sinnen::Handelse::ner: return beteende::NER;
    case sinnen::Handelse::skaka: return beteende::SKAKA;
    case sinnen::Handelse::valt: return beteende::VALT;
    case sinnen::Handelse::upp: return beteende::UPP;
    default: return beteende::ANTAL_HANDELSER;
  }
}

int bild(float t) {
  int antal = 0;
  sinnen::Handelse h;
  uint32_t tid;
  while (sinne.nasta(&h, &tid)) {
    beteende::Handelse b = tillBeteende(h);
    if (b == beteende::ANTAL_HANDELSER) continue;
    // Petning och klapp kommer från skärmen: då tittar Lo inte bort,
    // eftersom blicken redan följer fingret.
    bool franSkarmen = h == sinnen::Handelse::peta || h == sinnen::Handelse::klapp;
    skickar = true;
    koppling::handelse(b, t, franSkarmen);
    skickar = false;
    ++antal;
  }
  sinnen::Finger f = sinne.finger();
  koppling::pek(f.nere, f.x, f.y, t);
  return antal;
}

bool franSinnen() { return skickar; }

uint32_t ms() { return klockaMs; }

sinnen::Lage lage() { return sinne.lage(); }
sinnen::Finger finger() { return sinne.finger(); }
sensorlasning::Prov senasteProv() { return senaste; }
const sensorlasning::Matning &matning() { return lasare.matning(); }
void nollaMatning() { lasare.nollaMatning(); }
bool senasteSkur(sinnen::Skur *s) { return sinne.senasteSkur(s); }
bool senasteBeroring(sinnen::Beroring *b) { return sinne.senasteBeroring(b); }
void sattUpprattNu() { sinne.sattUpprattNu(); }

int loggrad(char *buf, size_t n) {
  Rad r{buf, n, 0};
  if (n == 0) return 0;
  buf[0] = 0;
  sinnen::Lage l = sinne.lage();
  r.lagg("Sensor %lu ms | a ", static_cast<unsigned long>(klockaMs));
  r.tal(senaste.ax, 6, 3);
  r.tal(senaste.ay, 7, 3);
  r.tal(senaste.az, 7, 3);
  r.lagg(" g | w ");
  r.tal(senaste.gx, 6, 1);
  r.tal(senaste.gy, 7, 1);
  r.tal(senaste.gz, 7, 1);
  r.lagg(" grader/s | stöt ");
  r.tal(l.stot, 5, 3);
  r.lagg(" g | vrid ");
  r.tal(l.vrid, 5, 1);
  r.lagg(" | vinkel ");
  r.tal(l.vinkel, 5, 1);
  r.lagg(" | stilla ");
  r.tal(l.stillaS, 5, 1);
  r.lagg(" s | skur ");
  if (l.skurTid > 0.0f || l.skurTopp > 0.0f) {
    r.tal(l.skurTid, 4, 2);
    r.lagg(" s ");
    r.tal(l.skurTopp, 5, 3);
    r.lagg(" g ");
    r.tal(l.skurVrid, 4, 1);
    r.lagg(" grader");
  } else {
    r.lagg("-");
  }
  r.lagg(" | vändningar %d |", l.vandningar);
  if (!harSensor) r.lagg(" ingen sensor");
  else if (lasare.tappad()) r.lagg(" sensorn tappad");
  else if (!l.redo) r.lagg(" lär in nollpunkt och upprätt");
  else r.lagg(" redo");
  if (l.lyft) r.lagg(", lyft");
  if (l.valt) r.lagg(", ligger");
  if (l.skakar) r.lagg(", skakar");
  sinnen::Finger f = sinne.finger();
  if (f.nere) r.lagg(", finger %d %d", static_cast<int>(f.x + 0.5f), static_cast<int>(f.y + 0.5f));
  return static_cast<int>(r.len);
}

int matningsrad(char *buf, size_t n, uint32_t tidUs) {
  Rad r{buf, n, 0};
  if (n == 0) return 0;
  buf[0] = 0;
  const sensorlasning::Matning &m = lasare.matning();
  float sek = tidUs * 0.000001f;
  r.lagg("Sensorn: ");
  r.tal(sek > 0.0f ? m.prov / sek : 0.0f, 1, 1);
  r.lagg(" prov/s, längsta glapp ");
  r.tal(m.glappMaxUs * 0.001f, 1, 1);
  r.lagg(" ms, läsfel %lu, omläsningar %lu, lagade %lu", static_cast<unsigned long>(m.lasfel),
         static_cast<unsigned long>(m.omlasningar), static_cast<unsigned long>(m.lagade));
  return static_cast<int>(r.len);
}

int skurrad(char *buf, size_t n, const sinnen::Skur &s) {
  Rad r{buf, n, 0};
  if (n == 0) return 0;
  buf[0] = 0;
  r.lagg("Stöt %lu ms: ", static_cast<unsigned long>(s.slutMs));
  r.tal(s.langd, 1, 2);
  r.lagg(" s, topp ");
  r.tal(s.topp, 1, 3);
  r.lagg(" g, vridning ");
  r.tal(s.vridning, 1, 1);
  r.lagg(" grader: %s", skurNamn(s.dom));
  return static_cast<int>(r.len);
}

int beroringsrad(char *buf, size_t n, const sinnen::Beroring &b) {
  Rad r{buf, n, 0};
  if (n == 0) return 0;
  buf[0] = 0;
  r.lagg("Beröring %lu ms: ", static_cast<unsigned long>(b.slutMs));
  r.tal(b.langd, 1, 2);
  r.lagg(" s, %d bildpunkter från landningen, drag %d: %s", static_cast<int>(b.avstand + 0.5f),
         static_cast<int>(b.drag + 0.5f), beroringNamn(b.dom));
  return static_cast<int>(r.len);
}

}  // namespace uppfattning
