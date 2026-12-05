// Skyddstest för Waveshare ESP32-S3-Touch-LCD-1.46: räknare för omstarter,
// säkert läge, vakthund, Wi-Fi och uppdatering via nätet med väg tillbaka
// (B18, granskningen del 5). Se README.md i den här mappen.
//
// Skärmen visar läget utan text, med en ring längs kanten:
//   grön        vanligt läge
//   gul         säkert läge
//   turkos      ny version som väntar på intyg. Ringen fylls under minuten
//   blå         uppdatering tas emot. Ringen fylls medan data kommer
//   röd         versionen ger upp och backar till den förra
// Pricken upptill blinkar en gång i sekunden så länge huvudslingan går. Dess
// färg är Wi-Fi: vit uppe, orange ansluter, grå av.
//
// Tangenter i seriell monitor (115200):
//   r   räknarna            n   nollställ räknarna     w   Wi-Fi och versionen
//   v   häng slingan (vakthunden ska starta om kortet efter 5 s)
//   k   krascha             o   starta om (anmäld, en vanlig omstart)
//   O   starta om utan anmälan (räknas som onormal)
//   h   den här texten
//
// Så ritas bilden, som i firmware/lo: bara de rader som ändrats ritas och
// skickas, hela rader, i band om högst 20 rader. Två buffertar turas om.

#include <Arduino.h>
#include <stdlib.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "skydd.h"
#include "skydd-kort.h"
#include "nat.h"
#include "ring.h"

#ifndef TRASIG_MED_FLIT
#define TRASIG_MED_FLIT 0   // 1: kraschar efter 20 s. 2: startar aldrig Wi-Fi (i nat.cpp)
#endif

