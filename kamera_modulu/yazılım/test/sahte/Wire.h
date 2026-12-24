// Sahte I2C: hattın ucunda bir AS5600 varmış gibi davranır. Açı testten verilir.
#pragma once
#include <stdint.h>
#include <deque>
inline float sahteAci = 0;                     // mıknatısın açısı, derece
inline bool sahteAS5600 = true, sahteMiknatis = true;
inline int kacanOkuma = 0;                     // bu kadar okuma yanıtsız kalır
struct TwoWire {
  uint8_t kayit = 0;
  std::deque<uint8_t> b;
  void begin(int, int, uint32_t) {}
  void setTimeOut(uint16_t) {}
  void beginTransmission(uint8_t) {}
  void write(uint8_t k) { kayit = k; }
  int endTransmission() { if (kacanOkuma) { kacanOkuma--; return 2; } return sahteAS5600 ? 0 : 2; }
  uint8_t requestFrom(uint8_t adres, uint8_t n) {
    if (!sahteAS5600 || adres != 0x36) return 0;
    uint16_t h = (uint16_t)(sahteAci * 4096 / 360 + 0.5f) % 4096;
    b.clear();
    for (uint8_t i = 0; i < n; i++) { uint8_t k = kayit + i; b.push_back(k == 0x0B ? (sahteMiknatis ? 0x20 : 0x10) : k == 0x0C ? h >> 8 : k == 0x0D ? h & 0xFF : 0); }
    return n;
  }
  int read() { if (b.empty()) return -1; int v = b.front(); b.pop_front(); return v; }
} inline Wire;
