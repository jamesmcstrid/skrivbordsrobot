// Lo: robotens firmware för Waveshare ESP32-S3-Touch-LCD-1.46.
//
// Den här versionen visar ansiktet styrt av beteendemodellen (förslag F3),
// i 30 bilder per sekund. Händelserna kommer från sinnen: pekytan och
// rörelsesensorn (QMI8658). Alla händelser kan också ges med tangenter i
// seriell monitor (115200), utan att röra kortet.
//
// Skyddet och nätet (B18, B33, flyttade från firmware/skydd-test 2026-12-05):
// räknare för omstarter, säkert läge efter tre onormala omstarter i rad,
// vakthund på huvudslingan, Wi-Fi och uppdatering via nätet med väg tillbaka.
// Wi-Fi-uppgifterna kommer ur hemligt.ini (gitignorerad). Utan den står
// Wi-Fi av. Statusringen och en kort text ovanpå ansiktet visar säkert läge
// och uppdateringar (status.h).
//
// Huvudet (B10, B14, B15, servo och rorelse flyttade från firmware/rorelse-test
// 2026-12-05): modulen huvud låter beteendet styra servona på GPIO12 (vrid)
// och GPIO13 (lut). Blicken leder och huvudet följer, varje uttryck har en
// hållning, och huvudet på sned görs på skärmen. Servona släpps när huvudet
// står still. De startas först när skyddet tillåter dem och sensorn har lärt
// sig upprätt läge, och i säkert läge rörs servostiften inte alls. När Lo
// ligger tas pulsen bort direkt. Ordningen per bild står vid huvud::bild i
// loop(). Inte provat på kortet.
//
// Släckt läge (B39, modulen slackt): tre snabba tryck på skärmen släcker Lo.
// Skärmen blir svart och servona får ingen puls. Tre snabba tryck till tänder
// Lo igen. Wi-Fi, uppdatering via nätet, skyddet, rörelsesensorn och beteendet
// går som vanligt medan Lo är släckt. Efter en omstart är Lo alltid tänd.
// Inte provat på kortet.
//
// Det som händer utan att någon rör vid Lo (B40, B41, modulen liv):
// - Bud utifrån, över Wi-Fi: korta UDP-datagram på port 4210 blir händelser
//   i beteendet (någon väntar på dig, klart, gick bra, gick fel) eller
//   släcker och tänder Lo. verktyg/bud.py skickar dem. Uttaget i bud-kort.
// - Dygnet: klockan hämtas från nätet (dygn-kort). På natten somnar Lo om
//   fortare, och på dagen vaknar en sovande Lo till en stund då och då och
//   ser sig om.
// - Minnet: tryggheten växer av klappar och sjunker av skakningar, och sparas
//   på kortet (minne-kort). Den ändrar hur Lo svarar.
// Inte provat på kortet.
//
// Tangenter i monitorn:
//   1   klapp           4   lyft, eller ställ ner      f   lämna ifred: tiden går 30 gånger fortare
//   2   petning         5   skakning                   o   börja om
//   3   knuff           6   välter, eller res upp      l   loggen över sensorn av och på
//   u   spara läget nu som upprätt                     h   visa den här texten
//   r   räknarna för omstarter                         w   Wi-Fi och versionen
//   n   nollställ räknarna                             s   starta om (anmäld, en vanlig omstart)
//   S   starta om utan anmälan (räknas som onormal)
//   p   huvudet: servonas läge, vinkel och puls
//   t   släck eller tänd, som ett trippeltryck på skärmen
//   7   bud: någon väntar på dig    8   bud: du har svarat     9   bud: klart
//   0   bud: gick bra               i   bud: gick fel
//   a   vakna till, som dygnet väcker Lo       d   låtsas att det är natt, av och på
//   m   klockan, minnet och buden              +   tryggheten upp 0,25    -   ner 0,25
//   V   häng slingan (vakthunden ska starta om kortet efter 5 s)
//   K   krascha med flit
//
// Rör vid skärmen: ett kort tryck är en petning, ett drag över skärmen är en
// klapp, och tre snabba tryck släcker eller tänder Lo. Blicken följer fingret.
// Lyft, skaka, knacka i bordet eller lägg kortet på sidan, så kommer lyft,
// skaka, knuff och vält från sensorn.
//
// En rad per sekund i monitorn: uttrycket och dess styrka, de fem värdena,
// tiden utan händelse och hur många bilder som hanns med.
//
// Sensorn läses cirka 100 gånger per sekund, också mellan banden när bilden
// ritas, så att en kort stöt inte hamnar mellan två läsningar. Händelserna
// når beteendet en gång per bild, före ritningen. Se README.md, Takten.
//
// Så ritas bilden, som i firmware/ansikte-test: bara de rader som ändrats
// ritas och skickas, i band om högst 20 rader. Två buffertar turas om, så att
// en buffert aldrig skrivs över medan den skickas.

