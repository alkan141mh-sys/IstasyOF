#pragma once
#include <stdint.h>
// Kepçeli pervane: altındaki mıknatıslar pervane kolunun içindeki algılayıcının üstünden geçtikçe darbe gelir.
// Sonuç bir ölçü aleti hızı değil, dört tehlike seviyesidir.
enum Seviye : uint8_t { SEV_SAKIN, SEV_DIKKAT, SEV_TEHLIKE, SEV_FIRTINA, SEV_BILINMIYOR };
enum RuzgarHata : uint8_t { RZG_TAMAM, RZG_DONMUYOR, RZG_PARAZIT };
struct Ruzgar {
  Seviye seviye = SEV_SAKIN;   // son SEVIYE_TUT_DK dakikanın en kuvvetli hamlesine göre
  float hamle = 0;             // son 3 saniyenin ortalaması, km/sa (yaklaşık)
  float enHamle = 0;           // son SEVIYE_TUT_DK dakikadaki en büyük hamle
  float ort = 0;               // son 1 dakikanın ortalaması
  uint32_t durgunSn = 0;       // kaç saniyedir hiç dönmedi
  RuzgarHata hata = RZG_TAMAM;
};
extern Ruzgar rzg;
float ruzgarKmsa(float turSn);          // saniyedeki tur -> km/sa
Seviye seviyeBul(float kmsa);
void ruzgarBaslat();
void ruzgarAdim(uint32_t ms);
const char* seviyeAdi(Seviye s);
const char* ruzgarHataAdi(RuzgarHata h);
