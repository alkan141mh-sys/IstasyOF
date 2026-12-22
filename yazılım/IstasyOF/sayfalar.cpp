#include "sayfalar.h"
#include "yazitipi.h"
#include "hesap.h"
#include "ayarlar.h"
#include <stdio.h>
#include <string.h>
#include <initializer_list>

static constexpr uint16_t ZEMIN = renk(12, 36, 43), PANEL = renk(20, 54, 66), CIZGI = renk(44, 86, 98);
static constexpr uint16_t BEYAZ = renk(255, 255, 255), SOLUK = renk(143, 208, 207), AMBER = renk(242, 163, 58);
static constexpr uint16_t KIRMIZI = renk(214, 62, 48), KOYU = renk(26, 20, 8), YESIL = renk(112, 200, 130);
static constexpr uint16_t ACIK_KIRMIZI = renk(255, 122, 104), HAMLE_R = renk(86, 138, 146);

const char* uyariMetni(Uyari u) {
  static const char* m[UYARI_SAYISI] = {
    "Rüzgâr çok kuvvetli",
    "Fırtına oldu: çanağın yönünü kontrol et",
    "Şiddetli yağmur: QO-100 sinyali zayıflayabilir",
    "Buzlanma olabilir: antene yerden bak",
    "Basınç hızla düşüyor: hava bozabilir",
    "Sensörden yanıt yok: Durum sayfasına bak",
    "SD kart yok: kayıt yapılmıyor",
    "Saat ayarlı değil"};
  return m[u];
}
Onem uyariOnemi(Uyari u) {
  return u == U_FIRTINA ? TEHLIKE : u <= U_BASINC ? DIKKAT : BILGI;
}
const char* kanalAdi(int k) {
  static const char* m[KANAL_SAYISI] = {"Rüzgâr hızı", "Rüzgâr yönü", "Yağmur", "Sıcaklık", "Nem", "Basınç"};
  return m[k];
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

static void yonOku(Tuval& t, float cx, float cy, float r, float yon) {
  t.halka(cx, cy, r, 2, CIZGI);
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4, u = i % 2 ? r - 4 : r - 7;
    t.cizgi(cx + sinf(a) * u, cy - cosf(a) * u, cx + sinf(a) * (r - 1), cy - cosf(a) * (r - 1), 1.5f, SOLUK);
  }
  if (isnan(yon)) { t.daire(cx, cy, 3, SOLUK); return; }
  // Ok, rüzgârın GİTTİĞİ yönü gösterir; yazıdaki yön GELDİĞİ yöndür
  float a = yon * (float)M_PI / 180, s = sinf(a), c = cosf(a), k = r - 10;
  float ux = cx - s * k, uy = cy + c * k, kx = cx + s * k, ky = cy - c * k;
  float g = r * 0.24f, bx = ux + s * g * 1.7f, by = uy - c * g * 1.7f;
  t.cizgi(kx, ky, bx, by, r > 40 ? 5 : 3, AMBER);
  t.ucgen(ux, uy, bx + c * g, by + s * g, bx - c * g, by - s * g, AMBER);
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
  int adet = 0; int ilk = -1;
  for (int o = TEHLIKE; o >= BILGI; o--) for (int i = 0; i < UYARI_SAYISI; i++)
    if (d.uyari[i] && uyariOnemi((Uyari)i) == o) { if (ilk < 0) ilk = i; adet++; }
  if (ilk < 0) {
    for (int i = 0; i < SAYFA_SAYISI; i++) {
      float x = 160 + (i - (SAYFA_SAYISI - 1) / 2.0f) * 16;
      if (i == s) t.yuvarlakKutu(x - 7, 224, 14, 6, 3, AMBER); else t.daire(x, 227, 3, CIZGI);
    }
    return;
  }
  Onem o = uyariOnemi((Uyari)ilk);
  uint16_t zemin = o == TEHLIKE ? KIRMIZI : o == DIKKAT ? AMBER : PANEL, yazi = o == DIKKAT ? KOYU : BEYAZ;
  t.kutu(0, 214, 320, 26, zemin);
  t.yazi(10, 232, KUCUK, yazi, uyariMetni((Uyari)ilk));
  if (adet > 1) { char b[14]; snprintf(b, sizeof b, "+%d", adet - 1); t.yazi(310, 232, KUCUK, yazi, b, SAG); }
}

