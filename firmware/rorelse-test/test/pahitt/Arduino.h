// Påhittad Arduino.h för att provköra main.cpp på datorn (make lim).
//
// Bara det main.cpp använder, med samma namn och typer som i Arduino-kärnan
// för ESP32 (2.x): Serial.begin, available, read, println, millis och delay.
// Det här är inte en riktig kompilering mot kärnan. Det fångar stavfel,
// saknade inkluderingar och fel typer, men inte allt.
#pragma once

#include <cstddef>
#include <cstdint>

class HardwareSerial {
 public:
  void begin(unsigned long baud);
  int available(void);
  int read(void);
  size_t println(const char *text);
};

extern HardwareSerial Serial;

unsigned long millis(void);
void delay(uint32_t ms);
