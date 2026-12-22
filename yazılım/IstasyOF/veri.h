// Programın ortak veri tipleri. Burada ayar yok.
#pragma once
#include <stdint.h>
#include <math.h>

enum Kanal : uint8_t { RUZGAR_HIZI, RUZGAR_YONU, YAGMUR, SICAKLIK, NEM, BASINC, KANAL_SAYISI };
enum HamTur : uint8_t { U16, S16, U32 };

struct SensorTanimi {
  Kanal kanal; uint8_t adres, islev; uint16_t yazmac; HamTur tur;
  float carpan, ekle, enaz, encok; uint16_t periyot;
};

struct Zaman {
  bool gecerli = false;
  int yil = 0, ay = 0, gun = 0, saat = 0, dk = 0, sn = 0;
  uint32_t gunNo = 0;          // 1970'ten beri geçen gün (yerel)
};

enum Uyari : uint8_t {
  U_FIRTINA, U_CANAK, U_YAGMUR, U_BUZ, U_BASINC, U_SENSOR, U_SD, U_SAAT, UYARI_SAYISI
};
enum Onem : uint8_t { BILGI, DIKKAT, TEHLIKE };

constexpr int GECMIS = 144;    // 24 saat, 10 dakikada bir nokta
struct GecmisNokta { float sicaklik, basinc, ruzgar, hamle; };

// Ekranın, kaydın ve USB çıktısının okuduğu tek özet. Bilinmeyen değer NAN.
struct Durum {
  Zaman zaman, utc;
  float sicaklik = NAN, nem = NAN, basincYerel = NAN, basincDeniz = NAN, cig = NAN;
  float basincEgilim = NAN;                 // hPa / 3 saat
  float sicaklikEnAz = NAN, sicaklikEnCok = NAN;
  float ruzgarSimdi = NAN, ruzgar10 = NAN, hamle10 = NAN, hamleGun = NAN;   // km/sa
  float yon = NAN, yonSimdi = NAN;          // derece; sakin havada NAN
  float yagmurBugun = 0, yagmurDun = NAN, yagmurSaat = 0, yagmurSiddet = 0; // mm, mm/sa
  bool yagmurVar = false;                   // yağmur sensöründen veri geliyor mu
  float saatlikYagmur[24] = {0};            // [23] = içinde bulunulan saat
  GecmisNokta gecmis[GECMIS]; int gecmisAdet = 0;   // eskiden yeniye
  bool kanalVar[KANAL_SAYISI] = {false};
  uint32_t hataSayisi[KANAL_SAYISI] = {0};
  bool uyari[UYARI_SAYISI] = {false};
  bool sdVar = false, demo = false, rakimAyarli = false, kuzeyAyarli = false;
  float kuzey = 0, rakim = 0;
  uint32_t calismaSn = 0, kayitAdet = 0;
};

// Elektrik kesilince kaybolmaması gerekenler
struct Kalici {
  uint32_t surum = 1, gunNo = 0;
  float yagmurBugun = 0, yagmurDun = NAN, sayac = NAN;
  float tEnAz = NAN, tEnCok = NAN, hamle = NAN;
};
