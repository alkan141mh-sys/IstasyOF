// microSD'ye CSV kaydı. Kart yoksa son 60 dakika bellekte bekler, kart takılınca yazılır.
#pragma once
#include "veri.h"
void kayitBasla();
void kayitDakika(const Durum& d);                 // dakikada bir satır
void kayitOlay(const Durum& d, const char* metin);
void kayitIsle();                                 // bekleyenleri yazar, kart takılmışsa bulur
bool kayitVar();
uint32_t kayitAdedi();
