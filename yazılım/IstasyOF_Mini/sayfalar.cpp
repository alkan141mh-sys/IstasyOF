#include "sayfalar.h"
#include "yazitipi.h"
#include <stdio.h>
#include <string.h>

static constexpr uint16_t ZEMIN = renk(12, 36, 43), PANEL = renk(20, 54, 66), CIZGI = renk(44, 86, 98);
static constexpr uint16_t BEYAZ = renk(255, 255, 255), SOLUK = renk(143, 208, 207), AMBER = renk(242, 163, 58);
static constexpr uint16_t KIRMIZI = renk(214, 62, 48), ACIK_KIRMIZI = renk(255, 122, 104), KOYU = renk(26, 20, 8), YESIL = renk(112, 200, 130);

const char* uyariMetni(Uyari u) {
  static const char* m[UYARI_SAYISI] = {
    "Fırtına: dışarı çıkma, antenden uzak dur",
    "Tehlikeli rüzgâr: antenin altında durma",
    "Buzlanma olabilir: antene yerden bak",
    "Basınç hızla düşüyor: hava bozabilir",
    "Kuvvetli rüzgâr",
    "Pervane sinyali bozuk: rüzgâr bilinmiyor",
    "Pervane 24 saattir dönmedi: kontrol et",
    "Sensörden yanıt yok: Durum sayfasına bak",
    "Takılan sensör BMP280: nem ölçemez",
    "SD kart yok: kayıt yapılmıyor",
    "Saat ayarlı değil"};
  return m[u];
}
Onem uyariOnemi(Uyari u) { return u <= U_TEHLIKE ? TEHLIKE : u <= U_DONMUYOR ? DIKKAT : BILGI; }
const char* sensorAdi(SensorTur t) {
  static const char* m[4] = {"YOK", "BME280", "BMP280 (nem yok)", "TANINMADI"};
  return m[t];
}

static bool sayfaVar(int s, const Durum& d) { return s != S_RUZGAR || d.pervaneVar; }
Sayfa sonrakiSayfa(Sayfa s, const Durum& d) {
  int n = s;
  do n = (n + 1) % SAYFA_SAYISI; while (!sayfaVar(n, d));
  return (Sayfa)n;
}

// 18.4 -> "18,4". Değer yoksa "–"
static const char* sayi(char* b, float v, int ondalik, const char* ek = "") {
  if (isnan(v)) { strcpy(b, "–"); return b; }
  if (ondalik == 0 && v > -0.5f && v < 0) v = 0;
  if (ondalik == 1 && v > -0.05f && v < 0) v = 0;
  snprintf(b, 24, "%.*f%s", ondalik, v, ek);
  for (char* p = b; *p; p++) if (*p == '.') *p = ',';
  return b;
}

static void baslik(Tuval& t, const Durum& d, const char* ad) {
  char b[40];
  int x = t.yazi(10, 20, ORTA, BEYAZ, ad);
  if (d.demo) { t.yuvarlakKutu(x + 8, 5, 44, 18, 4, AMBER); t.yazi(x + 30, 19, KUCUK, KOYU, "DEMO", ORTA_H); }
  if (d.zaman.gecerli) {
    snprintf(b, sizeof b, "%02d.%02d  %02d:%02d", d.zaman.gun, d.zaman.ay, d.zaman.saat, d.zaman.dk);
    t.yazi(310, 20, ORTA, BEYAZ, b, SAG);
    int w = Tuval::genislik(ORTA, b);
    snprintf(b, sizeof b, "UTC %02d:%02d", d.utc.saat, d.utc.dk);
    t.yazi(310 - w - 10, 20, KUCUK, SOLUK, b, SAG);
  } else t.yazi(310, 20, ORTA, AMBER, "--:--", SAG);
}

