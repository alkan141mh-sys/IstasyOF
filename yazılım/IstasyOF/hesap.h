// Hava ve takvim hesapları. Donanımdan bağımsızdır, bilgisayarda test edilir.
#pragma once
#include "veri.h"
float cigNoktasi(float sicaklik, float nem);
float denizSeviyesi(float hPa, float rakim, float sicaklik);
const char* yonAdi(float derece);       // K, KKD, KD, DKD, D ...
int beaufort(float kmsa);
const char* beaufortAdi(int b);
uint32_t gunSayisi(int y, int a, int g);
Zaman zamanYap(int64_t saniye);         // 1970'ten beri saniye -> takvim
int64_t saniyeYap(const Zaman& z);
bool tarihDogru(int y, int a, int g, int s, int d, int sn);
