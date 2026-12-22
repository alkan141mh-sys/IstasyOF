#include <Arduino.h>
#include <Wire.h>
#include "saat.h"
#include "hesap.h"
#include "ayarlar.h"

static const uint8_t DS = 0x68;
static int64_t temel = -1;           // temelMs anındaki yerel saniye; -1 = saat bilinmiyor
static uint32_t temelMs = 0, sonOkuma = 0;
static bool modul = false;

static uint8_t bcd(int v) { return v / 10 << 4 | v % 10; }
static int coz(uint8_t v) { return (v >> 4) * 10 + (v & 15); }

static bool oku() {
  uint8_t v[7];
  Wire.beginTransmission(DS); Wire.write(0x0F);
  modul = Wire.endTransmission() == 0;
  if (!modul || Wire.requestFrom((int)DS, 1) != 1) return false;
  if (Wire.read() & 0x80) return false;                  // pil bitmiş, saat durmuş
  Wire.beginTransmission(DS); Wire.write(0);
  if (Wire.endTransmission() || Wire.requestFrom((int)DS, 7) != 7) return false;
  for (auto& b : v) b = Wire.read();
  int sn = coz(v[0] & 0x7F), d = coz(v[1] & 0x7F), s = coz(v[2] & 0x3F);
  int g = coz(v[4] & 0x3F), a = coz(v[5] & 0x1F), y = 2000 + coz(v[6]);
  if (!tarihDogru(y, a, g, s, d, sn)) return false;
  temel = (int64_t)gunSayisi(y, a, g) * 86400 + s * 3600 + d * 60 + sn; temelMs = millis();
  return true;
}

void saatBasla() { Wire.begin(PIN_SDA, PIN_SCL); Wire.setTimeOut(50); oku(); }
bool saatModulVar() { return modul; }

void saatIsle() {
  if (millis() - sonOkuma < (modul ? 600000UL : 30000UL)) return;
  sonOkuma = millis(); oku();
}

static int64_t simdi() {
  uint32_t gecen = (millis() - temelMs) / 1000;
  if (gecen > 86400) { temel += gecen; temelMs += gecen * 1000; gecen = 0; }   // millis taşmasın
  return temel + gecen;
}
Zaman saatYerel() { return temel < 0 ? Zaman() : zamanYap(simdi()); }
Zaman saatUtc() { return temel < 0 ? Zaman() : zamanYap(simdi() - UTC_FARKI_SAAT * 3600); }

bool saatKur(int y, int a, int g, int s, int d, int sn) {
  temel = (int64_t)gunSayisi(y, a, g) * 86400 + s * 3600 + d * 60 + sn; temelMs = millis();
  int hafta = (gunSayisi(y, a, g) + 3) % 7 + 1;
  Wire.beginTransmission(DS); Wire.write(0);
  for (uint8_t b : {bcd(sn), bcd(d), bcd(s), (uint8_t)hafta, bcd(g), bcd(a), bcd(y - 2000)}) Wire.write(b);
  if (Wire.endTransmission()) { modul = false; return false; }
  Wire.beginTransmission(DS); Wire.write(0x0F); Wire.write(0x00);   // "saat durdu" işaretini sil
  modul = Wire.endTransmission() == 0;
  return modul;
}
