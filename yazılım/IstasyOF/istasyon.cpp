#include "istasyon.h"
#include "ayarlar.h"
#include "hesap.h"
#include <string.h>

static const uint16_t YOK = 0xFFFF;
static float enAz(float a, float b) { return isnan(a) || b < a ? b : a; }
static float enCok(float a, float b) { return isnan(a) || b > a ? b : a; }

void Istasyon::olcum(Kanal k, float v, uint32_t ms) {
  son[k] = v; sonMs[k] = ms; geldi[k] = true;
  if (k != YAGMUR) return;
  // Sensör, artan bir toplam verir. Yağış iki okuma arasındaki farktır.
  if (!isnan(sayac)) {
    float fark = v - sayac;
    if (fark < 0) {
      float tam = 65536.0f * SENSORLER[YAGMUR].carpan;         // sayaç başa sardıysa
      if (SENSORLER[YAGMUR].tur == U16 && sayac > tam * 0.98f && v < tam * 0.02f) fark += tam;
      else fark = v < 10 ? v : 0;                              // sensör yeniden başladı
    }
    // En şiddetli yağışta bile dakikada 10 mm'den fazlası gerçekçi değil
    float sinir = kesinti ? 100 : 2 + 10.0f * (ms - sayacMs) / 60000.0f;
    if (fark > 0.001f && fark <= sinir) {
      d.yagmurBugun += fark;
      // Kesintide yağanın saati bilinmez: şiddete ve saatlik grafiğe katılmaz
      if (!kesinti) { dakika[dakikaNo] += fark; d.saatlikYagmur[23] += fark; }
    }
  }
  sayac = v; sayacMs = ms; kesinti = false;
}

void Istasyon::geriYukle(const Kalici& k, const Zaman& simdi) {
  bekleyen = k; bekleyenVar = true;
  // Kapalıyken yağanı da say. Kesinti gece yarısını aştıysa hangi gün yağdığı bilinmez, bugüne yazılır.
  bool yakin = simdi.gecerli && (simdi.gunNo == k.gunNo || simdi.gunNo == k.gunNo + 1);
  if (yakin && !isnan(k.sayac)) { sayac = k.sayac; kesinti = true; }
}

void Istasyon::rakimAyarla(float metre) {
  for (int i = 0; i < d.gecmisAdet; i++) {
    GecmisNokta& g = d.gecmis[i];
    g.basinc *= denizSeviyesi(1, metre, g.sicaklik) / denizSeviyesi(1, d.rakim, g.sicaklik);
  }
  d.rakim = metre; d.rakimAyarli = true;
}

void Istasyon::onayla() {
  d.uyari[U_CANAK] = false;
  if (isnan(d.hamle10)) d.uyari[U_FIRTINA] = false;
}

void Istasyon::yagmurSifirla() {
  d.yagmurBugun = 0; memset(dakika, 0, sizeof dakika); memset(d.saatlikYagmur, 0, sizeof d.saatlikYagmur);
}