static void altBant(Tuval& t, const Durum& d, Sayfa s) {
  int adet = 0, ilk = -1;
  for (int i = 0; i < UYARI_SAYISI; i++) if (d.uyari[i]) { if (ilk < 0) ilk = i; adet++; }   // önemliler listede önde
  if (ilk < 0) {
    int n = 0, sira = 0;
    for (int i = 0; i < SAYFA_SAYISI; i++) n += sayfaVar(i, d);
    for (int i = 0; i < SAYFA_SAYISI; i++) {
      if (!sayfaVar(i, d)) continue;
      float x = 160 + (sira++ - (n - 1) / 2.0f) * 16;
      if (i == s) t.yuvarlakKutu(x - 7, 224, 14, 6, 3, AMBER); else t.daire(x, 227, 3, CIZGI);
    }
    return;
  }
  Onem o = uyariOnemi((Uyari)ilk);
  uint16_t yazi = o == DIKKAT ? KOYU : BEYAZ;
  t.kutu(0, 214, 320, 26, o == TEHLIKE ? KIRMIZI : o == DIKKAT ? AMBER : PANEL);
  t.yazi(10, 232, KUCUK, yazi, uyariMetni((Uyari)ilk));
  if (adet > 1) { char b[14]; snprintf(b, sizeof b, "+%d", adet - 1); t.yazi(310, 232, KUCUK, yazi, b, SAG); }
}

static void aralik(char* b, size_t n, const char* ad, float az, float cok, int ond, const char* ek) {
  char c[24], e[24]; snprintf(b, n, "%s %s / %s", ad, sayi(c, az, ond), sayi(e, cok, ond, ek));
}

static uint16_t hizRengi(float v) {
  Seviye s = seviyeBul(v);
  return s == SEV_DIKKAT ? AMBER : s == SEV_TEHLIKE || s == SEV_FIRTINA ? ACIK_KIRMIZI : BEYAZ;
}

static void ozet(Tuval& t, const Durum& d) {
  char b[48], c[24];
  // Sıcaklık ve rüzgâr
  int x = t.yazi(10, 98, DEV, BEYAZ, sayi(b, d.sicaklik, 1));
  if (!isnan(d.sicaklik)) t.yazi(x + 2, 98, DEV, BEYAZ, "°");
  if (d.pervaneVar) {
    t.yazi(310, 48, KUCUK, SOLUK, "Rüzgâr", SAG);
    t.yazi(310, 78, KUCUK, SOLUK, "km/sa", SAG);
    t.yazi(305 - Tuval::genislik(KUCUK, "km/sa"), 78, IRI, BEYAZ, sayi(b, d.ruzgar.ort, 0), SAG);
    snprintf(b, sizeof b, "Hamle %s", sayi(c, d.ruzgar.enHamle, 0)); t.yazi(310, 98, KUCUK, hizRengi(d.ruzgar.enHamle), b, SAG);
  }
  if (!isnan(d.sicaklikEnAz)) { aralik(b, sizeof b, "Bugün", d.sicaklikEnAz, d.sicaklikEnCok, 1, "°"); t.yazi(12, 120, KUCUK, SOLUK, b); }
  if (!isnan(d.dunEnAz)) { aralik(b, sizeof b, "Dün", d.dunEnAz, d.dunEnCok, 1, "°"); t.yazi(310, 120, KUCUK, SOLUK, b, SAG); }
  // Nem ve çiy noktası paneli
  t.yuvarlakKutu(8, 130, 149, 78, 6, PANEL);
  t.yazi(16, 150, KUCUK, SOLUK, "Nem");
  sayi(c, d.nem, 0); snprintf(b, sizeof b, isnan(d.nem) ? "%s" : "%%%s", c); t.yazi(16, 180, IRI, BEYAZ, b);
  if (!isnan(d.nemEnAz)) { aralik(b, sizeof b, "Bugün", d.nemEnAz, d.nemEnCok, 0, ""); t.yazi(16, 200, KUCUK, SOLUK, b); }
  else t.yazi(16, 200, KUCUK, SOLUK, "veri yok");
  t.yazi(151, 150, KUCUK, SOLUK, "Çiy noktası", SAG); t.yazi(151, 180, IRI, BEYAZ, sayi(b, d.cig, 1, "°"), SAG);
  // Basınç paneli
  t.yuvarlakKutu(163, 130, 149, 78, 6, PANEL);
  t.yazi(175, 150, KUCUK, SOLUK, "Basınç");
  x = t.yazi(175, 180, IRI, BEYAZ, sayi(b, d.basincDeniz, 0)); t.yazi(x + 5, 180, KUCUK, SOLUK, "hPa");
  if (isnan(d.basincEgilim)) { t.yazi(175, 200, KUCUK, SOLUK, isnan(d.basincDeniz) ? "veri yok" : "eğilim için 3 saat"); return; }
  float e = d.basincEgilim, ox = 181, oy = 195;
  if (e >= 1) t.ucgen(ox, oy - 5, ox + 6, oy + 5, ox - 6, oy + 5, YESIL);
  else if (e <= -1) t.ucgen(ox - 6, oy - 5, ox + 6, oy - 5, ox, oy + 5, AMBER);
  else t.cizgi(ox - 5, oy, ox + 5, oy, 3, SOLUK);
  snprintf(b, sizeof b, "%s%s / 3 saat", e > 0.05f ? "+" : "", sayi(c, e, 1)); t.yazi(193, 200, KUCUK, SOLUK, b);
}