#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <esp_heap_caps.h>
#include "waveshare/I2C_Driver.h"
#include "waveshare/TCA9554PWR.h"
#include "waveshare/Display_SPD2010.h"
#include "waveshare/Touch_SPD2010.h"
#include "ansikte.h"
#include "beteende.h"
#include "bud.h"
#include "bud-kort.h"
#include "dygn-kort.h"
#include "huvud.h"
#include "koppling.h"
#include "lim-ledc.h"
#include "liv.h"
#include "minne-kort.h"
#include "nat.h"
#include "rorelse.h"
#include "rorelsesensor.h"
#include "servo.h"
#include "skydd.h"
#include "skydd-kort.h"
#include "slackt.h"
#include "status.h"
#include "uppfattning.h"

#ifndef TRASIG_MED_FLIT
#define TRASIG_MED_FLIT 0   // miljöerna ota-trasig-*: 1 kraschar efter 20 s, 2 startar aldrig Wi-Fi (i nat.cpp)
#endif

namespace {

constexpr int BREDD = ansikte::BREDD;
constexpr int HOJD = ansikte::HOJD;
constexpr int BAND_HOJD = 20;
constexpr uint32_t PERIOD_US = 1000000u / 30u;   // 30 bilder per sekund
constexpr uint32_t PEK_MELLANRUM_US = 30000;   // pekytan läses en gång per bild
constexpr uint32_t LOGG_US = 100000;           // loggen över sensorn: tio rader per sekund
constexpr uint8_t LJUS = 70;                   // bakgrundsljuset i procent när Lo är tänd

uint16_t *band[2] = {nullptr, nullptr};   // DMA-buffertar som turas om
int nastaBuffert = 0;

float tid = 0.0f;             // ansiktets klocka i sekunder, 0 till 1024 (ansikte::framat)
uint32_t forraBild = 0, nastaBild = 0, forraPek = 0, sekundStart = 0, forraLogg = 0;
uint32_t bilder = 0, maxArbete = 0;   // under den pågående sekunden
bool loggPa = false;                  // tangenten l
bool skarm = false;                   // grafikminnet finns: annars står skärmen svart och resten går

// Skyddet: räknare, säkert läge och vakthund. Lagringen och vakthunden på kortet.
LagringNvs lagring;
VakthundTwdt vakthund;
skydd::Skydd skyddet(lagring, vakthund);
uint32_t senastKlart = 0, senastTotalt = 0, forraFramsteg = 0;   // uppdateringen via nätet, millisekunder

// Minnets plats på kortet (B41). Går NVS inte att öppna minns Lo bara tills strömmen bryts.
MinneNvs minneslagring;
constexpr int BUD_PER_BILD = 4;   // så många datagram tas emot per bild som mest
// Falskt i säkert läge: då öppnas inget uttag för bud, klockan hämtas inte och
// minnet varken läses eller sparas. Inget av det som är nytt i B40 och B41, och
// ingen sparad post, ska kunna hindra en uppdatering via nätet.
bool livUtifran = true;

// Säkert läge och släckt läge: servona får bara få puls när den här svarar ja.
// I säkert läge svarar den nej under hela starten (granskningen del 5: servon
// aldrig på). Den går till huvud::bild varje bild. Svarar den nej startas
// servona aldrig (lim::start anropas inte och servostiften rörs inte), och
// svarar den nej efter start tas pulsen bort direkt. När Lo tänds igen tar
// huvud tillbaka pulsen där huvudet stod.
bool servonFarRora() { return skyddet.servonTillatna() && !slackt::ar(); }

// Släckt läge (B39): bakgrundsljuset av eller på. Servona följer med genom
// servonFarRora(). Bilden ritas och skickas som vanligt medan Lo är släckt,
// så att skärmen visar rätt ansikte direkt när ljuset kommer tillbaka.
// Lo har inga läten än. När de kommer ska de vara tysta medan slackt::ar().
void verkstallSlackt(const char *varifran) {
  bool s = slackt::ar();
  Set_Backlight(s ? 0 : LJUS);
  Serial.printf("%s (%s). %s\n", s ? "Släckt" : "Tänd", varifran,
                s ? "Skärmen är svart och servona utan puls. Wi-Fi och uppdatering går. Tre snabba tryck eller t tänder."
                  : "Skärmen lyser och servona får röra sig igen.");
}

// Anmälan av avsiktliga omstarter (B33). nat anropar dem själv. Minnet
// sparas först, så att det sista inte går förlorat i omstarten.
bool anmal() {
  liv::spara(millis());
  return skyddet.anmalOmstart();
}
void angra() { skyddet.angraOmstart(); }

// B15: knuff och lyft läses bara när servona står still. Sant medan någon axel
// rör sig. sinnen väntar dessutom 0,3 s efter att servona stannat
// (sinnen::Installningar::servoEfter). Flaggan används bara här.
bool servonRor() { return huvud::ror(); }

// Läser rörelsesensorn om det är dags. Anropas ofta: varje varv i loop(),
// efter pekytan och mellan banden. En läsning tar drygt en millisekund.
void lasSensorOmDags() {
  uint32_t nu = micros();
  if (!uppfattning::dags(nu)) return;
  int16_t ra[6];
  if (rorelsesensor::lasRa(ra)) {
    // Ser ett värde halvläst ut läses sensorn en gång till (sensorlasning.h).
    int16_t igen[6];
    bool omlast = uppfattning::behoverOmlasning(ra) && rorelsesensor::lasRa(igen);
    uppfattning::sensor(ra, omlast ? igen : nullptr, nu, servonRor());
  } else if (uppfattning::sensorFel()) {
    Serial.println("Rörelsesensorn svarar inte längre och läses inte mer. Lo känner bara pekytan.");
  }
}

void hjalp() {
  Serial.println();
  Serial.println("Tangenter: 1 = klapp, 2 = petning, 3 = knuff, 4 = lyft eller ställ ner,");
  Serial.println("           5 = skakning, 6 = välter eller res upp,");
  Serial.println("           f = lämna ifred (tiden går 30 gånger fortare tills Lo sover),");
  Serial.println("           o = börja om, l = loggen över sensorn av och på,");
  Serial.println("           u = spara läget nu som upprätt, h = hjälp.");
  Serial.println("Skyddet:   r = räknarna, w = Wi-Fi och versionen, n = nollställ räknarna,");
  Serial.println("           s = starta om (anmäld), S = starta om utan anmälan (onormal),");
  Serial.println("           V = häng slingan (vakthunden), K = krascha.");
  Serial.println("Huvudet:   p = servonas läge, vinkel och puls.");
  Serial.println("Släckt:    t = släck eller tänd.");
  Serial.println("Bud:       7 = någon väntar på dig, 8 = du har svarat, 9 = klart,");
  Serial.println("           0 = gick bra, i = gick fel. Samma som verktyg/bud.py över Wi-Fi.");
  Serial.println("Livet:     a = vakna till som dygnet väcker Lo, d = låtsas natt av och på,");
  Serial.println("           m = klockan, minnet och buden, + och - = tryggheten upp och ner.");
  Serial.println("Skärmen: ett kort tryck är en petning, ett drag är en klapp,");
  Serial.println("         tre snabba tryck släcker eller tänder Lo.");
  Serial.println(uppfattning::sensorFinns() ? "Sensorn: lyft, skaka, knacka i bordet eller lägg kortet på sidan."
                                            : "Ingen rörelsesensor: knuff, lyft, skakning och vält bara med tangenter.");
  Serial.println();
}

// Ett tal med två decimaler och decimalkomma, alltid 5 tecken: " 0,42" eller "-0,05".
void skrivTal(float v) {
  char text[16];
  snprintf(text, sizeof(text), "%5.2f", (double)v);
  for (char *p = text; *p != 0; ++p)
    if (*p == '.') *p = ',';
  Serial.print(text);
}

// Skriver namnet och fyller ut till bredd tecken. å, ä och ö är två byte var.
void skrivNamn(const char *namn, int bredd) {
  int tecken = 0;
  for (const char *p = namn; *p != 0; ++p)
    if ((static_cast<uint8_t>(*p) & 0xC0) != 0x80) ++tecken;
  Serial.print(namn);
  for (int i = tecken; i < bredd; ++i) Serial.print(' ');
}

void skrivRad(uint32_t nu) {
  const beteende::Tillstand &s = beteende::tillstand();
  beteende::Uttryck u = koppling::uttryck();
  char text[24];
  if (ansikte::hoppar(tid)) {
    skrivNamn("Förvånad", 9);
    Serial.print(" hopp");
  } else {
    skrivNamn(beteende::visatNamn(u), 9);
    if (u == beteende::VAKEN || u == beteende::SOVER || s.valt) {
      Serial.print("     ");
    } else {
      snprintf(text, sizeof(text), " %3d%%", (int)(koppling::styrka() * 100.0f + 0.5f));
      Serial.print(text);
    }
  }
  Serial.print(" | pigg ");
  skrivTal((float)s.pigg);
  Serial.print("  humör ");
  skrivTal((float)s.humor);
  Serial.print("  oro ");
  skrivTal((float)s.oro);
  Serial.print("  nyfiken ");
  skrivTal((float)s.nyfiken);
  Serial.print("  tålamod ");
  skrivTal((float)s.talamod);
  uint32_t sek = (uint32_t)s.tid;
  if (sek < 60) snprintf(text, sizeof(text), "%u s", (unsigned)sek);
  else snprintf(text, sizeof(text), "%u min %u s", (unsigned)(sek / 60), (unsigned)(sek % 60));
  Serial.printf(" | ostörd %s", text);
  uint32_t tidUs = nu - sekundStart;
  uint32_t takt10 = tidUs > 0 ? (uint32_t)((uint64_t)bilder * 10000000ull / tidUs) : 0;
  uint32_t arbete10 = (maxArbete + 50) / 100;
  Serial.printf(" | %u,%u bilder/s, arbete max %u,%u ms", (unsigned)(takt10 / 10), (unsigned)(takt10 % 10),
                (unsigned)(arbete10 / 10), (unsigned)(arbete10 % 10));
  if (koppling::fort()) Serial.print(" | lämnas ifred");
  if (s.vantar) Serial.print(" | någon väntar");
  if (s.natt >= 0.5f) Serial.print(" | natt");
  if (slackt::ar()) Serial.print(slackt::avBud() ? " | släckt av bud" : " | släckt");
  Serial.println();
}

// Räknarna för omstarter och läget, som i firmware/skydd-test.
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
  Serial.printf("Servon: %s av skyddet, %s. Statusringen: %s. Lo är %s.\n",
                skyddet.servonTillatna() ? "tillåtna" : "spärrade", huvud::namn(huvud::lage()),
                status::namn(status::ring()), slackt::ar() ? "släckt" : "tänd");
}