static void ozet(Tuval& t, const Durum& d) {
  char b[40], c[24];
  // Sıcaklık
  int x = t.yazi(10, 98, DEV, BEYAZ, sayi(b, d.sicaklik, 1));
  if (!isnan(d.sicaklik)) t.yazi(x + 2, 98, DEV, BEYAZ, "°");
  if (!isnan(d.sicaklikEnAz)) {
    snprintf(b, sizeof b, "Bugün %s / ", sayi(c, d.sicaklikEnAz, 1)); strcat(b, sayi(c, d.sicaklikEnCok, 1, "°"));
    t.yazi(12, 120, KUCUK, SOLUK, b);
  }
  // Nem ve basınç
  t.yazi(204, 48, KUCUK, SOLUK, "Nem");
  sayi(c, d.nem, 0); snprintf(b, sizeof b, isnan(d.nem) ? "%s" : "%%%s", c); t.yazi(310, 52, IRI, BEYAZ, b, SAG);
  t.yazi(204, 80, KUCUK, SOLUK, "hPa");
  t.yazi(310, 84, IRI, BEYAZ, sayi(b, d.basincDeniz, 0), SAG);
  if (!isnan(d.basincEgilim)) {
    float e = d.basincEgilim; const char* m = e >= 1 ? "yükseliyor" : e <= -1 ? "düşüyor" : "sabit";
    float ox = 212, oy = 107;
    if (e >= 1) t.ucgen(ox, oy - 5, ox + 6, oy + 5, ox - 6, oy + 5, YESIL);
    else if (e <= -1) t.ucgen(ox - 6, oy - 5, ox + 6, oy - 5, ox, oy + 5, AMBER);
    else t.cizgi(ox - 5, oy, ox + 5, oy, 3, SOLUK);
    t.yazi(224, 112, KUCUK, SOLUK, m);
  } else if (!isnan(d.basincDeniz)) t.yazi(204, 112, KUCUK, SOLUK, "eğilim için 3 saat");
  // Rüzgâr paneli
  t.yuvarlakKutu(8, 130, 184, 78, 6, PANEL);
  yonOku(t, 48, 169, 29, isnan(d.yon) ? d.yonSimdi : d.yon);
  int s = t.yazi(90, 164, IRI, BEYAZ, sayi(b, d.ruzgarSimdi, 0));
  t.yazi(s + 5, 164, KUCUK, SOLUK, "km/sa");
  if (!isnan(d.yon)) { snprintf(b, sizeof b, "%s  %.0f°", yonAdi(d.yon), d.yon); t.yazi(90, 183, KUCUK, BEYAZ, b); }
  else t.yazi(90, 183, KUCUK, BEYAZ, isnan(d.ruzgarSimdi) ? "veri yok" : "yön değişken");
  sayi(c, d.hamle10, 0); snprintf(b, sizeof b, "Hamle %s", c); t.yazi(90, 201, KUCUK, SOLUK, b);
  // Yağmur paneli
  t.yuvarlakKutu(198, 130, 114, 78, 6, PANEL);
  t.yazi(208, 148, KUCUK, SOLUK, "Yağmur bugün");
  s = t.yazi(208, 180, IRI, BEYAZ, sayi(b, d.yagmurVar || d.yagmurBugun > 0 ? d.yagmurBugun : NAN, 1));
  t.yazi(s + 4, 180, KUCUK, SOLUK, "mm");
  sayi(c, d.yagmurSaat, 1); snprintf(b, sizeof b, d.yagmurVar ? "Son 1 saat %s" : "veri yok", c);
  t.yazi(208, 201, KUCUK, SOLUK, b);
}

static void satir(Tuval& t, int y, const char* ad, const char* deger, uint16_t r = BEYAZ) {
  t.yazi(184, y, KUCUK, SOLUK, ad); t.yazi(310, y, ORTA, r, deger, SAG);
}

