// Påhittad ESP32Servo.h för att provköra lim-esp32servo.cpp på datorn (make lim).
//
// Samma signaturer som i bibliotekets ESP32Servo.h, version 3.0.6, för de
// funktioner limmet använder. lim-prov.cpp skriver funktionerna och sparar
// det som skickas.
#pragma once

#include "Arduino.h"

class Servo {
 public:
  Servo();
  int attach(int pin, int min, int max);
  void writeTicks(int value);
  void release();
  void setTimerWidth(int value);
  void setPeriodHertz(int hertz);
};
