#include "demo.h"
// 6 dakikalık döngü: sakin hava, artan rüzgâr, sağanak, tekrar sakin
float demoDeger(Kanal k, uint32_t sn) {
  float f = fmodf(sn, 360) / 360, firtina = expf(-powf((f - 0.55f) / 0.14f, 2));
  float ses = sinf(sn * 0.83f) * 0.5f + sinf(sn * 0.31f + 1) * 0.35f + sinf(sn * 2.1f) * 0.15f;
  switch (k) {
    case RUZGAR_HIZI: return fmaxf(0, 3.2f + 13 * firtina + ses * (1 + 4 * firtina));
    case RUZGAR_YONU: return fmodf(305 + 25 * firtina + ses * 12 + 360, 360);
    case YAGMUR: {                                       // artan toplam, 0,2 mm adımlarla
      float top = 0; int tur = sn / 360;
      top = tur * 2.4f + 2.4f / (1 + expf(-(f - 0.58f) * 30));
      return floorf(top / 0.2f) * 0.2f;
    }
    case SICAKLIK: return 12.4f - 2.2f * firtina + 0.1f * ses;
    case NEM: return 71 + 20 * firtina + ses;
    default: return 1017.5f - 1.5f * firtina;
  }
}
