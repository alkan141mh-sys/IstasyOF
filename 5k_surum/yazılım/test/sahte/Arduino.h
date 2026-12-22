// Testler için sahte Arduino: zamanı ve seri portu test yönetir.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <string>
#define ESP_ARDUINO_VERSION_MAJOR 3
enum { LOW, HIGH, INPUT_PULLUP, OUTPUT };
inline uint32_t sahteMs = 1000;
inline uint32_t millis() { return sahteMs; }
inline void delay(uint32_t) {}
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return HIGH; }
struct SahteSeri {
  std::string giris, cikis;
  void begin(int) {}
  void setTxBufferSize(int) {}
  int available() { return (int)giris.size(); }
  int read() { char c = giris[0]; giris.erase(0, 1); return c; }
  void print(const char* s) { cikis += s; }
  void println(const char* s) { cikis += s; cikis += '\n'; }
  void printf(const char* f, ...) { char b[512]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); cikis += b; }
};
inline SahteSeri Serial;
struct SahteEsp { unsigned getFreeHeap() { return 0; } };
inline SahteEsp ESP;
