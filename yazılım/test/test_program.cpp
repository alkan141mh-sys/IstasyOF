// IstasyOF_Mini.ino'nun kendisi, sahte donanım ve sahte BME280 ile. Her "namespace" kartın bir
// açılışıdır: program değişkenleri sıfırdan başlar, yalnız kalıcı hafıza (sahteHafiza) kalır.
#include "kontrol.h"
#include <stdlib.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "ayarlar.h"
#include "istasyon.h"
#include "hesap.h"
#include "sensor.h"
#include "tft.h"
#include "saat.h"
#include "kayit.h"
#include "demo.h"
#include "ornek_sensor.h"

static int dakikaKaydi = 0; static std::string olaylar; static bool sd = true;
void tftBasla() {}
void tftCiz(Sayfa, const Durum&) {}
void kayitBasla() {}
void kayitDakika(const Durum&) { dakikaKaydi++; }
void kayitOlay(const Durum&, const char* m) { olaylar += m; olaylar += '\n'; }
void kayitIsle() {}
bool kayitVar() { return sd; }
uint32_t kayitAdedi() { return 0; }

#define INO "IstasyOF_Mini.ino"
namespace normal {
#include INO
}
namespace kesinti1 {
#include INO
}
namespace kesinti2 {
#include INO
}
namespace kesinti3 {
#include INO
}
namespace pervanesiz1 {
#include INO
}
namespace pervanesiz2 {
#include INO
}
namespace bmpli {
#include INO
}

// ---- sahte BME280: istenen havayı ham sayıya çevirir (bmeCevir'in tersi, ikiye bölerek arama)
static SahteCihaz bme; static BmeKatsayi kat;
static float sicaklik = 10, nem = 60, basinc = 1010;
static int olcumAdedi = 0;
static int32_t ara(int32_t lo, int32_t hi, bool artan, float hedef, float (*f)(int32_t)) {
  while (hi - lo > 1) { int32_t m = (lo + hi) / 2; if ((f(m) < hedef) == artan) lo = m; else hi = m; }
  return hi;
}
static int32_t hamT;
static void olc(SahteCihaz& c, uint8_t reg, uint8_t v) {
  if (reg != 0xF4 || (v & 3) != 1) return;
  olcumAdedi++;
  static float s0 = NAN, n0, b0; static uint8_t kopya[8], ayar;       // hava değişmediyse yeniden arama
  if (s0 == sicaklik && n0 == nem && b0 == basinc && ayar == c.r[0xF2]) { memcpy(c.r + 0xF7, kopya, 8); return; }
  hamT = ara(1, 0xFFFFE, true, sicaklik, [](int32_t x) { return bmeCevir(kat, x, 1, 1, true).sicaklik; });
  int32_t P = ara(1, 0xFFFFE, false, basinc, [](int32_t x) { return bmeCevir(kat, hamT, x, 1, true).basinc; });
  int32_t N = c.r[0xF2] & 7 ? ara(1, 0xFFFE, true, nem, [](int32_t x) { return bmeCevir(kat, hamT, 1, x, true).nem; }) : 0x8000;
  uint8_t* r = c.r + 0xF7;
  r[0] = P >> 12; r[1] = P >> 4; r[2] = P << 4; r[3] = hamT >> 12; r[4] = hamT >> 4; r[5] = hamT << 4; r[6] = N >> 8; r[7] = N;
  memcpy(kopya, r, 8); s0 = sicaklik; n0 = nem; b0 = basinc; ayar = c.r[0xF2];
}
static void sensorTak(int adres, uint8_t id) {
  Wire1.cihaz.clear(); bme = SahteCihaz(); bme.r[0xD0] = id; memcpy(bme.r + 0x88, ORNEK_K, 26); memcpy(bme.r + 0xE1, ORNEK_N, 7);
  bme.yazildi = olc; Wire1.cihaz[adres] = &bme;
}

