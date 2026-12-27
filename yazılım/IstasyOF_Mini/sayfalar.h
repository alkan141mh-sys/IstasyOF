// Ekran sayfaları: yalnız Durum'u okur, hiçbir şeyi değiştirmez.
#pragma once
#include "veri.h"
#include "cizim.h"
enum Sayfa : uint8_t { S_OZET, S_RUZGAR, S_GRAFIK, S_DURUM, SAYFA_SAYISI };
Sayfa sonrakiSayfa(Sayfa s, const Durum& d);        // pervane yoksa Rüzgâr sayfası atlanır
void sayfaCiz(Tuval& t, Sayfa s, const Durum& d);   // tek şerit çizer
const char* uyariMetni(Uyari u);
Onem uyariOnemi(Uyari u);
const char* sensorAdi(SensorTur t);