// Huvudet just nu: servonas läge, vinkel, mål och puls, och det som görs på skärmen.
void skrivHuvud() {
  Serial.printf("Huvudet: servona %s, rör sig %s.\n", huvud::namn(huvud::lage()), huvud::ror() ? "ja" : "nej");
  for (int i = 0; i < servo::ANTAL_AXLAR; ++i) {
    servo::Lage l = servo::lage(i);
    Serial.printf("  %-4s ", servo::axelnamn(i));
    skrivTal(l.vinkel);
    Serial.print(" grader, mål ");
    skrivTal(l.mal);
    if (l.puls) Serial.printf(", puls %d steg (%u us).\n", l.steg, static_cast<unsigned>(l.us + 0.5f));
    else Serial.println(", ingen puls.");
  }
  const rorelse::Ut &u = rorelse::ut();
  Serial.print("  På skärmen: sned ");
  skrivTal(ansikte::lutningNu());
  Serial.print(" grader, blicken flyttad ");
  skrivTal(u.flyttX);
  Serial.print(" och ");
  skrivTal(u.flyttY);
  Serial.println(" bildpunkter för huvudets skull.");
}

// Skriver när servona startar, stoppas eller spärras.
void skrivHuvudetsLage() {
  static huvud::Lage forra = huvud::Lage::vantar;
  huvud::Lage l = huvud::lage();
  if (l == forra) return;
  switch (l) {
    case huvud::Lage::vantar: break;
    case huvud::Lage::sparrat:
      Serial.println(skyddet.servonTillatna() ? "Lo är släckt: servona får ingen puls."
                                              : "Servona är spärrade av skyddet. Servostiften rörs inte.");
      break;
    case huvud::Lage::gar:   // från vantar har starten redan skrivits i loop()
      if (forra == huvud::Lage::stoppat) Serial.println("Lo står: servona får röra sig igen.");
      if (forra == huvud::Lage::sparrat) Serial.println("Servona är tillåtna igen.");
      break;
    case huvud::Lage::stoppat: Serial.println("Lo ligger: servona har stannat, ingen puls."); break;
  }
  forra = l;
}

