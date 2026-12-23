#pragma once
#include "kamera.h"
#include "silecek.h"
// Bir ölçüm: (istenirse) sil -> bulut fotoğrafı -> bekle -> yağmur fotoğrafı.
// Fotoğraflar bellekte durur, bilgisayar sonra alır. Böylece hattın hızı ölçümü yavaşlatmaz.
struct Istek { uint32_t no = 0; bool sil = false; uint8_t bekle = 5; };   // bekle 0: tek fotoğraf
enum OlcumDurum : uint8_t { OLC_BOS, OLC_SILIYOR, OLC_CEKIYOR, OLC_BEKLIYOR };
extern OlcumDurum olcDurum;
extern Istek sonIstek;
extern const char* olcSil;           // istenmedi / yapildi / donmus ...
extern Foto foto[2];
extern uint8_t fotoSayisi;
void olcumBaslat();
bool olcumIste(const Istek& i);      // meşgulse false. Aynı numara yinelenirse yeni ölçüm başlatmaz
void olcumAdim(uint32_t ms);
const char* olcDurumAdi();
