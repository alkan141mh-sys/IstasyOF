// Ham ölçümlerden günlük değerleri, geçmişi, eğilimi ve uyarıları üretir.
// Donanımdan bağımsızdır; bir gün saniyeler içinde test edilebilir.
#pragma once
#include "veri.h"

class Istasyon {
public:
  Durum d;
  void olcum(Kanal k, float deger, uint32_t ms);    // aralık dışıysa atılır ve hata sayılır
  void ruzgar(const Ruzgar& r) { d.ruzgar = d.pervaneVar ? r : Ruzgar(); }   // saniye()'den hemen önce
  void hata() { d.hataSayisi++; }
  void saniye(uint32_t ms, const Zaman& yerel, const Zaman& utc);  // her saniye bir kez
  void geriYukle(const Kalici& k) { bekleyen = k; bekleyenVar = true; }
  void pervaneAyarla(bool var);                     // yoksa rüzgâr değeri de uyarısı da olmaz
  void rakimAyarla(float metre);                    // geçmiş basınçları da yeni rakıma çevirir
  Kalici kalici() const;
  void demoGecmisi();
private:
  float son[KANAL_SAYISI]; uint32_t sonMs[KANAL_SAYISI]; bool geldi[KANAL_SAYISI] = {false};
  uint32_t sn = 0;
  float hamle10 = NAN;                              // geçmişin son noktasından beri
  uint32_t gun = 0; bool gunVar = false;
  Kalici bekleyen; bool bekleyenVar = false;
  void gunIsle(const Zaman& yerel);
  void uyarilar();
};