static void ruzgarSayfasi(Tuval& t, const Durum& d) {
  char b[40], c[24];
  yonOku(t, 90, 122, 66, isnan(d.yon) ? d.yonSimdi : d.yon);
  t.yazi(90, 48, KUCUK, SOLUK, "K", ORTA_H); t.yazi(90, 206, KUCUK, SOLUK, "G", ORTA_H);
  t.yazi(170, 127, KUCUK, SOLUK, "D", ORTA_H); t.yazi(10, 127, KUCUK, SOLUK, "B", ORTA_H);
  int s = t.yazi(184, 66, IRI, BEYAZ, sayi(b, d.ruzgarSimdi, 0)); t.yazi(s + 5, 66, KUCUK, SOLUK, "km/sa şimdi");
  if (!isnan(d.yon)) snprintf(b, sizeof b, "%s  %.0f°", yonAdi(d.yon), d.yon); else strcpy(b, "–");
  satir(t, 94, "Yön", b);
  satir(t, 120, "Ort. 10 dk", sayi(b, d.ruzgar10, 0));
  satir(t, 146, "Hamle 10 dk", sayi(b, d.hamle10, 0), d.uyari[U_FIRTINA] ? ACIK_KIRMIZI : BEYAZ);
  satir(t, 172, "Günün hamlesi", sayi(b, d.hamleGun, 0));
  if (!isnan(d.ruzgar10)) {
    int bf = beaufort(d.ruzgar10); snprintf(c, sizeof c, "%d Bf", bf);
    t.yazi(184, 200, KUCUK, AMBER, beaufortAdi(bf)); t.yazi(310, 200, KUCUK, AMBER, c, SAG);
  }
}

static void yagmurSayfasi(Tuval& t, const Durum& d) {
  char b[40]; float v[4] = {d.yagmurBugun, d.yagmurSaat, d.yagmurSiddet, d.yagmurDun};
  static const char* ad[4] = {"Bugün", "Son 1 saat", "Şiddet /sa", "Dün"};
  for (int i = 0; i < 4; i++) {
    int x = 10 + i * 77;
    t.yazi(x, 48, KUCUK, SOLUK, ad[i]);
    t.yazi(x, 80, IRI, BEYAZ, sayi(b, i == 3 || d.yagmurVar || d.yagmurBugun > 0 ? v[i] : NAN, 1));
  }
  float en = 1; for (float y : d.saatlikYagmur) if (y > en) en = y;
  const int T = 186, H = 78;
  snprintf(b, sizeof b, "Değerler mm. Saatlik, son 24 saat:"); t.yazi(10, 102, KUCUK, SOLUK, b);
  sayi(b, en, 1, " mm"); t.yazi(310, 102, KUCUK, SOLUK, b, SAG);
  for (int i = 0; i < 24; i++) {
    float h = d.saatlikYagmur[i] / en * H; int x = 12 + i * 12 + (i * 5) / 12;
    t.kutu(x, T - 1, 9, 2, CIZGI);
    if (d.saatlikYagmur[i] > 0) t.yuvarlakKutu(x, T - (h < 3 ? 3 : h), 9, h < 3 ? 3 : h, 1.5f, i == 23 ? AMBER : SOLUK);
  }
  t.yazi(12, 204, KUCUK, SOLUK, "-24 sa"); t.yazi(160, 204, KUCUK, SOLUK, "-12 sa", ORTA_H); t.yazi(308, 204, KUCUK, SOLUK, "şimdi", SAG);
}

static void egri(Tuval& t, const Durum& d, int y, int h, const char* ad, const char* birim, float GecmisNokta::*a, float GecmisNokta::*a2, float enDar, uint16_t r, float simdi, int ond) {
  float lo = 1e9, hi = -1e9; char b[40], c[24];
  for (int i = 0; i < d.gecmisAdet; i++) for (auto p : {a, a2}) if (p) { float v = d.gecmis[i].*p; if (!isnan(v)) { lo = fminf(lo, v); hi = fmaxf(hi, v); } }
  t.yazi(10, y + 14, KUCUK, SOLUK, ad);
  sayi(c, simdi, ond); snprintf(b, sizeof b, "%s %s", c, birim); t.yazi(10, y + 34, ORTA, r, b);
  t.kutu(108, y + h - 1, 172, 1, CIZGI);
  if (lo > hi) { t.yazi(194, y + h / 2 + 4, KUCUK, SOLUK, "veri birikiyor", ORTA_H); return; }
  float elo = lo, ehi = hi;
  if (hi - lo < enDar) { float m = (hi + lo) / 2; lo = m - enDar / 2; hi = m + enDar / 2; if (a2 && lo < 0) { hi -= lo; lo = 0; } }
  t.yazi(284, y + 13, KUCUK, SOLUK, sayi(b, ehi, 0)); t.yazi(284, y + h - 1, KUCUK, SOLUK, sayi(b, elo, 0));
  for (int g = a2 ? 1 : 0; g >= 0; g--) {
    float GecmisNokta::*p = g ? a2 : a; float ox = 0, oy = 0; bool var = false;
    for (int i = 0; i < d.gecmisAdet; i++) {
      float v = d.gecmis[i].*p; if (isnan(v)) { var = false; continue; }
      float x = 280 - (d.gecmisAdet - 1 - i) * 172.0f / (GECMIS - 1), yy = y + h - 5 - (v - lo) / (hi - lo) * (h - 10);
      if (var) t.cizgi(ox, oy, x, yy, g ? 1.2f : 2.2f, g ? HAMLE_R : r); else t.daire(x, yy, 1.2f, r);
      ox = x; oy = yy; var = true;
    }
  }
}