// Statusringen ur skyddet och nätet. Fyllnaden när en version väntar på
// intyg går i steg om 4/1024, så att bara en kort båge ritas om åt gången.
void sattStatus(uint32_t nuMs) {
  status::Lage l;
  l.sakert = skyddet.lage() == skydd::Lage::sakert;
  l.vantar = nat::intygLage() == intyg::Lage::vantar;
  l.backar = nat::intygLage() == intyg::Lage::backar;
  l.tarEmot = nat::uppdaterar();
  status::Ring r = status::valj(l);
  uint16_t fylld = status::FULL;
  if (r == status::TAR_EMOT) {
    fylld = status::andel(senastKlart, senastTotalt);
  } else if (r == status::VANTAR) {
    uint32_t t = nat::intygGatt(nuMs);
    fylld = t >= 60000 ? status::FULL - 4 : static_cast<uint16_t>((t * status::FULL / 60000) & ~3u);
  }
  status::satt(r, fylld);
}

// Skriver varje händelse och varifrån den kom: sinnen, utifrån (ett bud),
// dygnet eller en tangent. Minnet får bara det som kom från sinnen (liv.h).
void vidHandelse(beteende::Handelse h, const beteende::Svar &svar) {
  huvud::reaktion(svar.reaktion);   // huvudet får reaktionen i nästa bild
  bool sinnen = uppfattning::franSinnen();
  liv::vidHandelse(h, sinnen);
  const char *varifran = sinnen ? "sinnen" : liv::kalla() != nullptr ? liv::kalla() : "tangent";
  Serial.printf("%s (%s). %s\n", beteende::namn(h), varifran, svar.text);
}

