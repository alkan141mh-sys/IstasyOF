#include <Arduino.h>
#include "ayarlar.h"
#include "isitici.h"

Isitici isi;
static bool duraklat = false, cezali = false;
static uint32_t sonOlcum = 0, tamGucBasi = 0, cezaBasi = 0;
static bool ilkOlcum = true, tamGuc = false;
static float tamGucC = 0;

float ntcSicaklik(float mv) {
  float r = NTC_SERI * mv / (NTC_BESLEME - mv);
  return 1.0f / (1.0f / 298.15f + logf(r / 10000.0f) / NTC_BETA) - 273.15f;
}

float isiGuc(float camC, float hedef) {
  float g = (hedef - camC) / ISI_BANT;
  return g < 0 ? 0 : g > 1 ? 1 : g;
}

const char* isiHataAdi(IsiHata h) {
  switch (h) {
    case ISI_NTC_KOPUK: return "ntc_kopuk";
    case ISI_NTC_KISA:  return "ntc_kisa";
    case ISI_ISINMIYOR: return "isinmiyor";
    case ISI_ASIRI:     return "asiri_sicak";
    default:            return "";
  }
}

void isiticiBaslat() {
  digitalWrite(PIN_ISITICI, LOW);
  pinMode(PIN_ISITICI, OUTPUT);
  digitalWrite(PIN_ISITICI, LOW);
  isi = Isitici();
  isi.hedef = ISI_HEDEF;
  duraklat = cezali = tamGuc = false;
  ilkOlcum = true;
}

void isiticiDuraklat(bool d) {
  duraklat = d;
  if (d) digitalWrite(PIN_ISITICI, LOW);
}

static void olcVeKarar(uint32_t ms) {
  float mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_NTC);
  mv /= 8;
  isi.guc = 0;
  if (mv > 3080 || mv < 150) {        // sıcaklığı bilmeden ısıtma
    isi.camC = NAN;
    isi.hata = mv > 3080 ? ISI_NTC_KOPUK : ISI_NTC_KISA;
    tamGuc = false;
    return;
  }
  isi.camC = ntcSicaklik(mv);
  if (isi.camC >= ISI_KES || (isi.hata == ISI_ASIRI && isi.camC > ISI_DON)) {
    isi.hata = ISI_ASIRI;
    tamGuc = false;
    return;
  }
  if (cezali) {                       // NTC camdan ayrılmış ya da ısıtıcı kopmuş olabilir
    isi.hata = ISI_ISINMIYOR;
    if (ms - cezaBasi < ISI_CEZA_MS) return;
    cezali = false;
  }
  isi.hata = ISI_TAMAM;
  if (!isi.oto) { tamGuc = false; return; }
  isi.guc = isiGuc(isi.camC, isi.hedef);
  if (isi.guc < 1) { tamGuc = false; return; }
  if (!tamGuc) { tamGuc = true; tamGucBasi = ms; tamGucC = isi.camC; return; }
  if (isi.camC - tamGucC >= ISI_EN_AZ_ARTIS) {   // ısınıyor: kontrol tamam, baştan sayma
    tamGucBasi = ms;
    tamGucC = -1000;
  } else if (ms - tamGucBasi >= ISI_DENEME_MS) {
    cezali = true; cezaBasi = ms; tamGuc = false;
    isi.guc = 0; isi.hata = ISI_ISINMIYOR;
  }
}

void isiticiAdim(uint32_t ms) {
  if (ilkOlcum || ms - sonOlcum >= 1000) { ilkOlcum = false; sonOlcum = ms; olcVeKarar(ms); }
  bool yak = !duraklat && isi.guc > 0 && (ms % ISI_PENCERE_MS) < (uint32_t)(isi.guc * ISI_PENCERE_MS);
  digitalWrite(PIN_ISITICI, yak ? HIGH : LOW);
}
