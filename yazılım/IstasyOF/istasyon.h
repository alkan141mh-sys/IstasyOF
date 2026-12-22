// Ham ölçümlerden ortalama, hamle, yağış, geçmiş ve uyarı üretir.
// Donanımdan bağımsızdır; saatte bir gün gibi hızlandırılıp test edilebilir.
#pragma once
#include "veri.h"

class Istasyon {
public:
  Durum d;
  void olcum(Kanal k, float deger, uint32_t ms);   // geçerli bir okuma geldi
  void hata(Kanal k) { d.hataSayisi[k]++; }
  void saniye(uint32_t ms, const Zaman& yerel, const Zaman& utc);  // her saniye bir kez
  void onayla();                                    // düğmeye uzun basıldı
  void yagmurSifirla();
  void geriYukle(const Kalici& k, const Zaman& simdi);
  void rakimAyarla(float metre);                    // geçmiş basınçları da yeni rakıma çevirir
  Kalici kalici() const;
  void demoGecmisi();
private:
  static constexpr int PENCERE = 600;               // 10 dakika x 1 sn
  uint16_t hiz[PENCERE], aci[PENCERE];              // cm/s ve derece; 0xFFFF = yok
  int bas = 0, dolu = 0;
  float son[KANAL_SAYISI]; uint32_t sonMs[KANAL_SAYISI]; bool geldi[KANAL_SAYISI] = {false};
  float sayac = NAN; uint32_t sayacMs = 0; bool kesinti = false;
  float dakika[60] = {0}; int dakikaNo = 0;         // son 60 dakikanın yağışı
  uint32_t sn = 0;
  uint32_t gun = 0; bool gunVar = false;
  Kalici bekleyen; bool bekleyenVar = false;
  void ruzgar(uint32_t ms);
  void yagis();
  void uyarilar();
  void gecmiseEkle();
};
