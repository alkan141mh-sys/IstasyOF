#pragma once
#include <stdint.h>
enum SilSonuc : uint8_t { SIL_OLDU, SIL_AYARSIZ, SIL_DONMUS, SIL_SICAKLIK_YOK, SIL_MESGUL };
struct SilecekAyar { uint16_t park = 0, son = 0; };   // servo darbesi, µs. 0: girilmedi
extern SilecekAyar silAyar;
extern uint32_t silmeSayisi;
void silecekBaslat();
bool silecekAyarla(int park, int son);     // kalıcı yazar
SilSonuc silecekSil(bool zorla);           // git ve dön
bool silecekGit(int us);                   // ayar için yavaşça bir konuma
bool silecekMesgul();
void silecekAdim(uint32_t ms);
const char* silSonucAdi(SilSonuc s);
