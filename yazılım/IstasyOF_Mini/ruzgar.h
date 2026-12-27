// Kepçeli pervane: altındaki mıknatıslar kolun içindeki algılayıcının üstünden geçtikçe darbe gelir.
// Hız yaklaşıktır (±%20).
#pragma once
#include <stdint.h>
#include <math.h>
enum Seviye : uint8_t { SEV_SAKIN, SEV_DIKKAT, SEV_TEHLIKE, SEV_FIRTINA, SEV_BILINMIYOR };
enum RuzgarHata : uint8_t { RZG_TAMAM, RZG_DONMUYOR, RZG_PARAZIT };
// Hızlar km/sa. Parazit varken hepsi NAN olur.
struct Ruzgar {
  Seviye seviye = SEV_BILINMIYOR;  // enHamle'ye göre
  float hamle = NAN;               // son 3 saniyenin ortalaması
  float ort = NAN;                 // son 1 dakikanın ortalaması
  float enHamle = NAN;             // son SEVIYE_TUT_DK dakikanın en büyük hamlesi
  float kesinHamle = NAN;          // birkaç saniye geriden gelir: parazit olmadığı anlaşılmıştır. Günlük kayıt için
  uint32_t durgunSn = 0;           // kaç saniyedir hiç dönmedi
  RuzgarHata hata = RZG_TAMAM;
};
extern Ruzgar rzg;
float ruzgarKmsa(float turSn);         // saniyedeki tur -> km/sa
Seviye seviyeBul(float kmsa);
const char* seviyeAdi(Seviye s);
void ruzgarBasla();
void ruzgarIsle(uint32_t ms);          // sık çağır
uint32_t ruzgarDarbe();                // açılıştan beri sayılan darbe
