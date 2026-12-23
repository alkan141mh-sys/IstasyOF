#include <Arduino.h>
#include "ayarlar.h"
#include "ruzgar.h"

Ruzgar rzg;
static volatile uint32_t darbe = 0, sonDarbeUs = 0;

struct Ornek { uint32_t ms, n; };
static const uint8_t KISA = 13, UZUN = 21;     // 13 x 250 ms = 3 s, 21 x 3 s = 60 s
static const uint8_t DILIM = SEVIYE_TUT_DK * 6;  // 10 saniyelik dilimler
static Ornek kisa[KISA], uzun[UZUN];
static uint8_t kisaN = 0, uzunN = 0, dilimI = 0;
static float dilim[DILIM];
static uint32_t dilimMs = 0, saniyeMs = 0, sonSayi = 0, parazitMs = 0;
static bool parazit = false;

// Fotoğraf çekilirken ya da silecek çalışırken de sayar, ana döngüyü beklemez.
static void IRAM_ATTR darbeGeldi() {
  uint32_t t = micros();
  if (t - sonDarbeUs < DARBE_EN_AZ_US) return;          // sıçrama
  if (digitalRead(PIN_PERVANE) != LOW) return;          // çok kısa iğne: telsiz paraziti
  sonDarbeUs = t;
  darbe = darbe + 1;
}

float ruzgarKmsa(float turSn) { return turSn * 2 * PI * KEPCE_R_MM / 1000 * KEPCE_K * 3.6f; }

Seviye seviyeBul(float v) {
  return v >= SEVIYE_FIRTINA ? SEV_FIRTINA : v >= SEVIYE_TEHLIKE ? SEV_TEHLIKE : v >= SEVIYE_DIKKAT ? SEV_DIKKAT : SEV_SAKIN;
}

const char* seviyeAdi(Seviye s) {
  static const char* ad[] = {"sakin", "dikkat", "tehlike", "firtina", "bilinmiyor"};
  return ad[s];
}

const char* ruzgarHataAdi(RuzgarHata h) { return h == RZG_DONMUYOR ? "donmuyor" : h == RZG_PARAZIT ? "parazit" : ""; }

void ruzgarBaslat() {
  uint32_t ms = millis();
  rzg = Ruzgar();
  kisaN = uzunN = dilimI = 0;
  for (float& d : dilim) d = 0;
  dilimMs = saniyeMs = ms;
  sonSayi = darbe;
  parazit = false;
  pinMode(PIN_PERVANE, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_PERVANE), darbeGeldi, FALLING);
}

// Yeni örneği ekler, dizideki en eski örnekten bu yana olan hızı verir
static float ekle(Ornek* o, uint8_t& n, uint8_t en, uint32_t ms, uint32_t sayi, uint32_t enAzMs) {
  if (n == en) { memmove(o, o + 1, (en - 1) * sizeof *o); n--; }
  o[n++] = {ms, sayi};
  uint32_t sure = ms - o[0].ms;
  if (!sure) return 0;
  return ruzgarKmsa((sayi - o[0].n) / (float)MIKNATIS * 1000 / (sure < enAzMs ? enAzMs : sure));
}

void ruzgarAdim(uint32_t ms) {
  if (kisaN && ms - kisa[kisaN - 1].ms < 250) return;
  uint32_t sayi = darbe;
  rzg.hamle = ekle(kisa, kisaN, KISA, ms, sayi, 3000);
  if (!uzunN || ms - uzun[uzunN - 1].ms >= 3000) rzg.ort = ekle(uzun, uzunN, UZUN, ms, sayi, 3000);

  if (sayi != sonSayi) { sonSayi = sayi; rzg.durgunSn = 0; saniyeMs = ms; }
  else if (ms - saniyeMs >= 1000) { rzg.durgunSn += (ms - saniyeMs) / 1000; saniyeMs += (ms - saniyeMs) / 1000 * 1000; }

  if (rzg.hamle > RUZGAR_EN_COK) {
    parazit = true; parazitMs = ms;
    dilim[dilimI] = dilim[(dilimI + DILIM - 1) % DILIM] = 0;      // sayı büyürken yazılanlar da sahte
  }
  else if (parazit && ms - parazitMs >= 60000) parazit = false;

  if (ms - dilimMs >= 10000) { dilimMs = ms; dilimI = (dilimI + 1) % DILIM; dilim[dilimI] = 0; }
  // Parazitten sonraki 4 saniyelik pencere de kirlidir
  if (!(parazit && ms - parazitMs < 4000) && rzg.hamle > dilim[dilimI]) dilim[dilimI] = rzg.hamle;
  rzg.enHamle = 0;
  for (float d : dilim) if (d > rzg.enHamle) rzg.enHamle = d;

  rzg.hata = parazit ? RZG_PARAZIT : rzg.durgunSn >= DONMEZSE_SAAT * 3600UL ? RZG_DONMUYOR : RZG_TAMAM;
  rzg.seviye = parazit ? SEV_BILINMIYOR : seviyeBul(rzg.enHamle);
}
