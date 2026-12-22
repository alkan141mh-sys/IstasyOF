// DS3231 saat. Modülde ve programda yerel saat (UTC+3) tutulur.
#pragma once
#include "veri.h"
void saatBasla();
void saatIsle();                     // ara sıra modülle eşitler
Zaman saatYerel();
Zaman saatUtc();
bool saatKur(int y, int a, int g, int s, int d, int sn);   // false: modüle yazılamadı
bool saatModulVar();