// Klockan, minnet och buden, för tangenten m.
void skrivLiv() {
  char text[32];
  dygnkort::text(text, sizeof(text));
  const dygn::Rytm &r = liv::rytmen();
  Serial.printf("Klockan: %s%s. Natt ", text, liv::latsasNatt() ? " (låtsas att det är natt)" : "");
  skrivTal(r.natt());
  if (!r.klockanGar()) Serial.println(". Utan klocka vaknar Lo inte till av sig själv.");
  else if (r.kvar() >= 0.0f) Serial.printf(". Lo vaknar till om %u min %u s.\n", static_cast<unsigned>(r.kvar()) / 60u, static_cast<unsigned>(r.kvar()) % 60u);
  else Serial.println(beteende::tillstand().sover ? ". Det är natt: Lo sover tills något händer." : ". Lo är vaken.");
  if (!livUtifran) Serial.println("Säkert läge: buden, klockan och minnet står av. Talen nedan gäller bara den här starten.");
  const minne::Minne &m = liv::minnet();
  Serial.print("Minnet: trygghet ");
  skrivTal(m.trygghet());
  Serial.printf(" (-1 skygg, 1 trygg), %u klappar, %u dagar. %s. %u sparningar sedan start%s.\n",
                static_cast<unsigned>(m.klappar()), static_cast<unsigned>(m.dagar()),
                m.fannsPost() ? "Fanns sparat vid start" : "Inget sparat vid start", static_cast<unsigned>(m.skrivningar()),
                m.lagringsfel() ? ", FEL vid senaste sparningen" : "");
  const bud::Mottagare &b = liv::mottagaren();
  Serial.printf("Buden: %s UDP-port %u. %u godkända, %u dubbletter, %u ogiltiga, %u stoppade av spärren.%s\n",
                budkort::lyssnar() ? "lyssnar på" : "lyssnar inte, Wi-Fi är inte uppe:", static_cast<unsigned>(bud::PORT),
                static_cast<unsigned>(b.godkanda()), static_cast<unsigned>(b.dubbletter()),
                static_cast<unsigned>(b.ogiltiga()), static_cast<unsigned>(b.sparrade()),
                beteende::tillstand().vantar ? " Någon väntar på dig." : "");
  if (liv::scen() != liv::Scen::ingen) Serial.printf("Scenen just nu: %s.\n", liv::namn(liv::scen()));
}

// Tryggheten ändras från monitorn, för att pröva.
void andraTrygghet(float d) {
  liv::andraTrygghet(d);
  Serial.print("Tryggheten är nu ");
  skrivTal(liv::minnet().trygghet());
  Serial.println(". Den sparas på kortet som vanligt.");
}

// Med loggen på: sensorns värden tio gånger per sekund, och varför en stöt
// eller beröring blev en händelse eller inte.
void skrivLogg(uint32_t nu) {
  char rad[320];   // en loggrad är cirka 210 tecken
  sinnen::Skur skur;
  if (uppfattning::senasteSkur(&skur) && loggPa) {
    uppfattning::skurrad(rad, sizeof(rad), skur);
    Serial.println(rad);
  }
  sinnen::Beroring beroring;
  if (uppfattning::senasteBeroring(&beroring) && loggPa) {
    uppfattning::beroringsrad(rad, sizeof(rad), beroring);
    Serial.println(rad);
  }
  if (loggPa && nu - forraLogg >= LOGG_US) {
    forraLogg = nu;
    uppfattning::loggrad(rad, sizeof(rad));
    Serial.println(rad);
  }
}

