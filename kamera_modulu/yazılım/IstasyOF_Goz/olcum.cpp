#include <Arduino.h>
#include "ayarlar.h"
#include "olcum.h"

OlcumDurum olcDurum = OLC_BOS;
Istek sonIstek;
const char* olcSil = "istenmedi";
Foto foto[2];
uint8_t fotoSayisi = 0;
static uint32_t sifir = 0, siradaki = 0;

const char* olcDurumAdi() {
  static const char* ad[] = {"bos", "siliyor", "cekiyor", "bekliyor"};
  return ad[olcDurum];
}

void olcumBaslat() { olcDurum = OLC_BOS; sonIstek = Istek(); fotoSayisi = 0; olcSil = "istenmedi"; }

bool olcumIste(const Istek& i) {
  if (i.no && i.no == sonIstek.no) return true;
  if (olcDurum != OLC_BOS || silecekMesgul()) return false;
  sonIstek = i;
  if (sonIstek.bekle > 30) sonIstek.bekle = 30;
  fotoSayisi = 0; olcSil = "istenmedi";
  if (i.sil) {
    SilSonuc s = silecekSil(false);
    olcSil = silSonucAdi(s);
    if (s == SIL_OLDU) { olcDurum = OLC_SILIYOR; return true; }
  }
  olcDurum = OLC_CEKIYOR;
  sifir = millis();
  siradaki = sifir + 300;
  return true;
}

static void cek(uint32_t ms, char tur) {
  Foto& f = foto[fotoSayisi];
  if (!kameraCek(f)) return;
  f.ms = ms - sifir; f.tur = tur;
  fotoSayisi++;
}

void olcumAdim(uint32_t ms) {
  switch (olcDurum) {
    case OLC_SILIYOR:
      if (silecekMesgul()) return;
      sifir = ms; siradaki = ms + 300; olcDurum = OLC_CEKIYOR;
      return;
    case OLC_CEKIYOR:
      if ((int32_t)(ms - siradaki) < 0) return;
      cek(ms, 'b');
      siradaki = sifir + sonIstek.bekle * 1000UL;
      olcDurum = sonIstek.bekle ? OLC_BEKLIYOR : OLC_BOS;
      return;
    case OLC_BEKLIYOR:
      if ((int32_t)(ms - siradaki) < 0) return;
      cek(ms, 'y');
      olcDurum = OLC_BOS;
      return;
    default: return;
  }
}
