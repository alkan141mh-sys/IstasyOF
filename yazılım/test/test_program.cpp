// IstasyOF.ino'nun kendisi, sahte donanımla. Her "namespace" kartın bir açılışıdır:
// program değişkenleri sıfırdan başlar, yalnız kalıcı hafıza (sahteHafiza) kalır.
#include "kontrol.h"
#include <deque>
#include <stdlib.h>
#include <SPI.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "ayarlar.h"
#include "istasyon.h"
#include "hesap.h"
#include "hat.h"
#include "tft.h"
#include "saat.h"
#include "kayit.h"
#include "demo.h"

// ---- sahte modüller
static int64_t saat0 = 0;                              // sahteMs = 0 anındaki yerel saniye
static std::deque<Okuma> kuyruk;
static int dakikaKaydi = 0; static std::string olaylar;
void tftBasla() {}
void tftCiz(Sayfa, const Durum&) {}
void saatBasla() {}
void saatIsle() {}
Zaman saatYerel() { return zamanYap(saat0 + sahteMs / 1000); }
Zaman saatUtc() { return zamanYap(saat0 + sahteMs / 1000 - 10800); }
bool saatKur(int, int, int, int, int, int) { return true; }
bool saatModulVar() { return true; }
void kayitBasla() {}
void kayitDakika(const Durum&) { dakikaKaydi++; }
void kayitOlay(const Durum&, const char* m) { olaylar += m; olaylar += '\n'; }
void kayitIsle() {}
bool kayitVar() { return true; }
uint32_t kayitAdedi() { return 0; }
void hatBasla() {}
void hatDuraklat(bool) {}
bool hatAl(Okuma& o) { if (kuyruk.empty()) return false; o = kuyruk.front(); kuyruk.pop_front(); return true; }
ModbusSonuc hatSor(uint8_t, uint8_t, uint16_t, uint16_t, uint16_t*, uint32_t) { return MB_YANIT_YOK; }

// ---- kartın açılışları
#define INO "IstasyOF.ino"
namespace firtina1 {
#include INO
}
namespace firtina2 {
#include INO
}
namespace firtina3 {
#include INO
}
namespace gece1 {
#include INO
}
namespace gece2 {
#include INO
}
namespace gece3 {
#include INO
}
namespace rakimDegisir {
#include INO
}
namespace yagmursuz {
#include INO
}
namespace demolu {
#include INO
}
namespace demoFirtina {
#include INO
}

// ---- yardımcılar
static float ruzgar = 3, basinc = 1010, yagmur = 5;    // sensörlerin gösterdiği; yagmur NAN = sensör yok
static void gec(void (*loop)(), int sn) {
  while (sn--) {
    sahteMs += 1000;
    kuyruk.push_back({RUZGAR_HIZI, true, ruzgar}); kuyruk.push_back({RUZGAR_YONU, true, 300});
    kuyruk.push_back({SICAKLIK, true, 10}); kuyruk.push_back({NEM, true, 60}); kuyruk.push_back({BASINC, true, basinc});
    kuyruk.push_back({YAGMUR, !isnan(yagmur), yagmur});
    loop();
  }
}
static void komut(void (*loop)(), const char* s) { Serial.giris = s; Serial.giris += '\n'; loop(); }
static std::string satir(void (*loop)()) { Serial.cikis.clear(); gec(loop, 10); return Serial.cikis; }   // 10 sn'lik JSON
static double alan(const std::string& j, const char* ad) {
  size_t p = j.find(std::string("\"") + ad + "\":"); if (p == std::string::npos) return -9999;
  p = j.find(':', p) + 1; return j[p] == 'n' ? NAN : atof(j.c_str() + p);
}
static bool var(const std::string& s, const char* a) { return s.find(a) != std::string::npos; }
static const char* CANAK = "çanağın yönünü kontrol et";
static void basla(int y, int a, int g, int s, int d) {   // boş hafıza, verilen yerel saat
  sahteHafiza.clear(); kuyruk.clear(); olaylar.clear(); dakikaKaydi = 0; ruzgar = 3; basinc = 1010; yagmur = 5;
  saat0 = (int64_t)gunSayisi(y, a, g) * 86400 + s * 3600 + d * 60 - sahteMs / 1000;
}

