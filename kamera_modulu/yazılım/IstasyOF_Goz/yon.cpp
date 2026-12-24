#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include "ayarlar.h"
#include "ruzgar.h"
#include "yon.h"

#define AS5600 0x36
static const uint16_t AYARSIZ = 0xFFFF;

Yon yon;
static uint16_t kuzey = AYARSIZ;        // ok ucu kuzeye bakarken okunan sayı, 0-4095
static uint16_t ham = 0, hareketHam = 0;
static uint8_t bozuk = 0;               // art arda kaç okuma olmadı
static bool ilk = true;                 // ortalama henüz boş
static float ox = 0, oy = 0;            // yönün ortalaması bileşenleriyle alınır: 359 ile 1'in ortası 0'dır
static uint32_t sonMs = 0, takiliMs = 0;

static bool oku(uint8_t kayit, uint8_t* v, uint8_t n) {
  Wire.beginTransmission(AS5600);
  Wire.write(kayit);
  if (Wire.endTransmission() != 0 || Wire.requestFrom((uint8_t)AS5600, n) != n) return false;
  while (n--) *v++ = Wire.read();
  return true;
}

static float hamDerece(uint16_t h) { return (YON_TERS ? (4096 - h) % 4096 : h) * 360.0f / 4096; }
static float sar(float d) { d = fmodf(d, 360); return d < 0 ? d + 360 : d; }

const char* yonAdi(float d) {
  static const char* ad[] = {"kuzey", "kuzeydogu", "dogu", "guneydogu", "guney", "guneybati", "bati", "kuzeybati"};
  return ad[(int)(sar(d) / 45 + 0.5f) % 8];
}

const char* yonHataAdi(YonHata h) {
  static const char* ad[] = {"", "kopuk", "miknatis_yok", "ayarsiz", "takili"};
  return ad[h];
}

void yonBaslat() {
  yon = Yon();
  bozuk = 0; ilk = true; takiliMs = 0; sonMs = millis();
  Preferences p;
  p.begin("goz", true);
  uint32_t k = p.getUInt("kuzey", AYARSIZ);
  p.end();
  kuzey = k < 4096 ? k : AYARSIZ;
  Wire.begin(PIN_YON_SDA, PIN_YON_SCL, YON_I2C_HIZ);
  Wire.setTimeOut(20);                  // kablo kopunca ana döngü beklemesin
}

bool yonKuzey(float ucu) {
  if (yon.anlik < 0 || !(ucu >= 0 && ucu < 360)) return false;
  float k = sar(hamDerece(ham) - ucu);
  kuzey = (uint16_t)(sar(YON_TERS ? -k : k) * 4096 / 360 + 0.5f) % 4096;
  Preferences p;
  p.begin("goz", false);
  p.putUInt("kuzey", kuzey);
  p.end();
  ilk = true;
  return true;
}

void yonAdim(uint32_t ms) {
  uint32_t gecen = ms - sonMs;
  // Algılayıcı yoksa her denemede hat bekler: seyrek dene
  if (gecen < (bozuk >= 8 ? 5000u : 250u)) return;
  sonMs = ms;

  uint8_t durum, a[2];
  bool tamam = oku(0x0B, &durum, 1) && oku(0x0C, a, 2);
  if (!tamam) {
    if (bozuk < 8) bozuk++;             // tek tük kaçan okuma telsiz paraziti olabilir
    if (bozuk < 8) return;
  } else bozuk = 0;
  if (!tamam || !(durum & 0x20)) {
    yon = Yon();
    yon.hata = tamam ? YON_MIKNATIS_YOK : YON_KOPUK;
    ilk = true; takiliMs = 0;
    return;
  }

  ham = ((a[0] & 0x0F) << 8) | a[1];
  float d = hamDerece(ham);
  if (kuzey != AYARSIZ) d = sar(d - hamDerece(kuzey));
  yon.anlik = (int)(d + 0.5f) % 360;

  float r = d * PI / 180, pay = ilk ? 1 : 1 - expf(-(float)gecen / (YON_ORTALAMA_SN * 1000.0f));
  ox += (cosf(r) - ox) * pay;
  oy += (sinf(r) - oy) * pay;
  ilk = false;
  yon.derece = sar(atan2f(oy, ox) * 180 / PI);
  yon.degisken = ox * ox + oy * oy < 0.25f;

  // Pervane dönerken ok saatlerce kıpırdamıyorsa donmuş ya da sıkışmıştır
  bool esiyor = rzg.ort >= YON_EN_AZ_RUZGAR;
  int fark = abs((int)ham - (int)hareketHam);
  if (fark > 23 && fark < 4096 - 23) { hareketHam = ham; takiliMs = 0; }      // 2 derece
  else if (esiyor && takiliMs < YON_TAKILI_SAAT * 3600000UL) takiliMs += gecen;

  yon.hata = kuzey == AYARSIZ ? YON_AYARSIZ : takiliMs >= YON_TAKILI_SAAT * 3600000UL ? YON_TAKILI : YON_TAMAM;
  // Rüzgâr yokken ok son baktığı yerde kalır, o yön bir şey anlatmaz
  yon.var = yon.hata == YON_TAMAM && esiyor;
}
