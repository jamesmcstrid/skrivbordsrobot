// Prov av takten: hittar sinnen knuff, skakning, lyft och vält också när
// sensorn läses i den takt och med de ojämna tidssteg som firmware/lo har?
//
// Varje förlopp körs 20 gånger med olika brus och olika förskjutning mellan
// bilderna och världen, på tre sätt (varld.h):
// - som firmware/lo: varje varv i slingan, efter pekytan och mellan banden,
// - en gång per bild, i början av bilden,
// - exakt 100 gånger per sekund utan att ta tid, som jämförelse.
// Sättet som firmware/lo använder ska ge rätt händelser i alla 20 körningar.
// De andra två skrivs ut för jämförelse.
//
// Först prov av sensorlasning: takten och lagningen av halvlästa värden.
// Sist: samma stillhet med och utan lagning, med en axel exakt på en gräns
// mellan två höga byte.
//
// Bygg och kör: make takt (i den här mappen).

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "varld.h"

using namespace varld;

namespace {

int felTotalt = 0;

void kontroll(bool ok, const char *text) {
  if (!ok) {
    printf("FEL   %s\n", text);
    ++felTotalt;
  }
}

// ------------------------------------------------------------ sensorlasning

void provaLasaren() {
  using sensorlasning::Lasare;
  printf("sensorlasning\n");

  // Takten: högst en gång per period, och den tar igen en sen fråga.
  {
    Lasare l;
    l.start(1000);
    int ja = 0;
    for (uint32_t t = 1000; t < 1000 + 1000000; t += 700)
      if (l.dags(t)) ++ja;
    kontroll(ja >= 99 && ja <= 101, "takten: 100 läsningar på en sekund när frågan kommer var 0,7 ms");
    printf("  frågor var 0,7 ms: %d läsningar på en sekund\n", ja);
  }
  {
    // micros() slår runt mitt i.
    Lasare l;
    uint32_t t = 0xFFFFFFFFu - 50000u;
    l.start(t);
    int ja = 0;
    for (int i = 0; i < 2000; ++i, t += 500)
      if (l.dags(t)) ++ja;
    kontroll(ja >= 99 && ja <= 101, "takten: tål att micros() slår runt");
  }
  {
    // Ett långt glapp: takten börjar om, och glappet syns i mätningen.
    Lasare l;
    l.start(0);
    l.dags(0);
    l.dags(10000);
    bool b = l.dags(60000);
    kontroll(b && l.matning().glappMaxUs == 50000, "takten: ett glapp på 50 ms syns som längsta glapp");
    kontroll(!l.dags(65000) && l.dags(70000), "takten: börjar om efter glappet");
  }

  // Halvläst: låg byte ur det gamla provet, hög byte ur det nya.
  {
    Lasare l;
    l.start(0);
    int16_t a[6] = {511, -3842, 0, 40, 0, 7};
    l.lyckad(a, nullptr, 0);
    int16_t b[6] = {0x02FF, -3842, 0, 40, static_cast<int16_t>(0xFF00), 7};   // 767 i stället för 512, och -256 i stället för -1
    int n = l.lyckad(b, nullptr, 10000);
    kontroll(n == 2 && b[0] == 511 && b[4] == 0, "lagning: två halvlästa värden flyttas 256 steg tillbaka");
    int16_t c[6] = {513, -3842, 0, 40, -1, 7};
    n = l.lyckad(c, nullptr, 20000);
    kontroll(n == 0 && c[0] == 513 && c[4] == -1, "lagning: nästa prov, rätt läst, lämnas som det är");
  }
  {
    // En verklig rörelse på cirka 256 steg som stannar: högst ett prov blir fel.
    Lasare l;
    l.start(0);
    int16_t a[6] = {0x01F8, 0, 0, 0, 0, 0};
    l.lyckad(a, nullptr, 0);
    int lagade = 0;
    for (int i = 0; i < 19; ++i) {
      // 0x02F8: hopp 256 med låg byte 0xF8 första gången, ser ut som halvläst. Sedan stilla där.
      int16_t b[6] = {0x02F8, 0, 0, 0, 0, 0};
      lagade += l.lyckad(b, nullptr, 10000u * (i + 1));
    }
    kontroll(lagade <= 1, "lagning: drar inte med sig följande prov när en axel verkligen hoppar 256 steg");
    printf("  verkligt hopp på 256 steg som stannar: %d prov lagade av 19\n", lagade);
  }
  {
    // Halvläst två prov i rad på samma axel. Utan ny läsning lagas bara det
    // första, med en ny läsning båda.
    for (int medIgen = 0; medIgen < 2; ++medIgen) {
      Lasare l;
      l.start(0);
      int16_t a[6] = {-3841, 0, 0, 0, 0, 0};   // 0xF0FF, strax under en gräns
      l.lyckad(a, nullptr, 0);
      int16_t ratt[6] = {-3840, 0, 0, 0, 0, 0};
      int16_t b[6] = {static_cast<int16_t>(-3841 + 256), 0, 0, 0, 0, 0};   // halvläst: 0xF1FF
      kontroll(l.misstankt(b), "omläsning: ett halvläst värde är misstänkt");
      l.lyckad(b, medIgen ? ratt : nullptr, 10000);
      int16_t c[6] = {static_cast<int16_t>(-3841 + 256), 0, 0, 0, 0, 0};   // halvläst igen
      l.lyckad(c, medIgen ? ratt : nullptr, 20000);
      bool bada = b[0] < -3800 && c[0] < -3800;
      if (medIgen) kontroll(bada, "omläsning: två halvlästa i rad lagas båda med en ny läsning");
      else kontroll(!bada && b[0] < -3800, "omläsning: utan ny läsning lagas bara det första");
    }
  }
  {
    // För gammalt förra prov: ingen lagning.
    Lasare l;
    l.start(0);
    int16_t a[6] = {511, 0, 0, 0, 0, 0};
    l.lyckad(a, nullptr, 0);
    int16_t b[6] = {0x02FF, 0, 0, 0, 0, 0};
    kontroll(l.lyckad(b, nullptr, 60000) == 0, "lagning: inget lagas när förra provet är äldre än 50 ms");
  }
  {
    // Läsfel: tappad efter 50 i rad, och det sägs en gång.
    Lasare l;
    l.start(0);
    int sagt = 0;
    for (int i = 0; i < 120; ++i)
      if (l.misslyckad()) ++sagt;
    kontroll(l.tappad() && sagt == 1, "läsfel: tappad efter 50 i rad, sagt en gång");
  }
}

// ------------------------------------------------------------ förloppen

struct Forlopp {
  const char *namn;
  std::vector<std::string> vantat;
  std::function<void(Sim &)> kor;
  int korningar;
  // alla: som firmware/lo ska ge rätt händelser i alla körningar.
  // somIdeal: som firmware/lo ska inte hitta färre än exakt 100 per sekund,
  //   med en tiondels marginal för bruset.
  // inget: skrivs bara ut.
  enum Krav { alla, somIdeal, inget } krav = alla;
};

void start(Sim &s) { s.borja(); }   // nollpunkt och upprätt läge lärs in

std::vector<Forlopp> forloppen() {
  std::vector<Forlopp> f;
  f.push_back({"stilla i en minut", {}, [](Sim &s) { s.vila(60.0f); }, 4});
  f.push_back({"knack i bordet, 0,20 g", {"Knuff"}, [](Sim &s) {
                 start(s);
                 s.stot(LUTAXEL, 0.20f, 25.0f, 0.03f, 0.2f, 3.0f);
                 s.vila(2.0f);
               }, 20});
  // Svagare knack: efter sensorns filter når de 0,025 till 0,05 g, alltså
  // kring knuffAcc (0,04 g). Om det blir en knuff beror på bruset och var
  // läsningarna hamnar mot stöten, också med exakt 100 läsningar per sekund.
  f.push_back({"svagt knack, 0,14 g", {"Knuff"}, [](Sim &s) {
                 start(s);
                 s.stot(UPP, 0.14f, 30.0f, 0.02f, 0.2f);
                 s.vila(2.0f);
               }, 40, Forlopp::somIdeal});
  f.push_back({"knack vid tröskeln, 0,10 g (inget krav)", {"Knuff"}, [](Sim &s) {
                 start(s);
                 s.stot(UPP, 0.10f, 30.0f, 0.02f, 0.2f);
                 s.vila(2.0f);
               }, 40, Forlopp::inget});
  f.push_back({"två knack med en sekund emellan", {"Knuff", "Knuff"}, [](Sim &s) {
                 start(s);
                 s.stot(LUTAXEL, 0.15f, 25.0f, 0.03f, 0.2f);
                 s.vila(1.0f);
                 s.stot(UPP, 0.15f, 30.0f, 0.03f, 0.2f);
                 s.vila(2.0f);
               }, 20});
  f.push_back({"tangentbordet, 0,02 g", {}, [](Sim &s) {
                 start(s);
                 for (int i = 0; i < 10; ++i) {
                   s.stot(UPP, 0.02f, 25.0f, 0.02f, 0.15f);
                   s.vila(0.15f);
                 }
                 s.vila(2.0f);
               }, 20});
  f.push_back({"lyft, bärs omkring och ställs ner", {"Lyft", "Ställ ner"}, [](Sim &s) {
                 start(s);
                 s.hissa(0.25f, 0.3f);
                 s.baras(3.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 s.vila(3.0f);
               }, 20});
  f.push_back({"skakning", {"Lyft", "Skaka", "Ställ ner"}, [](Sim &s) {
                 start(s);
                 s.hissa(0.25f, 0.3f);
                 s.baras(0.6f, 5.0f, 0.8f);
                 s.skakas(1.5f, 1.5f, 5.0f, 9.0f);
                 s.baras(1.0f, 5.0f, 1.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.vila(3.0f);
               }, 20});
  f.push_back({"snabb skakning, 8 gånger per sekund", {"Lyft", "Skaka", "Ställ ner"}, [](Sim &s) {
                 start(s);
                 s.hissa(0.25f, 0.3f);
                 s.baras(0.6f, 5.0f, 0.8f);
                 s.skakas(1.5f, 1.5f, 8.0f, 6.0f);
                 s.baras(1.0f, 5.0f, 1.0f);
                 s.hissa(-0.2f, 0.25f);
                 s.vila(3.0f);
               }, 20});
  f.push_back({"vält åt sidan och upp", {"Välter", "Res upp"}, [](Sim &s) {
                 start(s);
                 s.vrida(SIDAXEL, 90.0f, 0.4f);
                 s.stot(UPP, 0.5f, 30.0f, 0.04f, 0.2f, 20.0f);
                 s.vila(3.0f);
                 s.vrida(SIDAXEL, -90.0f, 1.0f, 0.02f);
                 s.stot(UPP, 0.1f, 25.0f, 0.03f, 0.15f);
                 s.vila(3.0f);
               }, 20});
  f.push_back({"vält bakåt", {"Välter", "Res upp"}, [](Sim &s) {
                 start(s);
                 s.vrida(LUTAXEL, -75.0f, 0.5f);
                 s.stot(UPP, 0.6f, 30.0f, 0.04f, 0.2f, 30.0f);
                 s.vila(2.0f);
                 s.vrida(LUTAXEL, 75.0f, 0.8f, 0.02f);
                 s.vila(3.0f);
               }, 20});
  f.push_back({"knack medan servot rör sig (B15)", {}, [](Sim &s) {
                 start(s);
                 s.servo = true;
                 s.vrida(VRIDAXEL, 20.0f, 0.5f);
                 s.stot(LUTAXEL, 0.2f, 25.0f, 0.03f, 0.2f);
                 s.vrida(VRIDAXEL, -20.0f, 0.5f);
                 s.servo = false;
                 s.vila(2.0f);
               }, 20});
  return f;
}

struct Takt {
  long lasningar = 0;
  double sek = 0, glappSumma = 0;
  uint32_t glappMin = 0xFFFFFFFFu, glappMax = 0, arbeteMax = 0;
  long bilder = 0, hela = 0;
};

}  // namespace

int main(int argc, char **argv) {
  uint32_t grund = argc > 1 ? static_cast<uint32_t>(strtoul(argv[1], nullptr, 10)) : 1u;
  provaLasaren();

  const Lasning satt[3] = {Lasning::lo, Lasning::enPerBild, Lasning::ideal};
  Takt takt[3];
  printf("\n%-38s %-18s %-18s %-18s\n", "Förlopp (rätt händelser av körningar)", namn(satt[0]), namn(satt[1]), namn(satt[2]));
  for (const Forlopp &f : forloppen()) {
    int ratt[3] = {0, 0, 0};
    std::string exempel[3];
    for (int k = 0; k < 3; ++k) {
      for (int i = 0; i < f.korningar; ++i) {
        uint32_t fro = grund * 7919u + static_cast<uint32_t>(i) * 104729u + 11u;
        uint32_t fas = (fro % 33333u);
        Sim s(fro, satt[k], 0, fas);
        f.kor(s);
        if (s.namnen() == f.vantat) ++ratt[k];
        else if (exempel[k].empty()) exempel[k] = lista(s.namnen());
        Takt &t = takt[k];
        t.lasningar += s.lasningar;
        t.sek += s.sek();
        t.glappSumma += s.glappSumma;
        if (s.glappMinUs < t.glappMin) t.glappMin = s.glappMinUs;
        if (s.glappMaxUs > t.glappMax) t.glappMax = s.glappMaxUs;
        if (s.arbeteMaxUs > t.arbeteMax) t.arbeteMax = s.arbeteMaxUs;
        t.bilder += s.bilder;
        t.hela += s.helaBilder;
      }
    }
    char kol[3][32];
    for (int k = 0; k < 3; ++k) snprintf(kol[k], sizeof(kol[k]), "%d av %d", ratt[k], f.korningar);
    printf("%-38s %-18s %-18s %-18s\n", f.namn, kol[0], kol[1], kol[2]);
    printf("    väntat: %s\n", lista(f.vantat).c_str());
    for (int k = 0; k < 3; ++k)
      if (!exempel[k].empty()) printf("    %s, till exempel: %s\n", namn(satt[k]), exempel[k].c_str());
    if (f.krav == Forlopp::alla && ratt[0] != f.korningar) {
      printf("FEL   %s: som firmware/lo gav fel händelser\n", f.namn);
      ++felTotalt;
    }
    if (f.krav == Forlopp::somIdeal && ratt[0] < ratt[2] - f.korningar / 10) {
      printf("FEL   %s: som firmware/lo hittade färre än exakt 100 per sekund\n", f.namn);
      ++felTotalt;
    }
  }

  printf("\nTakten i proven ovan:\n");
  for (int k = 0; k < 3; ++k) {
    const Takt &t = takt[k];
    double medel = t.lasningar > 1 ? t.glappSumma / (t.lasningar - 1) : 0;
    printf("  %-22s %6.1f läsningar/s, tid mellan läsningar %4.1f till %5.1f ms (medel %4.1f), "
           "längsta bild %4.1f ms, hela omritningar %ld av %ld bilder\n",
           namn(satt[k]), t.lasningar / t.sek, t.glappMin / 1000.0, t.glappMax / 1000.0, medel / 1000.0,
           t.arbeteMax / 1000.0, t.hela, t.bilder);
  }

  // Stillhet med en axel på gränsen: med och utan lagning.
  printf("\nStilla i fem minuter, y-axeln på en gräns mellan två höga byte, gyrots z kring noll:\n");
  {
    Sim s(4242u);
    s.vila(300.0f);
    const sensorlasning::Matning &m = uppfattning::matning();
    printf("  med lagning:  händelser %s, lagade värden %lu av %lu läsningar\n", lista(s.namnen()).c_str(),
           static_cast<unsigned long>(m.lagade), static_cast<unsigned long>(m.prov));
    kontroll(s.fick.empty(), "stilla i fem minuter med lagning gav händelser");
  }
  {
    Sim s(4242u);
    sinnen::Sinnen egen;
    std::vector<std::string> fick;
    s.lasare = [&](int16_t ra[6], uint32_t mik) {
      sensorlasning::Prov p = sensorlasning::skala(ra);
      egen.sensor({p.ax, p.ay, p.az, p.gx, p.gy, p.gz, mik / 1000u}, false);
      sinnen::Handelse h;
      uint32_t t;
      while (egen.nasta(&h, &t)) fick.push_back(sinnen::namn(h));
    };
    s.vila(300.0f);
    printf("  utan lagning: händelser %s\n", lista(fick).c_str());
  }

  printf("\n%s\n", felTotalt == 0 ? "Alla prov av takten godkända." : "Några prov av takten föll.");
  return felTotalt == 0 ? 0 : 1;
}