static void egri(Tuval& t, const Durum& d, int y, int h, const char* ad, const char* deger, float GecmisNokta::*a, float enDar, uint16_t r) {
  float lo = 1e9, hi = -1e9; char b[40];
  for (int i = 0; i < d.gecmisAdet; i++) { float v = d.gecmis[i].*a; if (!isnan(v)) { lo = fminf(lo, v); hi = fmaxf(hi, v); } }
  t.yazi(10, y + 14, KUCUK, SOLUK, ad); t.yazi(10, y + 34, ORTA, r, deger);
  t.kutu(108, y + h - 1, 172, 1, CIZGI);
  if (lo > hi) { t.yazi(194, y + h / 2 + 4, KUCUK, SOLUK, "veri birikiyor", ORTA_H); return; }
  t.yazi(284, y + 13, KUCUK, SOLUK, sayi(b, hi, 0)); t.yazi(284, y + h - 1, KUCUK, SOLUK, sayi(b, lo, 0));
  if (hi - lo < enDar) { float m = (hi + lo) / 2; lo = m - enDar / 2; hi = m + enDar / 2; }
  float ox = 0, oy = 0; bool var = false;
  for (int i = 0; i < d.gecmisAdet; i++) {
    float v = d.gecmis[i].*a; if (isnan(v)) { var = false; continue; }
    float x = 280 - (d.gecmisAdet - 1 - i) * 172.0f / (GECMIS - 1), yy = y + h - 5 - (v - lo) / (hi - lo) * (h - 10);
    if (var) t.cizgi(ox, oy, x, yy, 2.2f, r); else t.daire(x, yy, 1.2f, r);
    ox = x; oy = yy; var = true;
  }
}

static void ruzgarSayfasi(Tuval& t, const Durum& d) {
  static const char* ad[] = {"Sakin", "Dikkat", "Tehlike", "Fırtına", "Bilinmiyor"};
  const Ruzgar& r = d.ruzgar; char b[40];
  int x = t.yazi(10, 98, DEV, BEYAZ, sayi(b, r.ort, 0)); t.yazi(x + 5, 98, KUCUK, SOLUK, "km/sa");
  t.yazi(12, 120, KUCUK, SOLUK, "1 dakikalık ortalama");
  auto satir = [&](int y, const char* a, float v) {
    t.yazi(182, y, KUCUK, SOLUK, a); t.yazi(310, y, ORTA, hizRengi(v), sayi(b, v, 0), SAG); };
  satir(50, "Şimdi", r.hamle); satir(74, "Hamle, 5 dk", r.enHamle); satir(98, "Günün hamlesi", d.hamleGun);
  t.yazi(310, 120, KUCUK, hizRengi(r.enHamle), ad[r.seviye], SAG);
  egri(t, d, 134, 62, "Hamle", "24 saat", &GecmisNokta::hamle, 10, SOLUK);
  t.yazi(108, 210, KUCUK, SOLUK, "-24 sa"); t.yazi(280, 210, KUCUK, SOLUK, "şimdi", SAG);
}

