// Sahte I2C hattı: adres -> 256 baytlık register dizisi. Test, kabloyu "çekebilir".
#pragma once
#include <map>
#include <vector>
#include "Arduino.h"
struct SahteCihaz { uint8_t r[256] = {0}; bool takili = true; void (*yazildi)(SahteCihaz&, uint8_t, uint8_t) = nullptr; void (*okunacak)(SahteCihaz&) = nullptr; };
class TwoWire {
  uint8_t adres = 0, isaret = 0; std::vector<uint8_t> cikis, giris; size_t yer = 0;
public:
  std::map<int, SahteCihaz*> cihaz;
  bool begin(int, int, uint32_t = 0) { return true; }
  bool end() { return true; }
  void setTimeOut(uint16_t) {}
  void beginTransmission(int a) { adres = a; cikis.clear(); }
  void write(uint8_t v) { cikis.push_back(v); }
  SahteCihaz* bul(int a) { auto i = cihaz.find(a); return i == cihaz.end() || !i->second->takili ? nullptr : i->second; }
  int endTransmission() {
    SahteCihaz* c = bul(adres); if (!c) return 2;
    if (cikis.size()) isaret = cikis[0];
    for (size_t i = 1; i < cikis.size(); i++) { c->r[isaret] = cikis[i]; if (c->yazildi) c->yazildi(*c, isaret, cikis[i]); isaret++; }
    return 0;
  }
  int requestFrom(int a, int n) { SahteCihaz* c = bul(a); giris.clear(); yer = 0; if (!c) return 0; if (c->okunacak) c->okunacak(*c); for (int i = 0; i < n; i++) giris.push_back(c->r[(isaret + i) & 255]); return n; }
  int read() { return yer < giris.size() ? giris[yer++] : -1; }
};
inline TwoWire Wire, Wire1;
