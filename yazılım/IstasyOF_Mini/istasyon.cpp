#include "istasyon.h"
#include "ayarlar.h"
#include "hesap.h"
#include <string.h>

static float enAz(float a, float b) { return isnan(a) || b < a ? b : a; }
static float enCok(float a, float b) { return isnan(a) || b > a ? b : a; }

void Istasyon::olcum(Kanal k, float v, uint32_t ms) {
  static const float ALT[KANAL_SAYISI] = {-40, 0, 500}, UST[KANAL_SAYISI] = {65, 100, 1100};
  if (isnan(v) || v < ALT[k] || v > UST[k]) { d.hataSayisi++; return; }
  son[k] = v; sonMs[k] = ms; geldi[k] = true;
}

void Istasyon::pervaneAyarla(bool var) {
  d.pervaneVar = var;
  if (!var) { d.ruzgar = Ruzgar(); d.hamleGun = hamle10 = NAN; }
}

void Istasyon::rakimAyarla(float metre) {
  for (int i = 0; i < d.gecmisAdet; i++) {
    GecmisNokta& g = d.gecmis[i];
    g.basinc *= denizSeviyesi(1, metre, g.sicaklik) / denizSeviyesi(1, d.rakim, g.sicaklik);
  }
  d.rakim = metre; d.rakimAyarli = true;
}

void Istasyon::gunIsle(const Zaman& yerel) {
  if (!yerel.gecerli) return;
  if (bekleyenVar) {                                  // elektrik kesintisinden dönüş
    const Kalici& b = bekleyen;
    if (b.gunNo == yerel.gunNo) {
      if (!isnan(b.tEnAz)) { d.sicaklikEnAz = enAz(d.sicaklikEnAz, b.tEnAz); d.sicaklikEnCok = enCok(d.sicaklikEnCok, b.tEnCok); }
      if (!isnan(b.nEnAz)) { d.nemEnAz = enAz(d.nemEnAz, b.nEnAz); d.nemEnCok = enCok(d.nemEnCok, b.nEnCok); }
      if (d.pervaneVar && !isnan(b.hamle)) d.hamleGun = enCok(d.hamleGun, b.hamle);
      d.dunEnAz = b.dunEnAz; d.dunEnCok = b.dunEnCok;
    } else if (b.gunNo + 1 == yerel.gunNo) { d.dunEnAz = b.tEnAz; d.dunEnCok = b.tEnCok; }
    bekleyenVar = false; gun = yerel.gunNo; gunVar = true;
  }
  if (gunVar && gun != yerel.gunNo) {                 // gece yarısı: bugün, dün olur
    bool ertesi = yerel.gunNo == gun + 1;
    d.dunEnAz = ertesi ? d.sicaklikEnAz : NAN; d.dunEnCok = ertesi ? d.sicaklikEnCok : NAN;
    d.sicaklikEnAz = d.sicaklikEnCok = d.nemEnAz = d.nemEnCok = d.hamleGun = NAN;
  }
  gun = yerel.gunNo; gunVar = true;
}

