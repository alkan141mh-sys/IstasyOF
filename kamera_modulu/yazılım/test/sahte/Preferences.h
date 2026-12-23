#pragma once
#include <map>
#include <string>
inline std::map<std::string, uint32_t> kalici;
struct Preferences {
  void begin(const char*, bool) {}
  uint32_t getUInt(const char* k, uint32_t y) { return kalici.count(k) ? kalici[k] : y; }
  void putUInt(const char* k, uint32_t v) { kalici[k] = v; }
  void end() {}
};
