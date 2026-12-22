#pragma once
#include <stdio.h>
#include <math.h>
inline int kontrolSayisi = 0, hataAdedi = 0;
#define KONTROL(ad, kosul) do { kontrolSayisi++; if (!(kosul)) { hataAdedi++; printf("  HATA satır %d: %s\n", __LINE__, ad); } } while (0)
#define YAKIN(ad, deger, beklenen, pay) do { double d_ = (deger); kontrolSayisi++; \
  if (!(fabs(d_ - (beklenen)) <= (pay))) { hataAdedi++; printf("  HATA satır %d: %s = %g, beklenen %g\n", __LINE__, ad, d_, (double)(beklenen)); } } while (0)
inline int bitir(const char* ad) { printf("%s: %d kontrol, %d hata\n", ad, kontrolSayisi, hataAdedi); return hataAdedi ? 1 : 0; }