void Istasyon::ruzgar(uint32_t ms) {
  bool hv = geldi[RUZGAR_HIZI] && ms - sonMs[RUZGAR_HIZI] < 3000;
  bool av = geldi[RUZGAR_YONU] && ms - sonMs[RUZGAR_YONU] < 5000;
  hiz[bas] = hv ? (uint16_t)lroundf(son[RUZGAR_HIZI] * 100) : YOK;
  if (av) { float a = fmodf(son[RUZGAR_YONU] + d.kuzey + 720.0f, 360.0f); aci[bas] = (uint16_t)lroundf(a) % 360; }
  else aci[bas] = YOK;
  int simdi = bas;
  bas = (bas + 1) % PENCERE; if (dolu < PENCERE) dolu++;

  // Ortalama: son 10 dk. Hamle: aynı sürede 3 saniyelik ortalamaların en büyüğü.
  double top = 0, x = 0, y = 0; int n = 0; long uc = 0; int ucN = 0; float hamle = NAN;
  for (int i = 0; i < dolu; i++) {
    int j = (simdi - i + PENCERE) % PENCERE;
    if (hiz[j] == YOK) { uc = 0; ucN = 0; continue; }
    float v = hiz[j] / 100.0f; top += v; n++;
    uc += hiz[j]; if (++ucN > 3) { uc -= hiz[(j + 3) % PENCERE]; ucN = 3; }
    if (ucN == 3) hamle = enCok(hamle, uc / 300.0f);
    if (i == 2 && ucN == 3) d.ruzgarSimdi = uc / 300.0f * 3.6f;
    if (aci[j] != YOK) { float r = aci[j] * (float)M_PI / 180; x += v * sinf(r); y += v * cosf(r); }
  }
  if (!hv) d.ruzgarSimdi = NAN;
  bool yeter = n >= 60 || (n && n == dolu);          // veri çoğunlukla yoksa ortalama verme
  d.ruzgar10 = yeter ? top / n * 3.6f : NAN;
  d.hamle10 = yeter && !isnan(hamle) ? hamle * 3.6f : NAN;
  float boy = n ? sqrt(x * x + y * y) / n : 0;
  d.yon = yeter && boy > 0.3f ? fmodf(atan2(x, y) * 180 / M_PI + 360, 360) : NAN;
  d.yonSimdi = aci[simdi] == YOK ? NAN : aci[simdi];
  if (!isnan(d.hamle10) && hv) {                      // günün hamlesi: yalnız yeni 3 sn
    if (!isnan(d.ruzgarSimdi)) d.hamleGun = enCok(d.hamleGun, d.ruzgarSimdi);
  }
}

void Istasyon::yagis() {
  if (sn % 60 == 0) { dakikaNo = (dakikaNo + 1) % 60; dakika[dakikaNo] = 0; }
  if (sn % 3600 == 0) { memmove(d.saatlikYagmur, d.saatlikYagmur + 1, 23 * sizeof(float)); d.saatlikYagmur[23] = 0; }
  float s = 0, on = 0;
  for (int i = 0; i < 60; i++) s += dakika[i];
  for (int i = 0; i < 10; i++) on += dakika[(dakikaNo - i + 60) % 60];
  d.yagmurSaat = s; d.yagmurSiddet = on * 6;
}

void Istasyon::gecmiseEkle() {
  if (d.gecmisAdet == GECMIS) { memmove(d.gecmis, d.gecmis + 1, (GECMIS - 1) * sizeof(GecmisNokta)); d.gecmisAdet--; }
  d.gecmis[d.gecmisAdet++] = {d.sicaklik, d.basincDeniz, d.ruzgar10, d.hamle10};
}

void Istasyon::saniye(uint32_t ms, const Zaman& yerel, const Zaman& utc) {
  sn++; d.zaman = yerel; d.utc = utc;
  for (int k = 0; k < KANAL_SAYISI; k++) {
    uint32_t sure = SENSORLER[k].periyot * 3000u + 5000u;       // üç okuma kaçarsa "yok"
    d.kanalVar[k] = geldi[k] && ms - sonMs[k] < sure;
  }
  d.sicaklik = d.kanalVar[SICAKLIK] ? son[SICAKLIK] : NAN;
  d.nem = d.kanalVar[NEM] ? son[NEM] : NAN;
  d.basincYerel = d.kanalVar[BASINC] ? son[BASINC] : NAN;
  d.basincDeniz = denizSeviyesi(d.basincYerel, d.rakim, d.sicaklik);
  d.cig = cigNoktasi(d.sicaklik, d.nem);
  d.yagmurVar = d.kanalVar[YAGMUR];

  if (yerel.gecerli) {
    if (bekleyenVar) {                                // elektrik kesintisinden dönüş
      if (bekleyen.gunNo == yerel.gunNo) {
        d.yagmurBugun += bekleyen.yagmurBugun; d.yagmurDun = bekleyen.yagmurDun;
        if (!isnan(bekleyen.tEnAz)) { d.sicaklikEnAz = enAz(d.sicaklikEnAz, bekleyen.tEnAz);
                                      d.sicaklikEnCok = enCok(d.sicaklikEnCok, bekleyen.tEnCok); }
        if (!isnan(bekleyen.hamle)) d.hamleGun = enCok(d.hamleGun, bekleyen.hamle);
      } else if (bekleyen.gunNo + 1 == yerel.gunNo) d.yagmurDun = bekleyen.yagmurBugun;
      bekleyenVar = false; gun = yerel.gunNo; gunVar = true;
    }
    if (gunVar && gun != yerel.gunNo) {               // gece yarısı: günlük değerler sıfırlanır
      d.yagmurDun = yerel.gunNo == gun + 1 ? d.yagmurBugun : NAN;
      d.yagmurBugun = 0; d.sicaklikEnAz = d.sicaklikEnCok = d.hamleGun = NAN;
    }
    gun = yerel.gunNo; gunVar = true;
  }
  if (!isnan(d.sicaklik)) { d.sicaklikEnAz = enAz(d.sicaklikEnAz, d.sicaklik); d.sicaklikEnCok = enCok(d.sicaklikEnCok, d.sicaklik); }

  ruzgar(ms); yagis();
  if (sn == 30 || sn % 600 == 0) gecmiseEkle();
  d.basincEgilim = NAN;
  if (d.gecmisAdet > 18 && !isnan(d.basincDeniz)) {
    float eski = d.gecmis[d.gecmisAdet - 19].basinc;
    if (!isnan(eski)) d.basincEgilim = d.basincDeniz - eski;
  }
  uyarilar();
}