static void grafikSayfasi(Tuval& t, const Durum& d) {
  char b[40], c[24];
  egri(t, d, 34, 50, "Sıcaklık", sayi(b, d.sicaklik, 1, " °C"), &GecmisNokta::sicaklik, 4, BEYAZ);
  sayi(c, d.nem, 0); snprintf(b, sizeof b, isnan(d.nem) ? "%s" : "%%%s", c);
  egri(t, d, 91, 50, "Nem", b, &GecmisNokta::nem, 10, SOLUK);
  egri(t, d, 148, 50, "Basınç", sayi(b, d.basincDeniz, 0, " hPa"), &GecmisNokta::basinc, 6, AMBER);
  t.yazi(108, 211, KUCUK, SOLUK, "-24 sa"); t.yazi(280, 211, KUCUK, SOLUK, "şimdi", SAG);
}

static void durumSayfasi(Tuval& t, const Durum& d) {
  char b[48];
  auto s = [&](int i, const char* ad, const char* v, bool iyi) {
    int y = 50 + i * 23;
    t.daire(16, y - 5, 4.5f, iyi ? YESIL : KIRMIZI);
    t.yazi(28, y, KUCUK, BEYAZ, ad); t.yazi(310, y, KUCUK, iyi ? SOLUK : AMBER, v, SAG); };
  bool calisiyor = d.sensor == SENSOR_BME280 && d.kanalVar[SICAKLIK] && d.kanalVar[NEM] && d.kanalVar[BASINC];
  if (d.demo) strcpy(b, "demo");
  else if (d.sensor == SENSOR_YOK) strcpy(b, "yanıt yok");
  else snprintf(b, sizeof b, "%s, adres 0x%02X", sensorAdi(d.sensor), d.sensorAdres);
  s(0, "Sensör", b, d.demo || calisiyor);
  snprintf(b, sizeof b, "%lu", (unsigned long)d.hataSayisi); s(1, "Hatalı okuma", b, true);
  if (d.demo) strcpy(b, "demo"); else if (d.sdVar) snprintf(b, sizeof b, "kaydediyor, %lu satır", (unsigned long)d.kayitAdet); else strcpy(b, "yok");
  s(2, "SD kart", b, d.sdVar || d.demo);
  s(3, "Saat", d.zaman.gecerli ? "tamam" : "ayarla", d.zaman.gecerli);
  if (d.rakimAyarli) snprintf(b, sizeof b, "%.0f m", d.rakim); else strcpy(b, "ayarla");
  s(4, "Rakım", b, d.rakimAyarli);
  uint32_t g = d.calismaSn / 86400, sa = d.calismaSn / 3600 % 24, dk = d.calismaSn / 60 % 60;
  if (g) snprintf(b, sizeof b, "%lu gün %lu sa", (unsigned long)g, (unsigned long)sa); else snprintf(b, sizeof b, "%lu sa %lu dk", (unsigned long)sa, (unsigned long)dk);
  s(5, "Çalışma", b, true);
  const Ruzgar& r = d.ruzgar;
  s(6, "Pervane", !d.pervaneVar ? "takılı değil" : d.demo ? "demo" : r.hata == RZG_PARAZIT ? "sinyal bozuk" : r.hata == RZG_DONMUYOR ? "24 saattir dönmedi" : r.durgunSn < 10 ? "dönüyor" : "duruyor",
    d.demo || r.hata == RZG_TAMAM);
  t.yazi(10, 209, KUCUK, SOLUK, "Düğmeye bas: sonraki sayfa");
}

void sayfaCiz(Tuval& t, Sayfa s, const Durum& d) {
  static const char* ad[SAYFA_SAYISI] = {"İstasyOF", "Rüzgâr", "Son 24 saat", "Durum"};
  t.basla(t.y0, ZEMIN);
  baslik(t, d, ad[s]);
  switch (s) {
    case S_RUZGAR: ruzgarSayfasi(t, d); break;
    case S_GRAFIK: grafikSayfasi(t, d); break;
    case S_DURUM: durumSayfasi(t, d); break;
    default: ozet(t, d);
  }
  altBant(t, d, s);
}