// ---- sahte DS3231: kurulduğu andan beri geçen süreyi sayar
static SahteCihaz rtc; static int64_t rtc0 = 0; static uint32_t rtcMs = 0;
static int coz(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t bcd(int v) { return v / 10 << 4 | v % 10; }
static void rtcYaz(SahteCihaz& c, uint8_t reg, uint8_t) {
  if (reg != 6) return;                                // yıl en son yazılır
  rtc0 = (int64_t)gunSayisi(2000 + coz(c.r[6]), coz(c.r[5]), coz(c.r[4])) * 86400 + coz(c.r[2]) * 3600 + coz(c.r[1]) * 60 + coz(c.r[0]); rtcMs = sahteMs;
}
static void rtcOku(SahteCihaz& c) {
  if (!rtc0) return;
  Zaman z = zamanYap(rtc0 + (sahteMs - rtcMs) / 1000);
  c.r[0] = bcd(z.sn); c.r[1] = bcd(z.dk); c.r[2] = bcd(z.saat); c.r[4] = bcd(z.gun); c.r[5] = bcd(z.ay); c.r[6] = bcd(z.yil - 2000);
}

static void gec(void (*loop)(), int sn) { int adim = sn > 1000 ? 500 : 100; for (int i = 0; i < sn * 1000 / adim; i++) { sahteMs += adim; loop(); } }
// Rüzgâr eserken geçen süre: darbeler zamana eşit yayılır. gecerli=false: pin LOW değilken gelen iğne
static void es(void (*loop)(), float kmsa, float sn, bool gecerli = true) {
  double aralikUs = 1e6 / (kmsa / ruzgarKmsa(1) * MIKNATIS), sonraki = aralikUs;
  for (int i = 0; i < sn * 20; i++) {
    for (; sonraki <= 50000; sonraki += aralikUs) { sahteUs = (uint32_t)sonraki; dusukPin = gecerli ? PIN_PERVANE : -1; kesme(); }
    sonraki -= 50000; dusukPin = -1; sahteUs = 0; sahteMs += 50; loop();
  }
}
static void komut(void (*loop)(), const char* s) { Serial.giris = s; Serial.giris += '\n'; loop(); }
static std::string satir(void (*loop)()) { Serial.cikis.clear(); gec(loop, 10); return Serial.cikis; }
static double alan(const std::string& j, const char* ad) {
  size_t p = j.find(std::string("\"") + ad + "\":"); if (p == std::string::npos) return -9999;
  p = j.find(':', p) + 1; return j[p] == 'n' ? NAN : atof(j.c_str() + p);
}
static bool var(const std::string& s, const char* a) { return s.find(a) != std::string::npos; }

int main() {
  bmeKatsayiCoz(ORNEK_K, ORNEK_N, kat);
  Wire.cihaz[0x68] = &rtc; rtc.r[0x0F] = 0x80; rtc.yazildi = rtcYaz; rtc.okunacak = rtcOku;         // saat modülü takılı, saati ayarsız

  { using namespace normal; sensorTak(0x76, 0x60); setup(); std::string j = satir(loop);
    YAKIN("sıcaklık", alan(j, "sicaklik_C"), 10, 0.06); YAKIN("nem", alan(j, "nem"), 60, 1); YAKIN("basınç", alan(j, "basinc_hPa"), 1010, 0.1);
    YAKIN("çiy noktası", alan(j, "cig_C"), 2.6, 0.2);
    KONTROL("saat ayarsız uyarısı", var(j, "Saat ayarlı değil") && var(j, "\"utc\":null"));
    komut(loop, "saat 2026-02-30 10:00"); KONTROL("yanlış tarih", ist.d.zaman.gecerli == false);
    komut(loop, "saat 2026-12-23 12:00:00"); j = satir(loop);
    KONTROL("saat ayarlandı, UTC üç saat geride", var(j, "\"utc\":\"2026-12-23T09:00:") && !var(j, "Saat ayarlı"));
    KONTROL("DS3231'e yazıldı", rtc.r[2] == 0x12 && rtc.r[4] == 0x23 && rtc.r[5] == 0x12 && rtc.r[6] == 0x26 && rtc.r[0x0F] == 0);
    int o = olcumAdedi; gec(loop, 60); YAKIN("dakikada 12 ölçüm", olcumAdedi - o, 12, 1);

    // Kablo çıkar, 20 saniye sonra değer yok sayılır; takılınca kendiliğinden döner
    bme.takili = false; gec(loop, 25); j = satir(loop); KONTROL("kopunca null", isnan(alan(j, "sicaklik_C")) && isnan(alan(j, "basinc_hPa")) && var(j, "Sensörden yanıt yok"));
    KONTROL("hata sayılır", ist.d.hataSayisi > 0); KONTROL("olay kaydı", var(olaylar, "BASLADI: Sensörden yanıt yok"));
    bme.takili = true; gec(loop, 10); j = satir(loop); YAKIN("takılınca döner", alan(j, "sicaklik_C"), 10, 0.06); KONTROL("uyarı kalkar", !var(j, "Sensörden"));
    // Sensörün beslemesi kısa süre kesilir: nem ayarı sıfırlanır ama bir sonraki ölçümde yeniden yazılır
    bme.r[0xF2] = 0; gec(loop, 6); KONTROL("nem sürüyor", !isnan(ist.d.nem));

    // Buzlanma ve sınırları
    sicaklik = 0.5; nem = 90; gec(loop, 6); KONTROL("buzlanma", var(satir(loop), "Buzlanma"));
    nem = 70; gec(loop, 6); KONTROL("kuru soğukta buz uyarısı yok", !var(satir(loop), "Buzlanma"));
    sicaklik = -12.3; gec(loop, 6); YAKIN("eksi sıcaklık", alan(satir(loop), "sicaklik_C"), -12.3, 0.06);
    YAKIN("günün en düşüğü", ist.d.sicaklikEnAz, -12.3, 0.06); YAKIN("günün en yükseği", ist.d.sicaklikEnCok, 10, 0.06);

    // Basınç eğilimi, rakım değişince oynamaz; gerçek düşüşte uyarır
    sicaklik = 10; nem = 60; gec(loop, 11400); j = satir(loop); YAKIN("eğilim", alan(j, "egilim_3sa"), 0, 0.1);
    komut(loop, "rakim 100"); j = satir(loop); YAKIN("rakım sonrası eğilim", alan(j, "egilim_3sa"), 0, 0.1); YAKIN("deniz seviyesi", alan(j, "basinc_hPa"), 1022.2, 0.3);
    basinc = 1005; gec(loop, 6); KONTROL("basınç düşüşü", var(satir(loop), "Basınç hızla düşüyor")); basinc = 1010;

    // SD kart yok uyarısı; tara
    sd = false; KONTROL("SD uyarısı", var(satir(loop), "SD kart yok")); sd = true;
    Serial.cikis.clear(); komut(loop, "tara"); KONTROL("tara", var(Serial.cikis, "0x76  BME280"));

    // Rüzgâr: hız, hamle, uyarı ve uyarının 5 dakika sürmesi
    KONTROL("pervane pini", kesmePini == PIN_PERVANE);
    KONTROL("sakinde uyarı yok", alan(j, "ruzgar_kmsa") == 0 && var(j, "\"ruzgar_seviye\":\"sakin\"") && !var(j, "rüzgâr"));
    es(loop, 20, 90); j = satir(loop); YAKIN("20 km/sa hamle", alan(j, "hamle_kmsa"), 20, 2); YAKIN("20 km/sa ortalama", ist.d.ruzgar.ort, 17, 4);
    es(loop, 20, 70); YAKIN("sürekli rüzgârda ortalama", ist.d.ruzgar.ort, 20, 1); KONTROL("20'de uyarı yok", ist.d.ruzgar.seviye == SEV_SAKIN);
    es(loop, 45, 5); j = satir(loop); KONTROL("kuvvetli rüzgâr", var(j, "Kuvvetli rüzgâr") && var(j, "\"dikkat\""));
    es(loop, 70, 5); j = satir(loop); KONTROL("tehlike, öncekinin yerine geçer", var(j, "Tehlikeli rüzgâr") && !var(j, "Kuvvetli"));
    olaylar.clear(); es(loop, 100, 5); j = satir(loop); KONTROL("fırtına", var(j, "Fırtına") && var(j, "\"firtina\"") && !var(j, "Tehlikeli")); YAKIN("100 km/sa", alan(j, "hamle_kmsa"), 100, 4);
    KONTROL("fırtına olay kaydında", var(olaylar, "BASLADI: Fırtına") && var(olaylar, "BITTI: Tehlikeli"));
    gec(loop, 250); KONTROL("4 dakika sonra sürüyor", ist.d.uyari[U_FIRTINA]); gec(loop, 70); KONTROL("5 dakika sonra kalkar", !ist.d.uyari[U_FIRTINA] && ist.d.ruzgar.seviye == SEV_SAKIN);
    YAKIN("günün hamlesi kalır", ist.d.hamleGun, 100, 4); gec(loop, 600); YAKIN("geçmişte de var", fmaxf(ist.d.gecmis[ist.d.gecmisAdet - 1].hamle, ist.d.gecmis[ist.d.gecmisAdet - 2].hamle), 100, 4);
    // Pin LOW değilken gelen iğneler sayılmaz; çok sık darbe parazit sayılır ve günün hamlesine karışmaz
    uint32_t n0 = ruzgarDarbe(); es(loop, 80, 5, false); KONTROL("iğne sayılmaz", ruzgarDarbe() == n0);
    es(loop, 400, 8); j = satir(loop); KONTROL("parazit", var(j, "Pervane sinyali bozuk") && isnan(alan(j, "hamle_kmsa")) && isnan(alan(j, "ruzgar_kmsa")) && var(j, "bilinmiyor"));
    gec(loop, 90); j = satir(loop); KONTROL("parazit geçince döner", !var(j, "sinyali bozuk") && alan(j, "ruzgar_kmsa") == 0 && var(j, "\"sakin\"")); YAKIN("parazit hamleye karışmaz", ist.d.hamleGun, 100, 4);
    Serial.cikis.clear(); komut(loop, "pervane"); KONTROL("pervane komutu", var(Serial.cikis, "Darbe: "));

    // Demo: gerçek ölçüm sürer, kayda ve hafızaya karışmaz
    int nokta = ist.d.gecmisAdet, kayit = dakikaKaydi; komut(loop, "demo ac"); j = satir(loop);
    KONTROL("demo görünüyor", var(j, "\"demo\":true")); olaylar.clear(); bool buz = false, sert = false;
    for (int i = 0; i < 36; i++) { j = satir(loop); buz |= var(j, "Buzlanma"); sert |= var(j, "Tehlikeli rüzgâr"); }
    KONTROL("demoda buzlanma ve rüzgâr gösterilir", buz && sert); KONTROL("demoda kayıt yok", dakikaKaydi == kayit && olaylar.empty());
    komut(loop, "demo kapat"); j = satir(loop); KONTROL("demo kapandı", var(j, "\"demo\":false")); YAKIN("gerçek değer", alan(j, "sicaklik_C"), 10, 0.06);
    KONTROL("geçmiş duruyor", ist.d.gecmisAdet >= nokta && ist.d.rakim == 100); }

  // Elektrik kesintisi: günün değerleri aynı gün geri gelir, ertesi gün "dün" olur, üç gün sonra atılır
  sahteHafiza.clear();
  { using namespace kesinti1; setup(); komut(loop, "saat 2026-12-23 12:00:00"); sicaklik = 4; gec(loop, 20); sicaklik = 14; es(loop, 50, 10); gec(loop, 700); sicaklik = 9; }
  { using namespace kesinti2; setup(); gec(loop, 20); YAKIN("en düşük geri geldi", ist.d.sicaklikEnAz, 4, 0.06); YAKIN("en yüksek geri geldi", ist.d.sicaklikEnCok, 14, 0.06); YAKIN("hamle geri geldi", ist.d.hamleGun, 50, 3);
    gec(loop, 43200); YAKIN("gece yarısı: dün", ist.d.dunEnCok, 14, 0.06); YAKIN("yeni gün", ist.d.sicaklikEnCok, 9, 0.06); KONTROL("yeni günde hamle sıfırlandı", ist.d.hamleGun == 0);
    KONTROL("12 saat durunca uyarı yok", !ist.d.uyari[U_DONMUYOR]); gec(loop, 43300); KONTROL("24 saat dönmedi", ist.d.uyari[U_DONMUYOR]);
    es(loop, 10, 10); gec(loop, 2); KONTROL("dönünce kalkar", !ist.d.uyari[U_DONMUYOR]); saatKur(2026, 12, 24, 0, 30, 0); gec(loop, 700); }
  { using namespace kesinti3; saatKur(2026, 12, 27, 8, 0, 0); setup(); gec(loop, 20); KONTROL("üç gün sonra dün bilinmez", isnan(ist.d.dunEnCok)); YAKIN("eski gün karışmaz", ist.d.sicaklikEnAz, 9, 0.06); }

  // Pervanesiz cihaz: rüzgâr değeri, sayfası ve uyarısı yok; ayar elektrik kesilince kalır
  sahteHafiza.clear();
  { using namespace pervanesiz1; setup(); KONTROL("fabrika ayarı: pervane var", ist.d.pervaneVar); es(loop, 70, 5); KONTROL("önce uyarı var", ist.d.uyari[U_TEHLIKE]);
    komut(loop, "sayfa"); KONTROL("rüzgâr sayfası var", sayfa == S_RUZGAR);
    komut(loop, "pervane yok"); std::string j = satir(loop);
    KONTROL("pervane yok: null", isnan(alan(j, "ruzgar_kmsa")) && isnan(alan(j, "hamle_kmsa")) && var(j, "\"ruzgar_seviye\":\"pervane yok\"") && !var(j, "rüzgâr"));
    KONTROL("rüzgâr sayfasından çıkar", sayfa == S_OZET && isnan(ist.d.hamleGun)); komut(loop, "sayfa"); KONTROL("rüzgâr sayfası atlanır", sayfa == S_GRAFIK);
    komut(loop, "sayfa"); komut(loop, "sayfa"); KONTROL("sayfa döngüsü", sayfa == S_OZET);
    es(loop, 100, 5); es(loop, 400, 8); KONTROL("darbe gelse de uyarı yok", !ist.d.uyari[U_FIRTINA] && !ist.d.uyari[U_PARAZIT] && isnan(ist.d.hamleGun));
    komut(loop, "demo ac"); gec(loop, 120); j = satir(loop); KONTROL("demoda da yok", var(j, "\"demo\":true") && isnan(alan(j, "hamle_kmsa"))); komut(loop, "demo kapat");
    gec(loop, 90000); KONTROL("25 saat sonra 'dönmedi' yok", rzg.hata == RZG_DONMUYOR && !ist.d.uyari[U_DONMUYOR]); }
  { using namespace pervanesiz2; setup(); gec(loop, 20); KONTROL("ayar kalıcı", !ist.d.pervaneVar && isnan(ist.d.hamleGun)); gec(loop, 90000);
    komut(loop, "pervane yo"); KONTROL("yanlış yazım değiştirmez", !ist.d.pervaneVar);
    komut(loop, "pervane var"); gec(loop, 5); KONTROL("açılınca hemen 'dönmedi' demez", ist.d.pervaneVar && !ist.d.uyari[U_DONMUYOR] && ist.d.ruzgar.ort == 0);
    es(loop, 70, 5); KONTROL("açılınca uyarı döner", ist.d.uyari[U_TEHLIKE]); }

  // Yanlış sensör satılırsa (BMP280) anlaşılır; 0x77 adresi de bulunur
  { using namespace bmpli; sensorTak(0x77, 0x58); setup(); gec(loop, 20); std::string j = satir(loop);
    KONTROL("BMP280 tanındı", var(j, "BMP280") && sensorAdres() == 0x77); KONTROL("nem null", isnan(alan(j, "nem")) && isnan(alan(j, "cig_C")));
    YAKIN("sıcaklık yine var", alan(j, "sicaklik_C"), 9, 0.06); KONTROL("ayrıca 'yanıt yok' demez", !var(j, "yanıt yok")); }

  return bitir("test_program");
}
