#pragma once
#include <math.h>
#include <stdint.h>
enum IsiHata : uint8_t { ISI_TAMAM, ISI_NTC_KOPUK, ISI_NTC_KISA, ISI_ISINMIYOR, ISI_ASIRI };
struct Isitici {
  bool oto = true;        // false: komutla kapatıldı
  float hedef = 0;
  float camC = NAN;       // cam kenarı. Bilinmiyorsa NAN
  float guc = 0;          // 0..1
  IsiHata hata = ISI_TAMAM;
};
extern Isitici isi;
float ntcSicaklik(float mv);        // bölücü gerilimi -> °C
float isiGuc(float camC, float hedef);
void isiticiBaslat();
void isiticiAdim(uint32_t ms);
void isiticiDuraklat(bool d);       // servo çalışırken besleme rahatlasın diye
const char* isiHataAdi(IsiHata h);
