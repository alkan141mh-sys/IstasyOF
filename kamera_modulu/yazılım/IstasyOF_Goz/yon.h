#pragma once
#include <stdint.h>
// Ok şeklindeki yön göstergesi: milin ucundaki mıknatısın açısını AS5600 okur (I2C).
// Yön, rüzgârın GELDİĞİ yöndür: okun ucu rüzgâra döner.
enum YonHata : uint8_t { YON_TAMAM, YON_KOPUK, YON_MIKNATIS_YOK, YON_AYARSIZ, YON_TAKILI };
struct Yon {
  bool var = false;        // yön güvenilir: algılayıcı sağlam, kuzey ayarlı, rüzgâr yeterli
  float derece = 0;        // son yaklaşık yarım dakikanın ortalaması. 0 kuzey, 90 doğu
  bool degisken = false;   // rüzgâr sürekli yön değiştiriyor, ortalama anlamsız
  int anlik = -1;          // şu anki açı. -1: okunamıyor. Kuzey ayarlı değilse mıknatısın ham açısı
  YonHata hata = YON_KOPUK;
};
extern Yon yon;
void yonBaslat();
void yonAdim(uint32_t ms);
bool yonKuzey(float ucu);       // "ok ucu şu anda bu dereceye bakıyor". Kalıcı yazılır
const char* yonAdi(float derece);
const char* yonHataAdi(YonHata h);
