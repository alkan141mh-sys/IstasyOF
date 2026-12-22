#include "demo.h"
// 6 dakikalık döngü: soğuk ve nemli bir hava kütlesi gelir, buzlanma sınırını geçer, gider
float demoDeger(Kanal k, uint32_t sn) {
  float f = fmodf(sn, 360) / 360, soguk = expf(-powf((f - 0.55f) / 0.16f, 2));
  float ses = sinf(sn * 0.083f) * 0.6f + sinf(sn * 0.031f + 1) * 0.4f;
  switch (k) {
    case SICAKLIK: return 5.6f - 5.8f * soguk + 0.1f * ses;
    case NEM: return 76 + 18 * soguk + ses;
    default: return 1016.2f - 1.2f * soguk;
  }
}
