// Kalıcı hafıza: "yeniden açılışta" silinmez, testler arasında test siler.
#pragma once
#include <map>
#include "Arduino.h"
inline std::map<std::string, std::string> sahteHafiza;
class Preferences {
  template <class T> T al(const char* k, T yoksa) { if (!isKey(k)) return yoksa; T v; memcpy(&v, sahteHafiza[k].data(), sizeof v); return v; }
public:
  bool begin(const char*, bool) { return true; }
  bool isKey(const char* k) { return sahteHafiza.count(k) > 0; }
  size_t putBytes(const char* k, const void* v, size_t n) { sahteHafiza[k] = std::string((const char*)v, n); return n; }
  size_t getBytesLength(const char* k) { return isKey(k) ? sahteHafiza[k].size() : 0; }
  size_t getBytes(const char* k, void* v, size_t n) { memcpy(v, sahteHafiza[k].data(), n); return n; }
  void putFloat(const char* k, float v) { putBytes(k, &v, sizeof v); }
  float getFloat(const char* k, float y) { return al(k, y); }
  void putBool(const char* k, bool v) { putBytes(k, &v, sizeof v); }
  bool getBool(const char* k, bool y) { return al(k, y); }
};
