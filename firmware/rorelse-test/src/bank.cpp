// bank: bänkprogrammets kommandon och logg. Se bank.h.

#include "bank.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "rorelse.h"

namespace bank {

using servo::Tal;

namespace {

enum Program { INGET, UTTRYCK, REAKTION, BLICK };

// Blickens förlopp för kommandot b. Mellan stegen är det minst 7 s, eftersom
// huvudet vilar 6 s mellan rörelser som blicken ber om (rorelse::K.vilaMinst).
struct Blicksteg {
  Tal tid, x, y;
  const char *text;
};
const Blicksteg BLICK_FORLOPP[] = {
    {(Tal)0.5, 20, 0, "Blicken 20 bildpunkter åt höger. Huvudet följer efter 0,2 s och tar 60 %."},
    {(Tal)8.0, -18, 0, "Blicken 18 bildpunkter åt vänster."},
    {(Tal)15.5, 0, -12, "Blicken rakt fram och 12 bildpunkter upp."},
    {(Tal)23.0, 4, -12, "Blicken 4 bildpunkter åt höger: för litet för huvudet, bara ögonen flyttar sig."},
    {(Tal)29.0, 0, 0, "Blicken tillbaka i mitten."},
};
const int ANTAL_BLICKSTEG = sizeof(BLICK_FORLOPP) / sizeof(BLICK_FORLOPP[0]);
const Tal BLICK_SLUT = 36;
const Tal UTTRYCK_TID = 8;     // sekunder med uttrycket, sedan lika länge Vaken
const Tal REAKTION_TID = 8;
const Tal HOPP_TID = (Tal)0.7; // så länge ansiktet visar Förvånad när Lo hoppar till (skissens hoppTid)

Skriv skriv = nullptr;
int axel = servo::VRID;
Program program = INGET;
Tal t = 0, tProgram = 0;     // sekunder sedan start och sedan programmet började
int uttryck = rorelse::VAKEN, reaktion = rorelse::INGEN;
bool reaktionSkickad = false;
int blickSteg = 0;
Tal blickX = 0, blickY = 0, senastBlick = -100;
bool valt = false;
bool forePuls = false, foreRor = false;
int raknare = 0;
char buf[200];

void ut(const char *text) {
  if (skriv != nullptr) skriv(text);
}

void hjalp() {
  ut("");
  ut("Rörelsetest på bänken. Skriv och tryck Enter:");
  ut("  v / l         servot spelar vridning (V) eller lutning (L)");
  ut("  20            gå till 20 grader med högsta farten");
  ut("  g 20 15       gå till 20 grader med 15 grader per sekund");
  ut("  u nyfiken     spela ett uttrycks hållning: vaken nyfiken glad forvanad skeptisk");
  ut("                trott grater svettas pratar lyssnar sover");
  ut("  r hoppar      spela en reaktion: hoppar kisar tittar");
  ut("  b             blicken leder: ett förlopp på 36 s, blicken skrivs i loggen");
  ut("  s             släpp: ingen puls när servot står still");
  ut("  t             ta tillbaka: puls där huvudet står, och håll kvar");
  ut("  m 5           servot står på 5 grader just nu (som rörelsesensorn, utan puls)");
  ut("  n             vält: allt stannar. n igen: Lo står upp");
  ut("  a             släpp i vila av eller på (B14)");
  ut("  f 5           lägsta fart 5 grader per sekund (10 från början, B10)");
  ut("  k 1566 10.56 1  mittläge i mikrosekunder, mikrosekunder per grad, riktning 1 eller -1");
  ut("  p             visa läget     x  avbryt     h  den här texten");
  ut("");
}

void visaAxel() {
  Tal mitt, skala;
  int rikt;
  servo::kalibrering(axel, &mitt, &skala, &rikt);
  snprintf(buf, sizeof(buf), "Servot spelar %s: mittläge %.0f us, %.2f us per grad, riktning %d, område %.0f till %.0f grader, högst %.0f grader per sekund.",
           servo::axelnamn(axel), (double)mitt, (double)skala, rikt, (double)servo::K.omradeMin[axel],
           (double)servo::K.omradeMax[axel], (double)servo::K.maxFart[axel]);
  ut(buf);
}

void loggrad(const char *forst) {
  servo::Lage l = servo::lage(axel);
  int n = snprintf(buf, sizeof(buf), "%s%7.2f s  %s %6.2f grader %6.1f grader/s  ", forst, (double)t, servo::axelnamn(axel),
                   (double)l.vinkel, (double)l.fart);
  if (l.puls)
    n += snprintf(buf + n, sizeof(buf) - n, "puls %d steg %.1f us", l.steg, (double)l.us);
  else
    n += snprintf(buf + n, sizeof(buf) - n, "ingen puls");
  if (program != INGET && n > 0 && n < (int)sizeof(buf)) {
    const rorelse::Ut &u = rorelse::ut();
    snprintf(buf + n, sizeof(buf) - n, "  | blick %.1f %.1f ögon %.1f %.1f sned %.1f", (double)blickX, (double)blickY,
             (double)u.ogaX, (double)u.ogaY, (double)u.sned);
  }
  ut(buf);
}

void svar(servo::Svar s, Tal grader) {
  if (s == servo::OK) return;
  snprintf(buf, sizeof(buf), "%.1f grader: %s.", (double)grader, servo::namn(s));
  ut(buf);
}

void avbrytProgram() {
  if (program == INGET) return;
  program = INGET;
  ut("Programmet avbrutet.");
}

void startaProgram(Program p) {
  program = p;
  tProgram = 0;
  reaktionSkickad = false;
  blickSteg = 0;
  blickX = 0;
  blickY = 0;
  senastBlick = 0;
  rorelse::nollstall();
}

// Hoppar över mellanslag.
const char *forbi(const char *p) {
  while (*p == ' ' || *p == '\t') ++p;
  return p;
}

// Läser ett tal. Svarar false om det inte står ett tal där.
bool lasTal(const char **p, Tal *v) {
  const char *s = forbi(*p);
  char *slut;
  double d = strtod(s, &slut);
  if (slut == s) return false;
  *v = (Tal)d;
  *p = slut;
  return true;
}

bool tomt(const char *p) { return *forbi(p) == 0; }

}  // namespace

void start(Skriv s) {
  skriv = s;
  servo::nollstall();
  rorelse::nollstall();
  axel = servo::VRID;
  program = INGET;
  t = 0;
  valt = false;
  forePuls = false;
  foreRor = false;
  raknare = 0;
  hjalp();
  visaAxel();
  ut("Servot har ingen puls. Programmet antar att det står på 0 grader. Står det någon");
  ut("annanstans: skriv m och vinkeln först, annars rycker det till vid första pulsen.");
}

void rad(const char *text) {
  if (text == nullptr) return;
  const char *p = forbi(text);
  if (*p == 0) return;
  char c = (char)tolower((unsigned char)*p);
  const char *resten = p + 1;
  bool ensam = tomt(resten);   // bokstaven står ensam
  Tal v1, v2, v3;

  if ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.') {
    const char *q = p;
    if (!lasTal(&q, &v1) || !tomt(q)) {
      ut("Förstod inte talet. Skriv h för hjälp.");
      return;
    }
    avbrytProgram();
    servo::Svar s = servo::gaTill(axel, v1, servo::K.maxFart[axel]);
    svar(s, v1);
    return;
  }
  if ((c == 'v' || c == 'l') && ensam) {
    avbrytProgram();
    int ny = c == 'v' ? servo::VRID : servo::LUT;
    if (ny != axel) servo::slapp(axel);
    axel = ny;
    visaAxel();
    return;
  }
  if (c == 'g') {
    const char *q = resten;
    if (!lasTal(&q, &v1)) {
      ut("Skriv g, vinkeln och farten, till exempel g 20 15.");
      return;
    }
    if (!lasTal(&q, &v2)) v2 = servo::K.maxFart[axel];
    avbrytProgram();
    svar(servo::gaTill(axel, v1, v2), v1);
    return;
  }
  if (c == 'u') {
    char namn[16];
    const char *q = forbi(resten);
    int n = 0;
    while (q[n] != 0 && q[n] != ' ' && n < 15) {
      namn[n] = (char)tolower((unsigned char)q[n]);
      ++n;
    }
    namn[n] = 0;
    int id = rorelse::uttryckMedNamn(namn);
    if (id < 0) {
      ut("Okänt uttryck. Skriv h för listan.");
      return;
    }
    startaProgram(UTTRYCK);
    uttryck = id;
    const rorelse::Hallning &h = rorelse::HALLNING[id];
    snprintf(buf, sizeof(buf), "Uttryck %s: vrid %.0f, lut %.0f, sned %.0f på skärmen, fart %.0f %%, följer blicken %.0f %%. Vaken igen efter %.0f s.",
             namn, (double)h.vrid, (double)h.lut, (double)h.sned, (double)(h.fart * 100), (double)(h.folj * 100),
             (double)UTTRYCK_TID);
    ut(buf);
    return;
  }
  if (c == 'r') {
    const char *q = forbi(resten);
    int r = strncmp(q, "hoppar", 6) == 0 ? rorelse::HOPPAR : strncmp(q, "kisar", 5) == 0 ? rorelse::KISAR
          : strncmp(q, "tittar", 6) == 0 ? rorelse::TITTAR : rorelse::INGEN;
    if (r == rorelse::INGEN) {
      ut("Okänd reaktion. Skriv r hoppar, r kisar eller r tittar.");
      return;
    }
    startaProgram(REAKTION);
    uttryck = rorelse::VAKEN;
    reaktion = r;
    ut(r == rorelse::HOPPAR ? "Hoppar till: Förvånad i 0,7 s och blicken åt sidan. Huvudet startar efter 0,16 s."
       : r == rorelse::TITTAR ? "Tittar: blicken mot den som petar, huvudet upp och följer blicken helt i 3 s."
                              : "Kisar nöjt: bara på skärmen, lite mer på sned. Servot ska stå still.");
    return;
  }
  if (c == 'b' && ensam) {
    startaProgram(BLICK);
    uttryck = rorelse::VAKEN;
    ut("Blicken leder. Ögonen flyttar sig direkt, huvudet följer efter.");
    return;
  }
  if (c == 's' && ensam) {
    avbrytProgram();
    servo::slapp(axel);
    ut("Släpper när servot står still.");
    return;
  }
  if (c == 't' && ensam) {
    avbrytProgram();
    servo::hall(axel, true);
    ut("Tar tillbaka: puls där huvudet står, och håller kvar tills s.");
    return;
  }
  if (c == 'm') {
    const char *q = resten;
    if (!lasTal(&q, &v1)) {
      ut("Skriv m och vinkeln, till exempel m 5.");
      return;
    }
    if (servo::lage(axel).puls) {
      ut("Servot har puls. Mätt läge tas bara emot utan puls: skriv s först.");
      return;
    }
    servo::matt(axel, v1);
    snprintf(buf, sizeof(buf), "Servot står på %.1f grader. Första pulsen läggs där.", (double)servo::lage(axel).vinkel);
    ut(buf);
    return;
  }
  if (c == 'n' && ensam) {
    avbrytProgram();
    valt = !valt;
    if (valt) {
      servo::nodstopp();
      ut("Vält: pulsen bort direkt, inga kommandon tas emot. Skriv n när Lo står igen.");
    } else {
      servo::aterstall();
      ut("Lo står igen. Servot har ingen puls förrän nästa kommando.");
    }
    return;
  }
  if (c == 'a' && ensam) {
    servo::sattSlappIVila(!servo::slappIVila());
    ut(servo::slappIVila() ? "Släpp i vila: på. Pulsen tas bort 0,3 s efter varje rörelse."
                           : "Släpp i vila: av. Servot hålls tills s.");
    return;
  }
  if (c == 'f') {
    const char *q = resten;
    if (!lasTal(&q, &v1)) {
      ut("Skriv f och farten, till exempel f 5.");
      return;
    }
    servo::sattMinFart(v1);
    snprintf(buf, sizeof(buf), "Lägsta fart %.1f grader per sekund.", (double)servo::minFart());
    ut(buf);
    return;
  }
  if (c == 'k') {
    const char *q = resten;
    if (!lasTal(&q, &v1) || !lasTal(&q, &v2) || !lasTal(&q, &v3)) {
      ut("Skriv k, mittläget, mikrosekunder per grad och riktningen, till exempel k 1566 10.56 1.");
      return;
    }
    int rikt = v3 > 0 ? 1 : v3 < 0 ? -1 : 0;
    if (servo::kalibrera(axel, v1, v2, rikt))
      visaAxel();
    else
      ut("Nekat: orimliga värden, mjukvaruområdet ryms inte i 500 till 2400 us, eller servot rör sig.");
    return;
  }
  if (c == 'p' && ensam) {
    visaAxel();
    loggrad("");
    snprintf(buf, sizeof(buf), "Släpp i vila %s, lägsta fart %.1f grader per sekund%s.", servo::slappIVila() ? "på" : "av",
             (double)servo::minFart(), servo::stoppad() ? ", vält" : "");
    ut(buf);
    return;
  }
  if (c == 'x' && ensam) {
    avbrytProgram();
    return;
  }
  if ((c == 'h' || c == '?') && ensam) {
    hjalp();
    return;
  }
  ut("Förstod inte. Skriv h för hjälp.");
}

