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

// Aynı döngüde rüzgâr da sertleşir: sakin, dikkat, tehlike ve geri
Ruzgar demoRuzgar(uint32_t sn) {
  float f = fmodf(sn, 360) / 360, sert = expf(-powf((f - 0.35f) / 0.13f, 2));
  Ruzgar r;
  r.ort = 16 + 32 * sert + 2 * sinf(sn * 0.05f);
  r.hamle = r.ort + 6 + 5 * sinf(sn * 0.4f);
  r.enHamle = r.kesinHamle = r.ort * 1.5f;
  r.seviye = seviyeBul(r.enHamle);
  return r;
}