namespace {

// Programmet har inga servon. Flaggan visar var de spärras: servona får bara
// röras när både den och skydd säger ja. I säkert läge säger skydd nej.
constexpr bool SERVON_I_PROGRAMMET = false;

constexpr int BREDD = ring::BREDD;
constexpr int BAND_HOJD = 20;
constexpr uint32_t BILD_MS = 50;         // ringen ritas om högst 20 gånger per sekund
constexpr uint32_t STATUS_MS = 10000;    // en rad i monitorn var tionde sekund
constexpr uint32_t TRASIG_EFTER_MS = 20000;

constexpr uint16_t GRON = ring::rgb(60, 200, 110);
constexpr uint16_t GUL = ring::rgb(245, 200, 40);
constexpr uint16_t TURKOS = ring::rgb(40, 200, 210);
constexpr uint16_t TURKOS_MATT = ring::rgb(10, 50, 55);
constexpr uint16_t BLA = ring::rgb(60, 140, 255);
constexpr uint16_t BLA_MATT = ring::rgb(15, 35, 70);
constexpr uint16_t ROD = ring::rgb(230, 60, 50);
constexpr uint16_t VIT = ring::rgb(230, 230, 230);
constexpr uint16_t ORANGE = ring::rgb(255, 140, 30);
constexpr uint16_t GRA = ring::rgb(70, 70, 70);

LagringNvs lagring;
VakthundTwdt vakthund;
skydd::Skydd skyddet(lagring, vakthund);

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;
bool skarm = false;
uint32_t forraBild = 0, forraStatus = 0, forraFramsteg = 0;

bool anmal() { return skyddet.anmalOmstart(); }
void angra() { skyddet.angraOmstart(); }

bool servonFarRora() { return SERVON_I_PROGRAMMET && skyddet.servonTillatna(); }

void hjalp() {
  Serial.println();
  Serial.println("Tangenter: r = räknarna, n = nollställ räknarna, w = Wi-Fi och versionen,");
  Serial.println("           v = häng slingan (vakthunden), k = krascha, o = starta om (anmäld),");
  Serial.println("           O = starta om utan anmälan (räknas som onormal), h = hjälp.");
  Serial.println();
}

void skrivRakning() {
  const skydd::Rakning &r = skyddet.rakning();
  Serial.printf("Den här starten: %s (ESP-IDF %d), %s. Raden före %u, nu %u, gräns %u.\n", skydd::namn(skyddet.orsak()),
                orsakKodNu(), skydd::namn(skyddet.lage()), static_cast<unsigned>(skyddet.radForeStart()),
                static_cast<unsigned>(skyddet.rad()), static_cast<unsigned>(skyddet.grans()));
  Serial.printf("Anmälan av omstart: %s vid start, %s nu.\n", skyddet.anmaldVidStart() ? "fanns" : "fanns inte",
                skyddet.anmald() ? "väntar" : "ingen");
  Serial.printf("Starter genom tiderna: %u, varav %u onormala.\n", static_cast<unsigned>(skyddet.starter()),
                static_cast<unsigned>(skyddet.onormala()));
  for (int i = 0; i < skydd::ANTAL_ORSAKER; ++i) {
    skydd::Orsak o = static_cast<skydd::Orsak>(i);
    Serial.printf("  %-32s %6u  %s\n", skydd::namn(o), static_cast<unsigned>(r.perOrsak[i]),
                  skydd::onormal(o) ? "onormal" : "vanlig");
  }
  Serial.printf("Minuten: %s. Lagringen: %d giltiga poster vid start, %u sparningar%s.\n",
                skyddet.minutenKlar() ? "klar" : "inte än", skyddet.lastaPoster(),
                static_cast<unsigned>(skyddet.lopnummer()), skyddet.lagringsfel() ? ", FEL vid sparning" : "");
  Serial.printf("Servon: %s.\n", servonFarRora() ? "får röras" : (SERVON_I_PROGRAMMET ? "spärrade" : "finns inte i programmet"));
}

// Ringen och pricken ur lägena.
ring::Bild bild(uint32_t nu, uint32_t klart, uint32_t totalt) {
  ring::Bild b;
  if (nat::uppdaterar()) {
    b.farg = BLA;
    b.matt = BLA_MATT;
    b.fylld = totalt > 0 ? static_cast<uint16_t>((static_cast<uint64_t>(klart) * ring::FULL) / totalt) : 0;
  } else if (nat::intygLage() == intyg::Lage::backar) {
    b.farg = ROD;
  } else if (skyddet.lage() == skydd::Lage::sakert) {
    b.farg = GUL;
  } else if (nat::intygLage() == intyg::Lage::vantar) {
    uint32_t t = nat::intygGatt(nu);
    b.farg = TURKOS;
    b.matt = TURKOS_MATT;
    b.fylld = t >= 60000 ? ring::FULL - 1 : static_cast<uint16_t>(t * ring::FULL / 60000);
  } else {
    b.farg = GRON;
  }
  if ((nu / 500) % 2 == 0) {
    nat::Wifi w = nat::wifi();
    b.prick = w == nat::Wifi::uppe ? VIT : (w == nat::Wifi::ansluter ? ORANGE : GRA);
  }
  return b;
}

void ritaOchSkicka() {
  if (!skarm) return;
  int y0 = 0, rader = 0;
  while (ring::nastaBand(BAND_HOJD, &y0, &rader)) {
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    ring::ritaRader(y0, rader, buf);
    LCD_addWindow(0, y0, BREDD - 1, y0 + rader - 1, buf);
  }
}

uint32_t senastKlart = 0, senastTotalt = 0;

// Anropas av nat medan en uppdatering tas emot. Huvudslingan står still under
// tiden, så vakthunden matas här.
void vidFramsteg(uint32_t klart, uint32_t totalt) {
  skyddet.mata();
  senastKlart = klart;
  senastTotalt = totalt;
  uint32_t nu = millis();
  if (nu - forraFramsteg < 250 && klart != totalt) return;
  forraFramsteg = nu;
  ring::satt(bild(nu, klart, totalt));
  ritaOchSkicka();
  skyddet.mata();
}

[[noreturn]] void hangMedFlit() {
  Serial.println("Hänger slingan med flit. Vakthunden ska starta om kortet om 5 s. Pricken slutar blinka.");
  Serial.flush();
  volatile uint32_t varv = 0;
  while (true) varv = varv + 1;   // matar inte vakthunden. volatile: slingan får inte tas bort
}

[[noreturn]] void kraschaMedFlit() {
  Serial.println("Kraschar med flit.");
  Serial.flush();
  abort();   // ger panik och omstart med orsaken PANIC
}

void lasTangenter() {
  while (Serial.available() > 0) {
    int c = Serial.read();
    switch (c) {
      case 'r': skrivRakning(); break;
      case 'w': nat::skrivLage(millis()); break;
      case 'n':
        skyddet.nollstall();
        Serial.println("Räknarna och raden är nollställda. Läget ändras vid nästa start: o startar om.");
        break;
      case 'o': {
        bool ok = skyddet.anmalOmstart();
        Serial.println(ok ? "Startar om, anmält. Det är en vanlig omstart och bryter raden."
                          : "Startar om. FEL: anmälan sparades inte, omstarten räknas som onormal.");
        Serial.flush();
        ESP.restart();
        break;
      }
      case 'O':
        Serial.println("Startar om utan anmälan, som en felväg i programmet. Räknas som onormal.");
        Serial.flush();
        ESP.restart();
        break;
      case 'v': hangMedFlit(); break;
      case 'k': kraschaMedFlit(); break;
      case 'h':
      case '?': hjalp(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  // Granskningen, Start utan ryck: vänta 1 sekund så att strömmen har
  // stabiliserats, läs sedan varför kortet startade.
  delay(1000);
  Serial.println();
  Serial.printf("Skyddstest, byggt %s %s.%s\n", __DATE__, __TIME__,
                TRASIG_MED_FLIT ? " TRASIG MED FLIT." : "");

  if (!lagring.borja()) Serial.println("FEL: NVS går inte att öppna. Räknarna sparas inte.");
  skydd::Lage lage = skyddet.start(orsakNu(), millis());   // startar också vakthunden
  Serial.printf("Start: %s (ESP-IDF %d). Raden: %u onormala i följd. %s.\n", skydd::namn(skyddet.orsak()), orsakKodNu(),
                static_cast<unsigned>(skyddet.rad()), skydd::namn(lage));
  if (skyddet.orsak() == skydd::Orsak::oanmald)
    Serial.println("Omstarten från programmet var inte anmäld och räknas som onormal.");
  if (lage == skydd::Lage::sakert)
    Serial.println("SÄKERT LÄGE: inga servon. Wi-Fi och uppdatering går. Ut: laddaren ur och i, en uppdatering, "
                   "eller n och sedan o.");
  if (skyddet.lagringsfel()) Serial.println("FEL: räknarna gick inte att spara.");

  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 (bit 3 och 4) är ingångar, övriga utgångar
  // som i Waveshares exempel. Där sitter rörelsesensorns INT2 och INT1, som
  // sensorn driver själv. Se firmware/sensor-test/README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(50);
  skyddet.mata();
  LCD_Init();
  skyddet.mata();

  for (auto &b : band)
    b = static_cast<uint16_t *>(
        heap_caps_malloc(BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  skarm = band[0] != nullptr && band[1] != nullptr;
  if (!skarm) Serial.println("FEL: kunde inte reservera grafikminne. Skärmen står svart, resten går.");

  nat::start(millis(), vidFramsteg, anmal, angra);

  ring::start();
  uint32_t nu = millis();
  ring::satt(bild(nu, 0, 0));
  ritaOchSkicka();
  forraBild = nu;
  forraStatus = nu;
  hjalp();
}

void loop() {
  uint32_t nu = millis();
  if (skyddet.tick(nu)) {
    Serial.println(skyddet.lage() == skydd::Lage::vanligt
                       ? "En minut utan omstart: raden är nollställd."
                       : "En minut i säkert läge. Raden står kvar tills en vanlig start.");
  }
  lasTangenter();
  nat::tick(nu);

#if TRASIG_MED_FLIT == 1
  if (nu > TRASIG_EFTER_MS) {
    Serial.println("TRASIG MED FLIT (1): kraschar efter 20 s, före intyget. Startprogrammet ska ta den förra versionen.");
    Serial.flush();
    abort();
  }
#else
  (void)TRASIG_EFTER_MS;
#endif

  if (nu - forraBild >= BILD_MS) {
    forraBild = nu;
    ring::satt(bild(nu, senastKlart, senastTotalt));
    ritaOchSkicka();
  }
  if (nu - forraStatus >= STATUS_MS) {
    forraStatus = nu;
    Serial.printf("%s | Wi-Fi %s | intyg: %s | rad %u\n", skydd::namn(skyddet.lage()), nat::namn(nat::wifi()),
                  intyg::namn(nat::intygLage()), static_cast<unsigned>(skyddet.rad()));
  }
  delay(5);
}