void steg(Tal dt) {
  if (!(dt > 0)) dt = 0;
  if (dt > servo::K.maxDt) dt = servo::K.maxDt;
  t += dt;
  bool skrivNu = false;
  if (program != INGET) {
    tProgram += dt;
    rorelse::In inn;
    inn.valt = valt;
    if (program == UTTRYCK) {
      inn.uttryck = tProgram < UTTRYCK_TID ? uttryck : (int)rorelse::VAKEN;
      if (tProgram >= 2 * UTTRYCK_TID) program = INGET;
    } else if (program == REAKTION) {
      if (!reaktionSkickad) {
        inn.reaktion = reaktion;
        reaktionSkickad = true;
        senastBlick = tProgram;
        if (reaktion == rorelse::HOPPAR) {
          blickX = -16;
          blickY = 2;
        } else if (reaktion == rorelse::TITTAR) {
          blickX = 12;
          blickY = -6;
        }
      }
      inn.hoppar = reaktion == rorelse::HOPPAR && tProgram < HOPP_TID;
      if (tProgram >= 3 && (blickX != 0 || blickY != 0)) {
        blickX = 0;
        blickY = 0;
        senastBlick = tProgram;
      }
      if (tProgram >= REAKTION_TID) program = INGET;
    } else if (program == BLICK) {
      if (blickSteg < ANTAL_BLICKSTEG && tProgram >= BLICK_FORLOPP[blickSteg].tid) {
        blickX = BLICK_FORLOPP[blickSteg].x;
        blickY = BLICK_FORLOPP[blickSteg].y;
        senastBlick = tProgram;
        ut(BLICK_FORLOPP[blickSteg].text);
        skrivNu = true;
        ++blickSteg;
      }
      if (tProgram >= BLICK_SLUT) program = INGET;
    }
    inn.blickX = blickX;
    inn.blickY = blickY;
    rorelse::steg(dt, inn);
    if (program == INGET) ut("Programmet är klart.");
  }
  servo::steg(dt);

  // Loggen: var 0,1 s medan servot rör sig eller blicken nyss flyttats, och när något ändras.
  servo::Lage l = servo::lage(axel);
  if (l.puls && !forePuls) {
    loggrad("Puls på. ");
  } else if (!l.puls && forePuls) {
    loggrad("Släppt.  ");
  } else if (!l.ror && foreRor) {
    loggrad("Framme.  ");
  } else {
    bool blickNyss = program != INGET && tProgram - senastBlick < (Tal)1.5;
    if (++raknare >= 5 || skrivNu) {
      raknare = 0;
      if (l.ror || blickNyss || skrivNu) loggrad("");
    }
  }
  forePuls = l.puls;
  foreRor = l.ror;
}

int vald() { return axel; }

int puls() { return servo::lage(axel).steg; }

}  // namespace bank
