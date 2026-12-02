// Servotest för ESP32 WROOM-32 med ESP32Servo.
// Kommandon i seriell monitor (115200), avsluta med Enter:
//   c      mittläge (90 grader)
//   s      långsam svepning 60 till 120 och tillbaka
//   1, 2   välj servo på GPIO18 eller GPIO19
//   0-180  gå till vinkeln (1 och 2 går inte, de väljer servo)
#include <Arduino.h>
#include <ESP32Servo.h>

const int PIN_SERVO[2] = {18, 19};  // Undvik GPIO 0, 2, 5, 12, 15 (start)

// Pulsbredd i mikrosekunder. Kan behöva justeras om servot inte
// når hela vägen eller slår i ändläget och surrar.
const int PULS_MIN = 500;
const int PULS_MAX = 2400;

const int SVEP_MIN = 60;
const int SVEP_MAX = 120;
const unsigned long SVEP_STEG_MS = 25;  // en grad per steg: långsamt

Servo servo;
int vald = 0;       // index i PIN_SERVO
int vinkel = 90;    // senast skickade vinkel
bool svepar = false;
int svepRiktning = 1;
unsigned long senasteSteg = 0;
String rad = "";

void gaTill(int v) {
  vinkel = constrain(v, 0, 180);
  servo.write(vinkel);
}

void valjServo(int index) {
  servo.detach();  // släpp den gamla pinnen
  vald = index;
  servo.setPeriodHertz(50);  // vanlig servofrekvens
  servo.attach(PIN_SERVO[vald], PULS_MIN, PULS_MAX);
  gaTill(90);
  Serial.printf("Servo %d på GPIO%d, mittläge 90\n", vald + 1, PIN_SERVO[vald]);
}

void hjalp() {
  Serial.println();
  Serial.println("Servotest. Skriv och tryck Enter:");
  Serial.println("  c      mittläge (90)");
  Serial.println("  s      långsam svepning 60-120");
  Serial.println("  1 / 2  servo på GPIO18 / GPIO19");
  Serial.println("  0-180  gå till vinkeln (1 och 2 går inte)");
  Serial.println("  h      visa den här texten");
}

void hanteraRad(String r) {
  r.trim();
  if (r.length() == 0) return;

  if (r == "c") {
    svepar = false;
    gaTill(90);
    Serial.println("Mittläge 90");
  } else if (r == "s") {
    svepar = true;
    svepRiktning = 1;
    if (vinkel < SVEP_MIN || vinkel > SVEP_MAX) gaTill(constrain(vinkel, SVEP_MIN, SVEP_MAX));
    Serial.println("Svepar 60-120. Skicka c för att stoppa i mitten");
  } else if (r == "1" || r == "2") {
    svepar = false;
    valjServo(r.toInt() - 1);
  } else if (r == "h") {
    hjalp();
  } else if (r.toInt() > 0 || r == "0") {
    int v = r.toInt();
    if (v < 0 || v > 180) {
      Serial.println("Vinkeln ska vara 0-180");
    } else {
      svepar = false;
      gaTill(v);
      Serial.printf("Vinkel %d\n", vinkel);
    }
  } else {
    Serial.println("Förstod inte. Skicka h för hjälp");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  valjServo(0);  // start: servo på GPIO18 i 90 grader
  hjalp();
}

void loop() {
  // Läs tecken tills Enter (både \r och \n fungerar)
  while (Serial.available()) {
    char t = Serial.read();
    if (t == '\n' || t == '\r') {
      hanteraRad(rad);
      rad = "";
    } else if (rad.length() < 16) {
      rad += t;
    }
  }

  // Svepning utan delay så att kommandon alltid tas emot
  if (svepar && millis() - senasteSteg >= SVEP_STEG_MS) {
    senasteSteg = millis();
    int nasta = vinkel + svepRiktning;
    if (nasta >= SVEP_MAX || nasta <= SVEP_MIN) svepRiktning = -svepRiktning;
    gaTill(nasta);
  }
}