static void grafikSayfasi(Tuval& t, const Durum& d) {
  egri(t, d, 34, 52, "Sıcaklık", "°C", &GecmisNokta::sicaklik, nullptr, 4, BEYAZ, d.sicaklik, 1);
  egri(t, d, 92, 52, "Basınç", "hPa", &GecmisNokta::basinc, nullptr, 6, AMBER, d.basincDeniz, 0);
  egri(t, d, 150, 46, "Rüzgâr, hamle", "km/sa", &GecmisNokta::ruzgar, &GecmisNokta::hamle, 10, SOLUK, d.ruzgar10, 0);
  t.yazi(108, 210, KUCUK, SOLUK, "-24 sa"); t.yazi(280, 210, KUCUK, SOLUK, "şimdi", SAG);
}

static void durumSayfasi(Tuval& t, const Durum& d) {
  char b[48], c[24];
  for (int k = 0; k < KANAL_SAYISI; k++) {
    int y = 50 + k * 24;
    t.daire(16, y - 5, 4.5f, d.kanalVar[k] ? YESIL : KIRMIZI);
    t.yazi(28, y, KUCUK, BEYAZ, kanalAdi(k));
    if (d.demo) strcpy(b, "demo"); else snprintf(b, sizeof b, "adres %d", SENSORLER[k].adres);
    t.yazi(170, y, KUCUK, d.kanalVar[k] ? SOLUK : AMBER, d.kanalVar[k] ? b : "yanıt yok", SAG);
  }
  t.kutu(182, 38, 1, 140, CIZGI);
  auto s = [&](int i, const char* ad, const char* v, bool iyi) {
    t.yazi(194, 50 + i * 24, KUCUK, SOLUK, ad); t.yazi(310, 50 + i * 24, KUCUK, iyi ? BEYAZ : AMBER, v, SAG); };
  s(0, "SD kart", d.demo ? "demo" : d.sdVar ? "kaydediyor" : "yok", d.sdVar || d.demo);
  s(1, "Saat", d.zaman.gecerli ? "tamam" : "ayarla", d.zaman.gecerli);
  if (d.kuzeyAyarli) snprintf(b, sizeof b, "%.0f°", d.kuzey); else strcpy(b, "ayarla"); s(2, "Kuzey", b, d.kuzeyAyarli);
  if (d.rakimAyarli) snprintf(b, sizeof b, "%.0f m", d.rakim); else strcpy(b, "ayarla"); s(3, "Rakım", b, d.rakimAyarli);
  uint32_t g = d.calismaSn / 86400, sa = d.calismaSn / 3600 % 24, dk = d.calismaSn / 60 % 60;
  if (g) snprintf(b, sizeof b, "%lu gün %lu sa", (unsigned long)g, (unsigned long)sa); else snprintf(b, sizeof b, "%lu sa %lu dk", (unsigned long)sa, (unsigned long)dk);
  s(4, "Çalışma", b, true);
  s(5, "Çiy noktası", isnan(d.cig) ? "–" : sayi(c, d.cig, 1, "°"), true);
  t.yazi(10, 200, KUCUK, SOLUK, "Düğme: kısa bas = sayfa, uzun bas = uyarıyı onayla");
}

void sayfaCiz(Tuval& t, Sayfa s, const Durum& d) {
  static const char* ad[SAYFA_SAYISI] = {"İstasyOF", "Rüzgâr", "Yağmur", "Son 24 saat", "Durum"};
  t.basla(t.y0, ZEMIN);
  baslik(t, d, ad[s]);
  switch (s) {
    case S_RUZGAR: ruzgarSayfasi(t, d); break;
    case S_YAGMUR: yagmurSayfasi(t, d); break;
    case S_GRAFIK: grafikSayfasi(t, d); break;
    case S_DURUM: durumSayfasi(t, d); break;
    default: ozet(t, d);
  }
  altBant(t, d, s);
}
