// Programın ortak veri tipleri. Burada ayar yok.
#pragma once
#include <stdint.h>
#include <math.h>
#include "ruzgar.h"

enum Kanal : uint8_t { SICAKLIK, NEM, BASINC, KANAL_SAYISI };
enum SensorTur : uint8_t { SENSOR_YOK, SENSOR_BME280, SENSOR_BMP280, SENSOR_TANINMADI };

struct Zaman {
  bool gecerli = false;
  int yil = 0, ay = 0, gun = 0, saat = 0, dk = 0, sn = 0;
  uint32_t gunNo = 0;          // 1970'ten beri geçen gün (yerel)
};

// Önemliden önemsize: ekranda ilk sıradaki yazılır
enum Uyari : uint8_t { U_FIRTINA, U_TEHLIKE, U_BUZ, U_BASINC, U_RUZGAR, U_PARAZIT, U_DONMUYOR, U_SENSOR, U_BMP, U_SD, U_SAAT, UYARI_SAYISI };
enum Onem : uint8_t { BILGI, DIKKAT, TEHLIKE };

constexpr int GECMIS = 144;    // 24 saat, 10 dakikada bir nokta
struct GecmisNokta { float sicaklik, nem, basinc, hamle; };   // hamle: o 10 dakikanın en büyüğü

// Ekranın, kaydın ve USB çıktısının okuduğu tek özet. Bilinmeyen değer NAN.
struct Durum {
  Zaman zaman, utc;
  float sicaklik = NAN, nem = NAN, basincYerel = NAN, basincDeniz = NAN, cig = NAN;
  float basincEgilim = NAN;                 // hPa / 3 saat
  float sicaklikEnAz = NAN, sicaklikEnCok = NAN, nemEnAz = NAN, nemEnCok = NAN;
  float dunEnAz = NAN, dunEnCok = NAN;      // dünün sıcaklıkları
  bool pervaneVar = true;                   // "pervane yok" komutu kapatır
  Ruzgar ruzgar; float hamleGun = NAN;      // km/sa
  GecmisNokta gecmis[GECMIS]; int gecmisAdet = 0;   // eskiden yeniye
  bool kanalVar[KANAL_SAYISI] = {false};
  uint32_t hataSayisi = 0;
  bool uyari[UYARI_SAYISI] = {false};
  SensorTur sensor = SENSOR_YOK; uint8_t sensorAdres = 0;
  bool sdVar = false, demo = false, rakimAyarli = false;
  float rakim = 0;
  uint32_t calismaSn = 0, kayitAdet = 0;
};

// Elektrik kesilince kaybolmaması gerekenler
struct Kalici {
  uint32_t surum = 2, gunNo = 0;
  float tEnAz = NAN, tEnCok = NAN, nEnAz = NAN, nEnCok = NAN, dunEnAz = NAN, dunEnCok = NAN, hamle = NAN;
};