[[noreturn]] void hangMedFlit() {
  Serial.println("Hänger slingan med flit. Vakthunden ska starta om kortet om 5 s. Ansiktet står still.");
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
    const beteende::Tillstand &s = beteende::tillstand();
    switch (c) {
      case '1': koppling::handelse(beteende::KLAPP, tid); break;
      case '2': koppling::handelse(beteende::PETA, tid); break;
      case '3': koppling::handelse(beteende::KNUFF, tid); break;
      case '4': koppling::handelse(s.lyft ? beteende::NER : beteende::LYFT, tid); break;
      case '5': koppling::handelse(beteende::SKAKA, tid); break;
      case '6': koppling::handelse(s.valt ? beteende::UPP : beteende::VALT, tid); break;
      case 'f':
        koppling::sattFort(!koppling::fort());
        Serial.println(koppling::fort() ? "Lämnas ifred: tiden går 30 gånger fortare tills Lo sover."
                                        : "Tiden går som vanligt igen.");
        break;
      case 'o':
        koppling::borjaOm();
        Serial.println("Börjar om.");
        break;
      case 'l':
        loggPa = !loggPa;
        Serial.println(loggPa ? "Loggen över sensorn är på." : "Loggen över sensorn är av.");
        break;
      case 'u':
        uppfattning::sattUpprattNu();
        Serial.println("Läget just nu är sparat som upprätt.");
        break;
      case 'h': hjalp(); break;
      case 'r': skrivRakning(); break;
      case 'p': skrivHuvud(); break;
      case 't':
        slackt::satt(!slackt::ar());
        verkstallSlackt("tangent");
        break;
      // Buden utan nät: samma händelser som verktyg/bud.py ger.
      case '7': koppling::handelse(beteende::FRAGA, tid); break;
      case '8': koppling::handelse(beteende::SVAR, tid); break;
      case '9': koppling::handelse(beteende::KLART, tid); break;
      case '0': koppling::handelse(beteende::BRA, tid); break;
      case 'i': koppling::handelse(beteende::ILLA, tid); break;
      case 'a': liv::vackNu(tid); break;
      case 'd':
        liv::lataNatt(!liv::latsasNatt());
        Serial.println(liv::latsasNatt() ? "Låtsas att det är mitt i natten: Lo somnar om fortare och vaknar inte till av sig själv."
                                         : "Klockan gäller igen.");
        break;
      case 'm': skrivLiv(); break;
      case '+': andraTrygghet(0.25f); break;
      case '-': andraTrygghet(-0.25f); break;
      case 'w': nat::skrivLage(millis()); break;
      case 'n':
        skyddet.nollstall();
        Serial.println("Räknarna och raden är nollställda. Läget ändras vid nästa start: s startar om.");
        break;
      case 's': {
        bool ok = anmal();   // sparar också minnet
        Serial.println(ok ? "Startar om, anmält. Det är en vanlig omstart och bryter raden."
                          : "Startar om. FEL: anmälan sparades inte, omstarten räknas som onormal.");
        Serial.flush();
        ESP.restart();
        break;
      }
      case 'S':
        Serial.println("Startar om utan anmälan, som en felväg i programmet. Räknas som onormal.");
        Serial.flush();
        ESP.restart();
        break;
      case 'V': hangMedFlit(); break;
      case 'K': kraschaMedFlit(); break;
      default: break;   // Enter och annat hoppas över
    }
  }
}

// Ritar och skickar alla ändrade rader: ansiktets och statusens, i band om
// högst BAND_HOJD. Varje rad ritas en gång: ansiktet, ringen och texten.
void ritaOchSkicka() {
  status::samla();
  if (!skarm) return;   // inget grafikminne: rita inget
  int y0 = 0, rader = 0;
  while (status::nastaBand(BAND_HOJD, &y0, &rader)) {
    uint16_t *buf = band[nastaBuffert];
    nastaBuffert ^= 1;
    status::ritaRader(y0, rader, buf);
    LCD_addWindow(0, y0, BREDD - 1, y0 + rader - 1, buf);
    lasSensorOmDags();   // mellan banden, så att en hel omritning inte tappar en stöt
  }
}

// Anropas av nat medan en uppdatering tas emot. Huvudslingan står still
// under tiden, upp till en halv minut, så vakthunden matas här. Ansiktet
// står still. Bara ringen fylls, högst fyra gånger per sekund.
void vidFramsteg(uint32_t klart, uint32_t totalt) {
  skyddet.mata();
  senastKlart = klart;
  senastTotalt = totalt;
  uint32_t nu = millis();
  if (nu - forraFramsteg < 250 && klart != totalt) return;
  forraFramsteg = nu;
  sattStatus(nu);
  ritaOchSkicka();
  skyddet.mata();
}

}  // namespace

