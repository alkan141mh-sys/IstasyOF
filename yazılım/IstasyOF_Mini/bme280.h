// BME280'in ham sayılarını sıcaklık, nem ve basınca çevirir. Donanımdan bağımsızdır.
// Formüller ve register adresleri: Bosch BST-BME280-DS002 (bölüm 4.2 ve 5).
#pragma once
#include "veri.h"
struct BmeKatsayi {
  uint16_t T1; int16_t T2, T3;
  uint16_t P1; int16_t P2, P3, P4, P5, P6, P7, P8, P9;
  uint8_t H1; int16_t H2; uint8_t H3; int16_t H4, H5; int8_t H6;
};
struct BmeOlcum { float sicaklik = NAN, nem = NAN, basinc = NAN; };   // °C, %, hPa
bool bmeKatsayiCoz(const uint8_t* v26, const uint8_t* v7, BmeKatsayi& k);  // 0x88-0xA1 ve 0xE1-0xE7; v7 yoksa nullptr
BmeOlcum bmeCevir(const BmeKatsayi& k, int32_t hamT, int32_t hamP, int32_t hamN, bool nemVar);
BmeOlcum bmeCoz(const BmeKatsayi& k, const uint8_t* v8, bool nemVar);      // 0xF7-0xFE
