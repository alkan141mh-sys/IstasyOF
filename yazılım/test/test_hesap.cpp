// Hesap, BME280 çevirisi ve Istasyon sınıfı: bilinen değerlerle birim testleri
#include "kontrol.h"
#include "istasyon.h"
#include "hesap.h"
#include "bme280.h"
#include "ornek_sensor.h"
#include <string.h>

// Bosch veri sayfasındaki tamsayı formülleri: bizim kodumuzdan bağımsız karşılaştırma için
static int32_t ince;
static int32_t boschT(const BmeKatsayi& k, int32_t T) {
  int32_t a = (((T >> 3) - ((int32_t)k.T1 << 1)) * (int32_t)k.T2) >> 11;
  int32_t b = (((((T >> 4) - (int32_t)k.T1) * ((T >> 4) - (int32_t)k.T1)) >> 12) * (int32_t)k.T3) >> 14;
  ince = a + b; return (ince * 5 + 128) >> 8;
}
static uint32_t boschP(const BmeKatsayi& k, int32_t P) {
  int64_t a = (int64_t)ince - 128000, b = a * a * k.P6;
  b += (a * k.P5) * 131072; b += (int64_t)k.P4 * (1LL << 35);
  a = ((a * a * k.P3) >> 8) + (a * k.P2) * 4096;
  a = (((1LL << 47) + a) * k.P1) >> 33; if (!a) return 0;
  int64_t p = 1048576 - P; p = ((p * (1LL << 31) - b) * 3125) / a;
  a = ((int64_t)k.P9 * (p >> 13) * (p >> 13)) >> 25; b = ((int64_t)k.P8 * p) >> 19;
  return (uint32_t)(((p + a + b) >> 8) + (int64_t)k.P7 * 16);
}
static uint32_t boschN(const BmeKatsayi& k, int32_t N) {
  int32_t v = ince - 76800;
  v = ((((N << 14) - ((int32_t)k.H4 * (1 << 20)) - ((int32_t)k.H5 * v)) + 16384) >> 15) *
      (((((((v * (int32_t)k.H6) >> 10) * (((v * (int32_t)k.H3) >> 11) + 32768)) >> 10) + 2097152) * (int32_t)k.H2 + 8192) >> 14);
  v -= ((((v >> 15) * (v >> 15)) >> 7) * (int32_t)k.H1) >> 4;
  return (uint32_t)(v < 0 ? 0 : v > 419430400 ? 419430400 : v) >> 12;
}

int main() {
  // Hava hesapları
  YAKIN("çiy 20 °C %50", cigNoktasi(20, 50), 9.3, 0.1);
  YAKIN("çiy %100", cigNoktasi(12, 100), 12, 0.01);
  KONTROL("nem yoksa çiy yok", isnan(cigNoktasi(20, NAN)));
  YAKIN("rakım 0", denizSeviyesi(1010, 0, 15), 1010, 0.01);
  YAKIN("rakım 100 m", denizSeviyesi(1000, 100, 15), 1011.9, 0.2);
  KONTROL("2026-12-23", gunSayisi(2026, 12, 23) == 20810);
  KONTROL("29 Şubat", tarihDogru(2028, 2, 29, 0, 0, 0) && !tarihDogru(2026, 2, 29, 0, 0, 0));
  for (int64_t g = 19723; g < 47482; g += 7) KONTROL("takvim gidiş dönüş", saniyeYap(zamanYap(g * 86400 + 3661)) == g * 86400 + 3661);

  // BME280: katsayıların bit düzeni
  BmeKatsayi k; KONTROL("katsayılar okunur", bmeKatsayiCoz(ORNEK_K, ORNEK_N, k));
  KONTROL("T ve P", k.T1 == 27504 && k.T2 == 26435 && k.T3 == -1000 && k.P1 == 36477 && k.P2 == -10685 && k.P9 == 6000);
  KONTROL("nem katsayıları", k.H1 == 75 && k.H2 == 361 && k.H3 == 0 && k.H4 == 324 && k.H5 == 50 && k.H6 == 30);
  { uint8_t h[7] = {0, 0, 0, 0xFF, 0x2E, 0xFE, 0x80}; BmeKatsayi e; bmeKatsayiCoz(ORNEK_K, h, e);
    KONTROL("eksi nem katsayıları", e.H4 == -2 && e.H5 == -30 && e.H6 == -128); }
  { uint8_t sifir[26] = {0}, bir[26]; memset(bir, 255, 26); BmeKatsayi e;
    KONTROL("kopuk hat reddedilir", !bmeKatsayiCoz(sifir, nullptr, e) && !bmeKatsayiCoz(bir, nullptr, e)); }
  // Bosch'un yayımladığı örnek: 25,08 °C ve 1006,53 hPa
  { BmeOlcum o = bmeCevir(k, 519888, 415148, 30000, true); YAKIN("örnek sıcaklık", o.sicaklik, 25.08, 0.01); YAKIN("örnek basınç", o.basinc, 1006.5327, 0.01); }
  // -40..+65 °C arasında Bosch'un tamsayı formülleriyle aynı sonuç
  int adet = 0;
  for (int32_t T = 300000; T < 660000; T += 9973) {
    float t = boschT(k, T) / 100.0f; if (t < -40 || t > 65) continue;
    for (int32_t P = 250000; P < 600000; P += 24989) for (int32_t N = 18000; N < 45000; N += 2111) {
      BmeOlcum o = bmeCevir(k, T, P, N, true); adet++;
      YAKIN("sıcaklık", o.sicaklik, t, 0.011); YAKIN("basınç", o.basinc, boschP(k, P) / 25600.0, 0.02); YAKIN("nem", o.nem, boschN(k, N) / 1024.0, 0.1);
    } }
  KONTROL("ızgara boş değil", adet > 1000);
  { BmeOlcum o = bmeCevir(k, 0x80000, 0x80000, 0x8000, true); KONTROL("ölçülmemiş değer NAN", isnan(o.sicaklik) && isnan(o.nem) && isnan(o.basinc)); }
  { uint8_t v[8]; memset(v, 255, 8); KONTROL("kopuk hatta NAN", isnan(bmeCoz(k, v, true).sicaklik)); }
  KONTROL("BMP280'de nem yok", isnan(bmeCevir(k, 519888, 415148, 30000, false).nem));

  // Aralık dışı değer kullanılmaz
  { Istasyon s; s.olcum(SICAKLIK, 90, 1000); s.olcum(NEM, NAN, 1000); s.saniye(1000, Zaman(), Zaman()); KONTROL("aralık dışı", isnan(s.d.sicaklik) && s.d.hataSayisi == 2); }
  // 24 saatten uzun çalışınca geçmiş 144 noktada kalır, en eskisi düşer
  { Istasyon s; for (uint32_t i = 1; i <= 100000; i++) { s.olcum(SICAKLIK, i / 10000.0f, i * 1000); s.olcum(BASINC, 1000, i * 1000); s.saniye(i * 1000, Zaman(), Zaman()); }
    KONTROL("geçmiş dolu", s.d.gecmisAdet == GECMIS); YAKIN("en yeni", s.d.gecmis[143].sicaklik, 9.96, 0.01); YAKIN("en eski", s.d.gecmis[0].sicaklik, 9.96 - 143 * 0.06, 0.01); }
  return bitir("test_hesap");
}
