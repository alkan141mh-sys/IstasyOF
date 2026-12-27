#include <Arduino.h>
#include <Wire.h>
#include "sensor.h"
#include "ayarlar.h"

static TwoWire& H = Wire1;
static SensorTur tur = SENSOR_YOK; static uint8_t adres = 0;
static BmeKatsayi kat;
static uint32_t sonOlcum = 0, basladi = 0; static bool bekliyor = false, ilk = true;

static bool yaz(uint8_t a, uint8_t reg, uint8_t v) {
  H.beginTransmission(a); H.write(reg); H.write(v);
  return H.endTransmission() == 0;
}
static bool oku(uint8_t a, uint8_t reg, uint8_t* v, int n) {
  H.beginTransmission(a); H.write(reg);
  if (H.endTransmission() || H.requestFrom((int)a, n) != n) return false;
  for (int i = 0; i < n; i++) v[i] = H.read();
  return true;
}

static void hatAc() { H.begin(PIN_SENSOR_SDA, PIN_SENSOR_SCL, SENSOR_I2C_HZ); H.setTimeOut(50); }

static bool bul() {
  tur = SENSOR_YOK; adres = 0;
  for (uint8_t a : {0x76, 0x77}) {
    uint8_t id;
    if (!oku(a, 0xD0, &id, 1)) continue;
    adres = a;
    bool bme = id == 0x60, bmp = id >= 0x56 && id <= 0x58;
    if (!bme && !bmp) { tur = SENSOR_TANINMADI; continue; }
    uint8_t v[26], h[7];
    if (!oku(a, 0x88, v, 26) || (bme && !oku(a, 0xE1, h, 7)) || !bmeKatsayiCoz(v, bme ? h : nullptr, kat)) continue;
    if (!yaz(a, 0xF5, 0)) continue;                               // süzgeç kapalı
    tur = bme ? SENSOR_BME280 : SENSOR_BMP280;
    return true;
  }
  return false;
}

void sensorBasla() { hatAc(); delay(5); bul(); }
SensorTur sensorTur() { return tur; }
uint8_t sensorAdres() { return adres; }

static bool hazir() { return tur == SENSOR_BME280 || tur == SENSOR_BMP280; }

// Hata olursa sensör baştan aranır: kablo çıkıp takılınca kendiliğinden döner
static bool bozuldu(BmeOlcum& o) { bekliyor = false; tur = SENSOR_YOK; adres = 0; o = BmeOlcum(); return true; }

bool sensorIsle(BmeOlcum& o) {
  uint32_t ms = millis();
  if (bekliyor) {
    if (ms - basladi < 15) return false;                          // en çok 9,3 ms sürer (veri sayfası 9.1)
    uint8_t v[8];
    if (!oku(adres, 0xF7, v, 8)) return bozuldu(o);
    bekliyor = false; o = bmeCoz(kat, v, tur == SENSOR_BME280);
    if (isnan(o.sicaklik)) return bozuldu(o);
    return true;
  }
  if (!ilk && ms - sonOlcum < SENSOR_PERIYOT_SN * 1000UL) return false;
  ilk = false; sonOlcum = ms;
  if (!hazir()) { H.end(); hatAc(); if (!bul()) { o = BmeOlcum(); return true; } }
  // Tek ölçüm başlat. Nem ayarı her seferinde yazılır: sensör yeniden başladıysa sıfırlanmıştır.
  if (!yaz(adres, 0xF2, 1) || !yaz(adres, 0xF4, 1 << 5 | 1 << 2 | 1)) return bozuldu(o);
  bekliyor = true; basladi = ms;
  return false;
}

int sensorTara(uint8_t* b, int enCok) {
  int n = 0;
  for (uint8_t a = 8; a < 120 && n < enCok; a++) { H.beginTransmission(a); if (H.endTransmission() == 0) b[n++] = a; }
  return n;
}
