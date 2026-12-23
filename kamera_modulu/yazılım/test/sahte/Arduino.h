// Bilgisayarda deneme için sahte Arduino. Saat ve pinler testten yönetilir.
#pragma once
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <string>
#define HIGH 1
#define LOW 0
#define OUTPUT 3
#define INPUT_PULLUP 5
#define FALLING 2
#define IRAM_ATTR
#define digitalPinToInterrupt(p) (p)
#define PI 3.14159265358979f
#define SERIAL_8N1 0
#define UART_MODE_RS485_HALF_DUPLEX 1
template <class T> T constrain(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
uint32_t sahteMs();
void sahteBekle(uint32_t ms);
uint32_t micros();
inline void (*kesme)() = nullptr;      // pervane darbesi: test bunu çağırır
inline void attachInterrupt(int, void (*f)(), int) { kesme = f; }
inline std::map<int, int> pin, ledc;
inline float ntcMv = 1650;
inline bool yenidenBasladi = false, sahtePsram = true;
inline uint32_t millis() { return sahteMs(); }
inline void delay(uint32_t ms) { sahteBekle(ms); }
inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) { pin[p] = v; }
inline int digitalRead(int p) { return pin.count(p) ? pin[p] : HIGH; }
inline uint32_t analogReadMilliVolts(int) { return (uint32_t)(ntcMv + 0.5f); }
inline bool ledcAttachChannel(int, uint32_t, int, int) { return true; }
inline bool ledcWriteChannel(int k, uint32_t v) { ledc[k] = v; return true; }
inline bool psramFound() { return sahtePsram; }
inline void* ps_malloc(size_t n) { return malloc(n); }
struct Stream {
  virtual ~Stream() {}
  virtual int available() = 0;
  virtual int read() = 0;
  virtual size_t write(const uint8_t* v, size_t n) = 0;
  size_t write(char c) { return write((const uint8_t*)&c, 1); }
  virtual void flush() {}
};
struct HardwareSerial : Stream {
  std::string gelen, giden;
  int available() override { return (int)gelen.size(); }
  int read() override { if (gelen.empty()) return -1; char c = gelen[0]; gelen.erase(0, 1); return (uint8_t)c; }
  size_t write(const uint8_t* v, size_t n) override { giden.append((const char*)v, n); return n; }
  using Stream::write;
  void printf(const char* b, ...) { char t[300]; va_list a; va_start(a, b); vsnprintf(t, sizeof t, b, a); va_end(a); giden += t; }
  void begin(int, int = 0, int = 0, int = 0) {}
  void setTxBufferSize(int) {}
  void setRxBufferSize(int) {}
  void setPins(int, int, int, int) {}
  void setMode(int) {}
};
extern HardwareSerial Serial, Serial1;
struct { void restart() { yenidenBasladi = true; } } inline ESP;
