#include <Arduino.h>
#include "ayarlar.h"
#include "ruzgar.h"

Ruzgar rzg;
static volatile uint32_t darbe = 0, sonDarbeUs = 0;

struct Ornek { uint32_t ms, n; };
static const uint8_t KISA = 13, UZUN = 21;       // 13 x 250 ms = 3 s, 21 x 3 s = 60 s
static const uint8_t DILIM = SEVIYE_TUT_DK * 6;  // 10 saniyelik dilimler
static const uint32_t PARAZIT_TUT_MS = 70000;    // 1 dakikalık ortalama da temizlensin
static Ornek kisa[KISA], uzun[UZUN];
static uint8_t kisaN = 0, uzunN = 0, dilimI = 0;
static float dilim[DILIM], blok = 0, oncekiBlok = 0;
static uint32_t dilimMs = 0, blokMs = 0, saniyeMs = 0, sonSayi = 0, parazitMs = 0;
static bool parazit = false;

// Ekran çizilirken ya da SD karta yazılırken de sayar, ana döngüyü beklemez
static void IRAM_ATTR darbeGeldi() {
  uint32_t t = micros();
  if (t - sonDarbeUs < DARBE_EN_AZ_US) return;          // sıçrama
  if (digitalRead(PIN_PERVANE) != LOW) return;          // çok kısa iğne: telsiz paraziti
  sonDarbeUs = t;
  darbe = darbe + 1;
}

float ruzgarKmsa(float turSn) { return turSn * 2 * 3.14159265f * KEPCE_R_MM / 1000 * KEPCE_K * 3.6f; }

Seviye seviyeBul(float v) {
  return isnan(v) ? SEV_BILINMIYOR : v >= SEVIYE_FIRTINA ? SEV_FIRTINA : v >= SEVIYE_TEHLIKE ? SEV_TEHLIKE : v >= SEVIYE_DIKKAT ? SEV_DIKKAT : SEV_SAKIN;
}

const char* seviyeAdi(Seviye s) {
  static const char* ad[] = {"sakin", "dikkat", "tehlike", "firtina", "bilinmiyor"};
  return ad[s];
}

uint32_t ruzgarDarbe() { return darbe; }

void ruzgarBasla() {
  uint32_t ms = millis();
  rzg = Ruzgar();
  kisaN = uzunN = dilimI = 0; blok = oncekiBlok = 0; parazit = false;
  for (float& d : dilim) d = 0;
  darbe = 0; sonSayi = 0;
  dilimMs = blokMs = saniyeMs = ms;
  pinMode(PIN_PERVANE, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_PERVANE), darbeGeldi, FALLING);
}

// Yeni örneği ekler, dizideki en eski örnekten bu yana olan hızı verir
static float ekle(Ornek* o, uint8_t& n, uint8_t en, uint32_t ms, uint32_t sayi) {
  if (n == en) { memmove(o, o + 1, (en - 1) * sizeof *o); n--; }
  o[n++] = {ms, sayi};
  uint32_t sure = ms - o[0].ms;
  if (!sure) return 0;
  return ruzgarKmsa((sayi - o[0].n) / (float)MIKNATIS * 1000 / (sure < 3000 ? 3000 : sure));
}

void ruzgarIsle(uint32_t ms) {
  if (kisaN && ms - kisa[kisaN - 1].ms < 250) return;
  uint32_t sayi = darbe;
  float hamle = ekle(kisa, kisaN, KISA, ms, sayi);
  static float ort = 0;
  if (!uzunN || ms - uzun[uzunN - 1].ms >= 3000) ort = ekle(uzun, uzunN, UZUN, ms, sayi);

  if (sayi != sonSayi) { sonSayi = sayi; rzg.durgunSn = 0; saniyeMs = ms; }
  else if (ms - saniyeMs >= 1000) { uint32_t s = (ms - saniyeMs) / 1000; rzg.durgunSn += s; saniyeMs += s * 1000; }

  if (hamle > RUZGAR_EN_COK) {
    parazit = true; parazitMs = ms;
    // Sayı büyürken yazılanlar da sahte
    dilim[dilimI] = dilim[(dilimI + DILIM - 1) % DILIM] = 0; blok = oncekiBlok = 0;
  } else if (parazit && ms - parazitMs >= PARAZIT_TUT_MS) parazit = false;
  bool temiz = !(parazit && ms - parazitMs < 4000);     // parazitten sonraki pencere de kirlidir

  if (ms - dilimMs >= 10000) { dilimMs = ms; dilimI = (dilimI + 1) % DILIM; dilim[dilimI] = 0; }
  if (temiz && hamle > dilim[dilimI]) dilim[dilimI] = hamle;
  if (ms - blokMs >= 4000) { blokMs = ms; rzg.kesinHamle = parazit ? NAN : oncekiBlok; oncekiBlok = blok; blok = 0; }
  if (temiz && hamle > blok) blok = hamle;

  float en = 0;
  for (float d : dilim) if (d > en) en = d;
  rzg.hata = parazit ? RZG_PARAZIT : rzg.durgunSn >= DONMEZSE_SAAT * 3600UL ? RZG_DONMUYOR : RZG_TAMAM;
  rzg.hamle = parazit ? NAN : hamle;
  rzg.ort = parazit ? NAN : ort;
  rzg.enHamle = parazit ? NAN : en;
  if (parazit) rzg.kesinHamle = NAN;
  rzg.seviye = seviyeBul(rzg.enHamle);
}