int main() {
  // 1) Çanak uyarısı elektrik kesintisinden sonra da kalır, onaylanınca kalıcı olarak kapanır
  basla(2026, 12, 22, 12, 0);
  { using namespace firtina1; setup(); gec(loop, 20); ruzgar = 20; gec(loop, 20); KONTROL("fırtınada uyarı", var(satir(loop), CANAK)); }
  ruzgar = 3; olaylar.clear();
  { using namespace firtina2; setup(); KONTROL("kesintiden sonra uyarı sürüyor", var(satir(loop), CANAK));
    KONTROL("aynı uyarı yeniden kaydedilmez", !var(olaylar, "BASLADI: Fırtına oldu"));
    komut(loop, "onayla"); KONTROL("onaylandı", !var(satir(loop), CANAK)); }
  { using namespace firtina3; setup(); KONTROL("onay da kalıcı", !var(satir(loop), CANAK)); }

  // 2) Gece yarısını aşan kesintide yağan yağmur bugüne yazılır; şiddet uyarısı üretmez
  basla(2026, 12, 22, 23, 40);
  { using namespace gece1; setup(); gec(loop, 5); yagmur = 7; gec(loop, 700); YAKIN("dün yağan", ist.d.yagmurBugun, 2, 0.01); }
  saat0 += 3600; yagmur = 11;                          // bir saat kapalı kaldı, 4 mm yağdı
  { using namespace gece2; setup(); std::string j = satir(loop);
    YAKIN("kesintide yağan", alan(j, "yagmur_bugun_mm"), 4, 0.01); YAKIN("dünün toplamı", ist.d.yagmurDun, 2, 0.01);
    KONTROL("yalancı şiddetli yağmur yok", !var(j, "Şiddetli yağmur"));
    yagmur = 11.4f; YAKIN("sonra yağan son saate girer", alan(satir(loop), "yagmur_1sa_mm"), 0.4, 0.01);
    gec(loop, 700); }
  saat0 += 3 * 86400; yagmur = 30;                     // üç gün kapalı: hangi gün yağdığı bilinmez
  { using namespace gece3; setup(); YAKIN("uzun kesinti bugüne yazılmaz", alan(satir(loop), "yagmur_bugun_mm"), 0, 0.01); }

  // 3) Rakım değişince basınç eğilimi oynamaz
  basla(2026, 12, 22, 8, 0);
  { using namespace rakimDegisir; setup(); gec(loop, 11400); YAKIN("eğilim", alan(satir(loop), "egilim_3sa"), 0, 0.05);
    komut(loop, "rakim 100"); std::string j = satir(loop);
    YAKIN("rakım artınca eğilim", alan(j, "egilim_3sa"), 0, 0.05); YAKIN("deniz seviyesi", alan(j, "basinc_hPa"), 1022.2, 0.3);
    gec(loop, 11400); komut(loop, "rakim 35"); j = satir(loop);
    YAKIN("rakım azalınca eğilim", alan(j, "egilim_3sa"), 0, 0.05); KONTROL("yalancı basınç uyarısı yok", !var(j, "Basınç hızla")); }

  // 4) Yağmur sensörü yoksa JSON 0 değil null verir
  basla(2026, 12, 22, 12, 0); yagmur = NAN;
  { using namespace yagmursuz; setup(); std::string j = satir(loop);
    KONTROL("sensör yokken null", isnan(alan(j, "yagmur_bugun_mm")));
    yagmur = 5; YAKIN("sensör gelince 0", alan(satir(loop), "yagmur_bugun_mm"), 0, 0.01); }

  // 5) Demo gerçek verileri silmez, kayda ve kalıcı hafızaya karışmaz
  basla(2026, 12, 22, 12, 0);
  { using namespace demolu; setup(); gec(loop, 5); yagmur = 6; ruzgar = 20; gec(loop, 20); ruzgar = 3; gec(loop, 1300);
    int nokta = ist.d.gecmisAdet, kayit = dakikaKaydi; KONTROL("önce geçmiş var", nokta == 3);
    komut(loop, "demo ac"); std::string j = satir(loop);
    KONTROL("demo görünüyor", var(j, "\"demo\":true")); YAKIN("demo yağışı", alan(j, "yagmur_bugun_mm"), 13.2, 0.5);
    gec(loop, 110); KONTROL("demoda kayıt yok", dakikaKaydi == kayit);
    yagmur = 6.4f; gec(loop, 5); komut(loop, "demo kapat"); j = satir(loop);
    KONTROL("demo kapandı", var(j, "\"demo\":false")); KONTROL("geçmiş duruyor", ist.d.gecmisAdet >= nokta);
    KONTROL("çanak uyarısı duruyor", var(j, CANAK));
    YAKIN("saatlik yağış", alan(j, "yagmur_1sa_mm"), 1.4, 0.01); YAKIN("demo sırasında yağan dahil", alan(j, "yagmur_bugun_mm"), 1.4, 0.01); }
  basla(2026, 12, 22, 12, 0);
  { using namespace demoFirtina; setup(); gec(loop, 5); komut(loop, "demo ac"); gec(loop, 360);
    KONTROL("demoda fırtına uyarısı", var(satir(loop), CANAK)); komut(loop, "demo kapat");
    KONTROL("demo fırtınası gerçeğe geçmez", !var(satir(loop), CANAK)); KONTROL("olay kaydı yok", !var(olaylar, "Fırtına oldu")); }

  return bitir("test_program");
}