void Istasyon::saniye(uint32_t ms, const Zaman& yerel, const Zaman& utc) {
  sn++; d.zaman = yerel; d.utc = utc;
  const uint32_t sure = SENSOR_PERIYOT_SN * 3000u + 5000u;        // üç okuma kaçarsa "yok"
  for (int k = 0; k < KANAL_SAYISI; k++) d.kanalVar[k] = geldi[k] && ms - sonMs[k] < sure;
  d.sicaklik = d.kanalVar[SICAKLIK] ? son[SICAKLIK] : NAN;
  d.nem = d.kanalVar[NEM] ? son[NEM] : NAN;
  d.basincYerel = d.kanalVar[BASINC] ? son[BASINC] : NAN;
  d.basincDeniz = denizSeviyesi(d.basincYerel, d.rakim, d.sicaklik);
  d.cig = cigNoktasi(d.sicaklik, d.nem);

  gunIsle(yerel);
  if (!isnan(d.sicaklik)) { d.sicaklikEnAz = enAz(d.sicaklikEnAz, d.sicaklik); d.sicaklikEnCok = enCok(d.sicaklikEnCok, d.sicaklik); }
  if (!isnan(d.nem)) { d.nemEnAz = enAz(d.nemEnAz, d.nem); d.nemEnCok = enCok(d.nemEnCok, d.nem); }

  if (!isnan(d.ruzgar.kesinHamle)) { d.hamleGun = enCok(d.hamleGun, d.ruzgar.kesinHamle); hamle10 = enCok(hamle10, d.ruzgar.kesinHamle); }

  if (sn == 30 || sn % 600 == 0) {
    if (d.gecmisAdet == GECMIS) { memmove(d.gecmis, d.gecmis + 1, (GECMIS - 1) * sizeof(GecmisNokta)); d.gecmisAdet--; }
    d.gecmis[d.gecmisAdet++] = {d.sicaklik, d.nem, d.basincDeniz, hamle10}; hamle10 = NAN;
  }
  d.basincEgilim = NAN;
  if (d.gecmisAdet > 18 && !isnan(d.basincDeniz)) {
    float eski = d.gecmis[d.gecmisAdet - 19].basinc;
    if (!isnan(eski)) d.basincEgilim = d.basincDeniz - eski;
  }
  uyarilar();
}

void Istasyon::uyarilar() {
  bool* u = d.uyari;
  u[U_FIRTINA] = d.ruzgar.seviye == SEV_FIRTINA;
  u[U_TEHLIKE] = d.ruzgar.seviye == SEV_TEHLIKE;
  u[U_RUZGAR] = d.ruzgar.seviye == SEV_DIKKAT;
  u[U_PARAZIT] = d.ruzgar.hata == RZG_PARAZIT;
  u[U_DONMUYOR] = d.ruzgar.hata == RZG_DONMUYOR;
  u[U_BUZ] = d.sicaklik <= UYARI_BUZ_SICAKLIK && d.nem >= UYARI_BUZ_NEM;
  u[U_BASINC] = d.basincEgilim <= UYARI_BASINC_3SAAT;
  bool bmp = d.sensor == SENSOR_BMP280 && !d.demo;
  bool eksik = !d.kanalVar[SICAKLIK] || !d.kanalVar[BASINC] || (!d.kanalVar[NEM] && !bmp);
  u[U_SENSOR] = eksik && sn > 15;                     // açılışta sensöre süre tanı
  u[U_BMP] = bmp;
  u[U_SD] = !d.sdVar && !d.demo;
  u[U_SAAT] = !d.zaman.gecerli;
}

Kalici Istasyon::kalici() const {
  Kalici k; k.gunNo = gunVar ? gun : 0;
  k.tEnAz = d.sicaklikEnAz; k.tEnCok = d.sicaklikEnCok; k.nEnAz = d.nemEnAz; k.nEnCok = d.nemEnCok;
  k.dunEnAz = d.dunEnAz; k.dunEnCok = d.dunEnCok; k.hamle = d.hamleGun;
  return k;
}

// Demo açılınca grafikler boş durmasın diye uydurma bir gün
void Istasyon::demoGecmisi() {
  for (int i = 0; i < GECMIS - 1; i++) {
    float s = i / 6.0f, gunduz = cosf((s - 4) * 0.2618f), f = expf(-powf((s - 24) / 5.0f, 2));
    d.gecmis[i] = {6.5f - 3.5f * gunduz + 0.2f * sinf(i * 1.7f), 72 + 12 * gunduz + sinf(i * 0.9f), 1021 - 5 * f + 0.15f * sinf(i * 0.5f),
                   22 + 24 * f + 5 * sinf(i * 1.3f) + 3 * sinf(i * 0.37f)};
  }
  d.gecmisAdet = GECMIS - 1;
  d.sicaklikEnAz = 2.8f; d.sicaklikEnCok = 10.2f; d.nemEnAz = 59; d.nemEnCok = 85; d.dunEnAz = 4.1f; d.dunEnCok = 11.6f; d.hamleGun = 53;
}
