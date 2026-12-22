#include "bme280.h"

bool bmeKatsayiCoz(const uint8_t* v, const uint8_t* h, BmeKatsayi& k) {
  auto u = [&](int i) { return (uint16_t)(v[i] | v[i + 1] << 8); };
  k.T1 = u(0); k.T2 = u(2); k.T3 = u(4);
  k.P1 = u(6); k.P2 = u(8); k.P3 = u(10); k.P4 = u(12); k.P5 = u(14);
  k.P6 = u(16); k.P7 = u(18); k.P8 = u(20); k.P9 = u(22);
  k.H1 = v[25]; k.H2 = 0; k.H3 = 0; k.H4 = k.H5 = 0; k.H6 = 0;
  if (h) {
    k.H2 = (int16_t)(h[0] | h[1] << 8); k.H3 = h[2];
    k.H4 = (int16_t)((int8_t)h[3] * 16 | (h[4] & 0x0F));          // 12 bit, işaretli
    k.H5 = (int16_t)((int8_t)h[5] * 16 | h[4] >> 4);
    k.H6 = (int8_t)h[6];
  }
  // Kopuk hat 0x00 ya da 0xFF okutur: bunlarla hesap yapma
  return k.T1 != 0 && k.T1 != 0xFFFF && k.P1 != 0 && k.P1 != 0xFFFF;
}

BmeOlcum bmeCevir(const BmeKatsayi& k, int32_t T, int32_t P, int32_t N, bool nemVar) {
  BmeOlcum o;
  if (T == 0x80000 || T == 0) return o;                           // ölçüm yapılmamış
  double a = (T / 16384.0 - k.T1 / 1024.0) * k.T2;
  double b = T / 131072.0 - k.T1 / 8192.0;
  double ince = a + b * b * k.T3;
  o.sicaklik = ince / 5120.0;

  if (P != 0x80000 && P != 0) {
    double x = ince / 2 - 64000, y = x * x * k.P6 / 32768;
    y = (y + x * k.P5 * 2) / 4 + k.P4 * 65536.0;
    x = (k.P3 * x * x / 524288 + k.P2 * x) / 524288;
    x = (1 + x / 32768) * k.P1;
    if (x != 0) {
      double p = (1048576.0 - P - y / 4096) * 6250 / x;
      p += (k.P9 * p * p / 2147483648.0 + p * k.P8 / 32768 + k.P7) / 16;
      o.basinc = p / 100;
    }
  }
  if (nemVar && N != 0x8000 && N != 0) {
    double h = ince - 76800;
    h = (N - (k.H4 * 64.0 + k.H5 / 16384.0 * h)) *
        (k.H2 / 65536.0 * (1 + k.H6 / 67108864.0 * h * (1 + k.H3 / 67108864.0 * h)));
    h *= 1 - k.H1 * h / 524288;
    o.nem = h < 0 ? 0 : h > 100 ? 100 : h;
  }
  return o;
}

BmeOlcum bmeCoz(const BmeKatsayi& k, const uint8_t* v, bool nemVar) {
  int32_t P = (int32_t)v[0] << 12 | v[1] << 4 | v[2] >> 4, T = (int32_t)v[3] << 12 | v[4] << 4 | v[5] >> 4;
  if (T == 0xFFFFF || P == 0xFFFFF) return BmeOlcum();            // hat koptu
  return bmeCevir(k, T, P, v[6] << 8 | v[7], nemVar);
}