void Istasyon::uyarilar() {
  bool* u = d.uyari;
  bool firtina = !isnan(d.hamle10) && d.hamle10 >= UYARI_HAMLE_KMSA;
  if (u[U_FIRTINA] && !firtina && isnan(d.hamle10)) firtina = true;   // sensör sustuysa uyarıyı bırakma
  if (firtina) u[U_CANAK] = true;                     // fırtına geçse de onaylanana kadar kalır
  u[U_FIRTINA] = firtina;
  u[U_YAGMUR] = d.yagmurSiddet >= UYARI_YAGMUR_MMSA;
  u[U_BUZ] = d.sicaklik <= UYARI_BUZ_SICAKLIK && (d.nem >= UYARI_BUZ_NEM || d.yagmurSaat > 0);
  u[U_BASINC] = d.basincEgilim <= UYARI_BASINC_3SAAT;
  bool eksik = false;
  for (int k = 0; k < KANAL_SAYISI; k++) if (!d.kanalVar[k]) eksik = true;
  u[U_SENSOR] = eksik && sn > 15;                     // açılışta sensörlere süre tanı
  u[U_SD] = !d.sdVar && !d.demo;
  u[U_SAAT] = !d.zaman.gecerli;
}

Kalici Istasyon::kalici() const {
  Kalici k; k.gunNo = gunVar ? gun : 0; k.yagmurBugun = d.yagmurBugun; k.yagmurDun = d.yagmurDun;
  k.sayac = sayac; k.tEnAz = d.sicaklikEnAz; k.tEnCok = d.sicaklikEnCok; k.hamle = d.hamleGun;
  return k;
}

// Demo açılınca grafikler boş durmasın diye uydurma bir gün
void Istasyon::demoGecmisi() {
  for (int i = 0; i < GECMIS - 1; i++) {
    float s = i / 6.0f, f = expf(-powf((s - 15) / 3.0f, 2));
    d.gecmis[i] = {11 - 4 * cosf((s - 4) * 0.2618f) + 0.4f * sinf(i * 1.7f), 1019 - 7 * f + 0.06f * s + 0.2f * sinf(i * 0.5f),
                   7 + 22 * f + 2 * sinf(i * 0.9f), 13 + 40 * f + 4 * sinf(i * 1.3f)};
  }
  d.gecmisAdet = GECMIS - 1;
  const float y[24] = {0,0,0,0,0,0,0,0,0,0,0,0.2,0.6,1.8,4.2,3.4,2.0,0.8,0.2,0,0,0,0,0};
  memcpy(d.saatlikYagmur, y, sizeof y);
  d.yagmurBugun = 13.2f; d.yagmurDun = 1.4f; d.sicaklikEnAz = 6.8f; d.sicaklikEnCok = 15.1f; d.hamleGun = 53;
}
