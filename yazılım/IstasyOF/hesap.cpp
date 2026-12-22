#include "hesap.h"

float cigNoktasi(float t, float nem) {
  if (isnan(t) || isnan(nem) || nem < 1) return NAN;
  const float a = 17.62f, b = 243.12f;                 // Magnus katsayıları
  float g = logf(nem / 100.0f) + a * t / (b + t);
  return b * g / (a - g);
}

float denizSeviyesi(float p, float h, float t) {
  if (isnan(p)) return NAN;
  if (isnan(t)) t = 15;
  return p * powf(1 - 0.0065f * h / (t + 0.0065f * h + 273.15f), -5.257f);
}

const char* yonAdi(float d) {
  static const char* ad[16] = {"K","KKD","KD","DKD","D","DGD","GD","GGD",
                               "G","GGB","GB","BGB","B","BKB","KB","KKB"};
  if (isnan(d)) return "-";
  return ad[((int)floorf(d / 22.5f + 0.5f)) & 15];
}

int beaufort(float v) {
  static const float ust[12] = {1, 6, 12, 20, 29, 39, 50, 62, 75, 89, 103, 118};
  if (isnan(v)) return 0;
  int b = 0;
  while (b < 12 && v >= ust[b]) b++;
  return b;
}

const char* beaufortAdi(int b) {
  static const char* ad[13] = {"Sakin","Esinti","Hafif","Tatlı","Orta","Sert","Kuvvetli",
    "Fırtınamsı","Fırtına","Kuvvetli fırtına","Tam fırtına","Çok şiddetli","Orkan"};
  return ad[b < 0 ? 0 : b > 12 ? 12 : b];
}

uint32_t gunSayisi(int y, int a, int g) {
  y -= a <= 2;
  int c = y / 400; unsigned yc = y - c * 400;
  unsigned gy = (153 * (a + (a > 2 ? -3 : 9)) + 2) / 5 + g - 1;
  return c * 146097 + (yc * 365 + yc / 4 - yc / 100 + gy) - 719468;
}

Zaman zamanYap(int64_t s) {
  Zaman z; z.gecerli = true;
  z.gunNo = s / 86400; int k = s % 86400;
  z.saat = k / 3600; z.dk = k / 60 % 60; z.sn = k % 60;
  uint32_t n = z.gunNo + 719468, c = n / 146097, o = n - c * 146097;
  uint32_t y = (o - o / 1460 + o / 36524 - o / 146096) / 365;
  uint32_t gy = o - (365 * y + y / 4 - y / 100), m = (5 * gy + 2) / 153;
  z.gun = gy - (153 * m + 2) / 5 + 1; z.ay = m < 10 ? m + 3 : m - 9;
  z.yil = y + c * 400 + (z.ay <= 2);
  return z;
}

int64_t saniyeYap(const Zaman& z) {
  return (int64_t)gunSayisi(z.yil, z.ay, z.gun) * 86400 + z.saat * 3600 + z.dk * 60 + z.sn;
}

bool tarihDogru(int y, int a, int g, int s, int d, int sn) {
  if (y < 2024 || y > 2099 || a < 1 || a > 12 || g < 1 || g > 31) return false;
  if (s < 0 || s > 23 || d < 0 || d > 59 || sn < 0 || sn > 59) return false;
  Zaman z = zamanYap((int64_t)gunSayisi(y, a, g) * 86400);
  return z.gun == g && z.ay == a;                       // 31 Şubat gibi tarihleri eler
}