void setup() {
  Serial.setTxBufferSize(4096);   // som sensortestet: loggen ska inte få slingan att vänta på datorn
  Serial.begin(115200);
  // Granskningen, Start utan ryck: vänta 1 sekund så att strömmen har
  // stabiliserats, läs sedan varför kortet startade och bestäm läget.
  delay(1000);
  Serial.println();
  Serial.printf("Lo startar, byggd %s %s.%s\n", __DATE__, __TIME__, TRASIG_MED_FLIT ? " TRASIG MED FLIT." : "");

  if (!lagring.borja()) Serial.println("FEL: NVS går inte att öppna. Räknarna sparas inte.");
  skydd::Lage lage = skyddet.start(orsakNu(), millis());   // startar också vakthunden, 5 s
  Serial.printf("Start: %s (ESP-IDF %d). Raden: %u onormala i följd. %s.\n", skydd::namn(skyddet.orsak()), orsakKodNu(),
                static_cast<unsigned>(skyddet.rad()), skydd::namn(lage));
  if (skyddet.orsak() == skydd::Orsak::oanmald)
    Serial.println("Omstarten från programmet var inte anmäld och räknas som onormal.");
  if (lage == skydd::Lage::sakert)
    Serial.println("SÄKERT LÄGE: inga servon. Wi-Fi och uppdatering går. Ut: laddaren ur och i, en uppdatering, "
                   "eller n och sedan s.");
  if (skyddet.lagringsfel()) Serial.println("FEL: räknarna gick inte att spara.");

  Serial.println("Skärm, bakgrundsljus, pekyta och rörelsesensor...");
  I2C_Init();
  // I/O-expandern: EXIO4 och EXIO5 (bit 3 och 4) är ingångar, övriga utgångar
  // som i Waveshares exempel. Där sitter rörelsesensorns INT2 och INT1, som
  // sensorn driver själv. Som utgångar skulle expandern driva mot sensorn.
  // Se firmware/sensor-test/README.md, Avbrottsstiften.
  TCA9554PWR_Init(0x18);
  Backlight_Init();
  Set_Backlight(LJUS);
  skyddet.mata();
  LCD_Init();
  skyddet.mata();

  for (auto &b : band)
    b = static_cast<uint16_t *>(heap_caps_malloc(
        BREDD * BAND_HOJD * sizeof(uint16_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  skarm = band[0] != nullptr && band[1] != nullptr;
  // Utan grafikminne går resten ändå, så att en rättning kan komma via nätet.
  if (!skarm) Serial.println("FEL: Kunde inte reservera grafikminne. Skärmen står svart, resten går.");

  // Hittas inte sensorn säger rorelsesensor::start det en gång, och Lo
  // fungerar som förut med bara pekytan.
  bool sensorOk = rorelsesensor::start();
  skyddet.mata();

  nat::start(millis(), vidFramsteg, anmal, angra);   // Wi-Fi bara om hemligt.ini fanns vid bygget

  uint32_t fro = micros() * 2654435761u + 1u;
  ansikte::start(fro);
  huvud::start();   // servona startar senare, när huvud::bild säger till. Stiften rörs inte här
  koppling::start(fro ^ 0x5A5A5A5Au);
  koppling::vidHandelse(vidHandelse);
  uppfattning::start(micros(), sensorOk);
  slackt::start();   // Lo är alltid tänd efter en start (B39)

  // Livet (B40, B41): buden, dygnet och minnet. Klockan och uttaget för bud
  // startas i loop(), när Wi-Fi är uppe.
  livUtifran = skyddet.lage() != skydd::Lage::sakert;
  bool minneOk = livUtifran && minneslagring.borja();
  if (livUtifran && !minneOk) Serial.println("FEL: NVS går inte att öppna för minnet. Lo minns bara tills strömmen bryts.");
  bool fanns = liv::start(minneOk ? &minneslagring : nullptr, fro ^ 0xC3A5C85Cu, millis());
  if (livUtifran) {
    Serial.print(fanns ? "Minnet är läst: trygghet " : "Inget minne sparat än: trygghet ");
    skrivTal(liv::minnet().trygghet());
    Serial.printf(", %u klappar, %u dagar.\n", static_cast<unsigned>(liv::minnet().klappar()),
                  static_cast<unsigned>(liv::minnet().dagar()));
  } else {
    Serial.println("Säkert läge: buden, klockan och minnet står av. Det sparade minnet är orört.");
  }

  hjalp();
  if (sensorOk) Serial.println("Låt kortet stå upprätt och still i två sekunder, så lär sig sensorn nollpunkt och upprätt läge.");
  Serial.println("En rad per sekund: uttryck och styrka | de fem värdena | tid utan händelse | bildtakt.");
  Serial.println();

  ansikte::allaRader();   // första bilden ritar hela skärmen
  status::start();
  sattStatus(millis());
  uint32_t nu = micros();
  forraBild = nu;
  nastaBild = nu;
  forraPek = nu;
  sekundStart = nu;
  forraLogg = nu;
}

void loop() {
  lasTangenter();
  lasSensorOmDags();

  uint32_t t0 = micros();
  int32_t kvar = static_cast<int32_t>(nastaBild - t0);
  if (kvar > 0) {   // vänta in nästa bild
    if (kvar > 2000) delay(1);
    return;
  }
  nastaBild += PERIOD_US;
  if (static_cast<int32_t>(t0 - nastaBild) > 0) nastaBild = t0 + PERIOD_US;   // efter: börja om takten härifrån

  // Skyddet och nätet, en gång per bild. tick matar vakthunden. nat::tick kan
  // ta emot en hel uppdatering och står då still upp till en halv minut.
  uint32_t nuMs = millis();
  if (skyddet.tick(nuMs))
    Serial.println(skyddet.lage() == skydd::Lage::vanligt ? "En minut utan omstart: raden är nollställd."
                                                           : "En minut i säkert läge. Raden står kvar tills en vanlig start.");
  nat::tick(nuMs);
#if TRASIG_MED_FLIT == 1
  if (nuMs > 20000) {
    Serial.println("TRASIG MED FLIT (1): kraschar efter 20 s, före intyget. Startprogrammet ska ta den förra versionen.");
    Serial.flush();
    abort();
  }
#endif

  float dt = static_cast<float>(t0 - forraBild) * 0.000001f;
  forraBild = t0;
  if (dt > 0.2f) dt = 0.2f;
  tid = ansikte::framat(tid, dt);   // går ett varv var 1024:e sekund, se ansikte.h

  // Pekytan läses högst var 30:e millisekund. sinnen räknar petning och klapp
  // och när fingret är släppt (B18).
  if (t0 - forraPek >= PEK_MELLANRUM_US) {
    forraPek = t0;
    uint16_t x = 0, y = 0;
    uint8_t antal = 0;
    bool tryck = Touch_Get_xy(&x, &y, nullptr, &antal, 1) && antal > 0;
    // Tre snabba tryck släcker eller tänder Lo (B39). De räknas på pekytans
    // råa prov, före sinnen. Släckt känner Lo inte fingret: sinnen får
    // "inget finger", så att trycken som tänder Lo inte blir petningar.
    if (slackt::pek(tryck, static_cast<float>(x), static_cast<float>(y), millis())) verkstallSlackt("trippeltryck");
    uppfattning::pek(tryck && !slackt::ar(), static_cast<float>(x), static_cast<float>(y), micros());
    lasSensorOmDags();
  }

  uppfattning::bild(tid);   // händelserna till beteendet och fingret till blicken, före ritningen

  // Livet (B40, B41), efter sinnena och före huvudet och ansiktet. Buden tas
  // emot här, högst BUD_PER_BILD datagram per bild, så att många datagram
  // inte kan hålla slingan. Klockan hämtas från nätet första gången Wi-Fi är uppe.
  bool uppe = livUtifran && nat::wifi() == nat::Wifi::uppe;   // i säkert läge öppnas inget
  if (dygnkort::tick(uppe)) Serial.println("Wi-Fi är uppe: klockan hämtas från nätet.");
  for (int i = 0; i < BUD_PER_BILD; ++i) {
    uint8_t datagram[bud::LANGST + 8];   // större än ett bud: ett för långt datagram ser aldrig ut som ett bud
    int langd = budkort::las(uppe, datagram, sizeof(datagram));
    if (langd <= 0) break;
    liv::Kom kom = liv::datagram(datagram, langd, nuMs, tid);   // händelserna skrivs av vidHandelse
    if (kom.slacktBytt) verkstallSlackt("bud");
    else if (kom.sort == bud::Sort::slack) Serial.println("Bud: släck. Lo var redan släckt.");
    else if (kom.sort == bud::Sort::tand)
      Serial.println(slackt::ar() ? "Bud: tänd. Lo är släckt av dig och tänds bara av dig: tre snabba tryck eller t."
                                  : "Bud: tänd. Lo var redan tänd.");
  }
  if (budkort::oppnadesNu()) Serial.printf("Lyssnar efter bud på UDP-port %u.\n", static_cast<unsigned>(bud::PORT));
  if (budkort::misslyckades()) Serial.println("FEL: uttaget för bud gick inte att öppna. Nytt försök om en halv minut.");
  liv::Klocka klocka;
  static bool klockanStalld = false;
  if (dygnkort::nu(&klocka.sekunder, &klocka.dag) && !klockanStalld) {
    klockanStalld = true;
    char text[32];
    dygnkort::text(text, sizeof(text));
    Serial.printf("Klockan är ställd: %s.\n", text);
  }
  liv::Ut livet = liv::bild(tid, dt, klocka, nuMs);
  if (livet.sparade) Serial.println("Minnet är sparat på kortet.");
  static bool minnesfel = false;
  if (liv::minnet().lagringsfel() != minnesfel) {
    minnesfel = !minnesfel;
    if (minnesfel) Serial.println("FEL: minnet gick inte att spara. Nytt försök om tio minuter.");
  }

  // Huvudet, före koppling::bild: rorelse och servo räknar med blicken,
  // uttrycket och reaktionen, och ansiktet får lutningen och förskjutningen
  // före sitt steg. Uttrycket och blicken är därför en bild gamla. Pulsen
  // skickas direkt, före ritningen. Servona startas när huvud säger till.
  huvud::Ut huvudet = huvud::bild(tid, dt, servonFarRora());
  if (huvudet.kopplaIn) {
    bool ok = lim::start();
    Serial.println(ok ? "Servona startar: vridningen i mittläget, lutningen i viloläget. Ingen puls förrän huvudet ska röra sig."
                      : "FEL: servona gick inte att koppla till LEDC. Ingen puls skickas.");
  }
  if (huvudet.skicka) {
    lim::puls(servo::VRID, huvudet.steg[servo::VRID]);
    lim::puls(servo::LUT, huvudet.steg[servo::LUT]);
  }
  skrivHuvudetsLage();

  koppling::bild(tid, dt);
  sattStatus(millis());
  ritaOchSkicka();
  skrivLogg(micros());

  uint32_t nu = micros();
  uint32_t arbete = nu - t0;
  bilder += 1;
  if (arbete > maxArbete) maxArbete = arbete;
  if (nu - sekundStart >= 1000000u) {
    skrivRad(nu);
    if (loggPa && uppfattning::sensorFinns()) {
      char rad[120];
      uppfattning::matningsrad(rad, sizeof(rad), nu - sekundStart);
      Serial.println(rad);
    }
    uppfattning::nollaMatning();
    sekundStart = nu;
    bilder = 0;
    maxArbete = 0;
  }
}
