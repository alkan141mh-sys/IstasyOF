// Kart yazılımının tamamını sahte donanım ve sahte saatle dener.
#include "../IstasyOF_Goz/IstasyOF_Goz.ino"
#include <Preferences.h>
#include <esp_camera.h>
#include <vector>
#include "kontrol.h"
#include "ruzgar.h"
#include "silecek.h"
#include "yon.h"
#include <Wire.h>

static uint32_t saat = 0;
uint32_t sahteMs() { return saat; }
static double darbeHz = 0, siradakiMs = 0;      // pervane: saniyedeki darbe
static uint32_t us = 0;
uint32_t micros() { return us; }
// Saat ilerlerken pervane darbeleri de gelir (kart o sırada başka iş yapsa bile)
void sahteBekle(uint32_t ms) {
  uint32_t son = saat + ms;
  if (darbeHz > 0 && kesme) {
    siradakiMs -= ms;
    while (siradakiMs <= 0) { us = (uint32_t)(int64_t)((son + siradakiMs) * 1000.0); pin[PIN_PERVANE] = LOW; kesme(); pin[PIN_PERVANE] = HIGH; siradakiMs += 1000 / darbeHz; }
  }
  saat = son;
}
HardwareSerial Serial, Serial1;
static int kamHata = 0, acikFb = 0, cekim = 0;
static std::vector<uint32_t> cekimMs;
static uint8_t resim[5000];
static camera_fb_t fb{resim, sizeof resim};
int esp_camera_init(const camera_config_t*) { return kamHata; }
int esp_camera_deinit() { return 0; }
camera_fb_t* esp_camera_fb_get() { sahteBekle(40); if (kamHata) return nullptr; acikFb++; cekim++; cekimMs.push_back(saat); return &fb; }
void esp_camera_fb_return(camera_fb_t*) { acikFb--; }

static int darbeUs() { return (int)(ledc[4] * 1e6 / 50 / 16384 + 0.5); }
static float mvOlustur(float c) { float r = 10000 * exp(3950 * (1 / (c + 273.15) - 1 / 298.15)); return 3300 * r / (r + 10000); }
static void baslat() { pin.clear(); ledc.clear(); Serial.giden = Serial1.giden = ""; kamHata = 0; ntcMv = mvOlustur(20); setup(); }
static void ilerle(uint32_t ms) { uint32_t son = saat + ms; while ((int32_t)(saat - son) < 0) loop(); }
static std::string cerceve(const std::string& m) { char b[9]; snprintf(b, sizeof b, "*%04X\n", crc16((const uint8_t*)m.data(), m.size())); return "#" + m + b; }
static std::string sor(const std::string& m) { Serial1.giden = ""; Serial1.gelen += cerceve(m); ilerle(20); return Serial1.giden; }
static bool var(const std::string& a, const char* b) { return a.find(b) != std::string::npos; }

static void isiticiTesti() {
  YAKIN("NTC 25 °C", ntcSicaklik(1650), 25, 0.01);
  for (float t = -20; t <= 70; t += 5) YAKIN("NTC gidiş dönüş", ntcSicaklik(mvOlustur(t)), t, 0.05);
  YAKIN("güç: soğuk", isiGuc(0, 30), 1, 0);
  YAKIN("güç: yarım", isiGuc(26, 30), 0.5, 1e-6);
  YAKIN("güç: sıcak", isiGuc(35, 30), 0, 0);
  baslat();
  KONTROL("20 °C'de ısıtır", (ilerle(1500), isi.guc == 1));
  ntcMv = mvOlustur(26); ilerle(3000);
  uint32_t yanan = 0, bas = saat;
  while (saat - bas < 20000) { uint32_t o = saat; loop(); if (pin[PIN_ISITICI]) yanan += saat - o; }
  YAKIN("yarım güçte zamanın yarısı", yanan / 20000.0, 0.5, 0.03);
  ntcMv = 3250; ilerle(1100);
  KONTROL("NTC kopunca kapanır", !pin[PIN_ISITICI] && isi.hata == ISI_NTC_KOPUK && isnan(isi.camC));
  ntcMv = 20; ilerle(1100);
  KONTROL("NTC kısa olunca kapanır", !pin[PIN_ISITICI] && isi.hata == ISI_NTC_KISA);
  ntcMv = mvOlustur(62); ilerle(1100);
  KONTROL("aşırı sıcakta kapanır", !pin[PIN_ISITICI] && isi.hata == ISI_ASIRI);
  isi.hedef = 70; ntcMv = mvOlustur(55); ilerle(1100);
  KONTROL("50 °C'ye inmeden açılmaz", isi.guc == 0);
  ntcMv = mvOlustur(48); ilerle(1100);
  KONTROL("50 °C altında açılır", isi.guc > 0);
  // Isıtıcı çalışıyor ama cam ısınmıyor
  baslat(); ntcMv = mvOlustur(5); ilerle(290000);
  KONTROL("5 dakika dolmadan açık", isi.guc == 1);
  ilerle(15000);
  KONTROL("ısınmazsa kapanır", isi.guc == 0 && isi.hata == ISI_ISINMIYOR && !pin[PIN_ISITICI]);
  ilerle(1790000);
  KONTROL("yarım saat kapalı kalır", isi.guc == 0);
  ilerle(30000);
  KONTROL("yarım saat sonra yeniden dener", isi.guc == 1);
  // Isınan ama hedefe varamayan cam hata sayılmaz
  baslat(); ntcMv = mvOlustur(0); ilerle(60000); ntcMv = mvOlustur(12); ilerle(3600000);
  KONTROL("rüzgârlı soğukta tam güç hata değil", isi.guc == 1 && isi.hata == ISI_TAMAM);
  sor("isitici kapali"); ilerle(1100);
  KONTROL("komutla kapanır", isi.guc == 0 && !pin[PIN_ISITICI]);
}

static void silecekTesti() {
  kalici.clear(); baslat();
  KONTROL("açılışta servoya darbe yok", ledc[4] == 0);
  KONTROL("ayarsızken silmez", var(sor("sil"), "ayarsiz") && ledc[4] == 0);
  KONTROL("yakın uçlar kabul edilmez", var(sor("silecek_ayar 1500 1600"), "hata"));
  KONTROL("aralık dışı kabul edilmez", var(sor("silecek_ayar 100 1600"), "hata") && var(sor("servo 3000"), "hata"));
  KONTROL("ayar yazılır", var(sor("silecek_ayar 811 2189"), "tamam") && kalici["park"] == 811 && kalici["son"] == 2189);
  ntcMv = mvOlustur(1); ilerle(1100);
  KONTROL("donmuş camı silmez", var(sor("sil"), "donmus") && ledc[4] == 0);
  ntcMv = 3250; ilerle(1100);
  KONTROL("sıcaklık bilinmiyorsa silmez", var(sor("sil"), "sicaklik_yok"));
  ntcMv = mvOlustur(20); ilerle(1100);
  KONTROL("silme başlar", var(sor("sil"), "tamam"));
  int en = 0, onceki = 0, sicrama = 0; bool isiKapali = true; uint32_t bas = saat;
  while (silecekMesgul()) { loop(); int d = darbeUs(); if (d) { en = std::max(en, d); if (onceki) sicrama = std::max(sicrama, abs(d - onceki)); onceki = d; } if (silecekMesgul() && pin[PIN_ISITICI]) isiKapali = false; }
  YAKIN("uca kadar gider", en, 2189, 2);
  YAKIN("parka döner", onceki, 811, 2);
  KONTROL("ani sıçrama yok", sicrama < 100);
  KONTROL("silerken ısıtıcı kapalı", isiKapali);
  KONTROL("sonunda servo susar", ledc[4] == 0);
  KONTROL("ilk silme 3 saniyeden kısa", saat - bas < 3000);
  bas = saat; silecekSil(false); while (silecekMesgul()) loop();
  KONTROL("sonraki silme 2,1 saniyeden kısa", saat - bas < 2100);
  sor("servo 1500"); ilerle(13000);
  KONTROL("ayar konumunda 10 s sonra susar", ledc[4] == 0);
  baslat();
  KONTROL("ayar elektrik kesilince kalır", silAyar.park == 811 && silAyar.son == 2189);
}

static double hzBul(double kmsa) { return kmsa / ruzgarKmsa(1) * MIKNATIS; }

static void ruzgarTesti() {
  // 44 mm yarıçapta saniyede 1 tur: 0,2765 m/s kepçe hızı, 3 katı rüzgâr, 2,986 km/sa
  YAKIN("tur -> km/sa", ruzgarKmsa(1), 2.986, 0.001);
  KONTROL("160 km/sa parazit sanılmaz (katsayı 2,5 çıksa bile)", 160 * KEPCE_K / 2.5f < RUZGAR_EN_COK);
  KONTROL("seviye sınırları", seviyeBul(38.9f) == SEV_SAKIN && seviyeBul(39) == SEV_DIKKAT && seviyeBul(61.9f) == SEV_DIKKAT && seviyeBul(62) == SEV_TEHLIKE && seviyeBul(89) == SEV_FIRTINA);
  baslat(); darbeHz = 0; ilerle(5000);
  KONTROL("dönmezken sakin", rzg.hamle == 0 && rzg.seviye == SEV_SAKIN && rzg.hata == RZG_TAMAM);
  for (double v : {10.0, 35.0, 50.0, 75.0, 120.0, 160.0}) {
    baslat(); darbeHz = hzBul(v); ilerle(70000);
    YAKIN("hamle", rzg.hamle, v, 0.6); YAKIN("ortalama", rzg.ort, v, 0.6);
    KONTROL("seviye", rzg.seviye == seviyeBul(v));
  }
  KONTROL("durum satırında", var(sor("durum"), "\"seviye\":\"firtina\"") && var(Serial1.giden, "\"en_hamle\":160"));
  // Ani hamle birkaç saniyede görülür, geçince 5 dakika tutulur
  baslat(); darbeHz = hzBul(20); ilerle(60000);
  darbeHz = hzBul(80); uint32_t bas = saat;
  while (rzg.seviye != SEV_TEHLIKE && saat - bas < 10000) loop();
  KONTROL("tehlike 3 saniyede görülür", saat - bas <= 3000);
  ilerle(3000); darbeHz = hzBul(20); ilerle(4 * 60000);
  KONTROL("hamle geçince seviye tutulur", rzg.seviye == SEV_TEHLIKE && rzg.hamle < 25);
  ilerle(70000);
  KONTROL("5 dakika sonra düşer", rzg.seviye == SEV_SAKIN);
  // Yarım saniyelik sıçrama tehlike sayılmaz
  darbeHz = hzBul(90); ilerle(500); darbeHz = hzBul(20); ilerle(5000);
  KONTROL("çok kısa sıçrama tehlike değil", rzg.seviye == SEV_SAKIN);
  // Fotoğraf ve silme sırasında sayım aksamaz
  kalici["park"] = 811; kalici["son"] = 2189; baslat(); darbeHz = hzBul(70); ilerle(5000);
  sor("olc no=5 sil=1 bekle=3"); float en = 999, enB = 0;
  while (olcDurum != OLC_BOS) { loop(); en = std::min(en, rzg.hamle); enB = std::max(enB, rzg.hamle); }
  KONTROL("fotoğraf çekerken sayım aksamaz", en > 68 && enB < 72);
  // Parazit
  baslat(); darbeHz = 3000; ilerle(5000);
  KONTROL("sık darbe parazit sayılır", rzg.hata == RZG_PARAZIT && rzg.seviye == SEV_BILINMIYOR);
  darbeHz = hzBul(20); ilerle(50000);
  KONTROL("parazitten sonra 1 dakika güvenmez", rzg.seviye == SEV_BILINMIYOR);
  ilerle(20000);
  KONTROL("parazit geçince düzelir, tehlike bırakmaz", rzg.seviye == SEV_SAKIN && rzg.hata == RZG_TAMAM);
  uint32_t n0 = saat; darbeHz = 0; ilerle(4000);
  for (int i = 0; i < 500; i++) { us = saat * 1000; kesme(); ilerle(10); }      // uç hâlâ yüksek: iğne parazit
  KONTROL("iğne gibi parazit sayılmaz", rzg.hamle == 0 && saat - n0 > 5000);
  // Hiç dönmezse
  baslat(); darbeHz = hzBul(10); ilerle(5000); darbeHz = 0;
  auto atla = [](uint32_t sn) { for (uint32_t i = 0; i < sn / 10; i++) { saat += 10000; ruzgarAdim(saat); } };
  atla(DONMEZSE_SAAT * 3600 - 60);
  KONTROL("24 saat dolmadan uyarmaz", rzg.hata == RZG_TAMAM);
  atla(120);
  KONTROL("24 saat dönmezse uyarır", rzg.hata == RZG_DONMUYOR && var(sor("durum"), "donmuyor"));
  darbeHz = hzBul(10); ilerle(2000);
  KONTROL("dönünce uyarı kalkar", rzg.hata == RZG_TAMAM);
  // millis başa dönerken
  saat = 0xFFFFFFFFu - 3000; baslat(); darbeHz = hzBul(50); ilerle(8000);
  YAKIN("saat başa dönerken hamle", rzg.hamle, 50, 0.6);
  darbeHz = 0;
}

static void yonTesti() {
  auto ada = [](float d, const char* a) { return !strcmp(yonAdi(d), a); };
  KONTROL("8 yön", ada(0, "kuzey") && ada(45, "kuzeydogu") && ada(90, "dogu") && ada(135, "guneydogu") && ada(180, "guney") && ada(225, "guneybati") && ada(270, "bati") && ada(315, "kuzeybati"));
  KONTROL("yön sınırları", ada(22.4f, "kuzey") && ada(22.6f, "kuzeydogu") && ada(337.6f, "kuzey") && ada(359.9f, "kuzey"));
  auto cevir = [](float d) { sahteAci = fmodf((YON_TERS ? 360 - d : d) + 720, 360); };
  sahteAS5600 = sahteMiknatis = true; kalici.erase("kuzey");
  baslat(); darbeHz = hzBul(20); cevir(100); ilerle(70000);
  KONTROL("kuzey ayarlanmadan yön yok", !yon.var && yon.hata == YON_AYARSIZ && var(sor("durum"), "\"yon\":null") && var(Serial1.giden, "\"yon_hata\":\"ayarsiz\""));
  KONTROL("kuzey ayarı", var(sor("kuzey"), "tamam") && kalici.count("kuzey"));
  ilerle(2000);
  KONTROL("ayarlanan yer kuzeydir", yon.var && yon.anlik == 0 && var(sor("durum"), "\"yon\":\"kuzey\",\"yon_derece\":0"));
  for (float d : {45.0f, 90.0f, 200.0f, 315.0f, 359.0f}) {
    cevir(100 + d); ilerle(200000);
    YAKIN("yön", yon.derece, d, 0.3);
    YAKIN("anlık", yon.anlik, d, 1);
  }
  KONTROL("bilinen yönle ayar", (cevir(30), ilerle(500), var(sor("kuzey 135"), "tamam")));
  ilerle(2000); YAKIN("ok ucu 135'te", yon.derece, 135, 0.2);
  KONTROL("bozuk açı kabul edilmez", var(sor("kuzey 400"), "hata") && var(sor("kuzey -5"), "hata"));
  baslat(); darbeHz = hzBul(20); ilerle(70000);
  YAKIN("kuzey ayarı elektrik kesilince kalır", yon.derece, 135, 0.2);
  // Kuzeyin iki yanında salınım: ortalama güney çıkmamalı
  cevir(30); sor("kuzey");
  for (int i = 0; i < 200; i++) { cevir(30 + (i % 2 ? 20 : -20)); ilerle(1000); }
  KONTROL("kuzeyin iki yanında ortalama kuzey", yon.var && !yon.degisken && ada(yon.derece, "kuzey"));
  for (int i = 0; i < 300; i++) { cevir(30 + 90 * (i % 4)); ilerle(1000); }
  KONTROL("dört yana dönerse değişken", yon.degisken && var(sor("durum"), "\"yon\":\"degisken\",\"yon_derece\":null"));
  darbeHz = 0; ilerle(130000);
  KONTROL("rüzgâr yokken yön yazılmaz", !yon.var && yon.hata == YON_TAMAM && var(sor("durum"), "\"yon\":null"));
  darbeHz = hzBul(10); ilerle(130000);
  KONTROL("ok dönmeyebilecek kadar hafif rüzgârda yön yazılmaz", !yon.var && yon.hata == YON_TAMAM && rzg.ort > 7);
  darbeHz = hzBul(18); ilerle(130000);
  KONTROL("rüzgâr sınırı geçince yön yazılır", yon.var);
  // Arızalar
  darbeHz = hzBul(20); cevir(75); ilerle(300000);
  kacanOkuma = 3; ilerle(1500);
  KONTROL("birkaç okuma kaçınca yön kaybolmaz", yon.var && yon.hata == YON_TAMAM);
  sahteAS5600 = false; ilerle(5000);
  KONTROL("kablo kopunca", !yon.var && yon.anlik == -1 && yon.hata == YON_KOPUK && var(sor("kuzey"), "hata"));
  KONTROL("yön kopukken pervane sayar", rzg.seviye == SEV_SAKIN && fabs(rzg.hamle - 20) < 1);
  sahteAS5600 = true; ilerle(6000);
  KONTROL("bağlanınca geri gelir", yon.var && ada(yon.derece, "kuzeydogu"));
  sahteMiknatis = false; ilerle(1000);
  KONTROL("mıknatıs yoksa", !yon.var && yon.hata == YON_MIKNATIS_YOK);
  sahteMiknatis = true; ilerle(1000);
  auto atla = [](uint32_t sn) { for (uint32_t i = 0; i < sn; i++) { saat += 1000; yonAdim(saat); } };
  rzg.ort = 20; atla(YON_TAKILI_SAAT * 3600 - 60);
  KONTROL("süre dolmadan takılı demez", yon.hata == YON_TAMAM);
  atla(120);
  KONTROL("rüzgârda kıpırdamazsa takılı", yon.hata == YON_TAKILI && !yon.var);
  cevir(90); atla(2);
  KONTROL("kıpırdayınca düzelir", yon.hata == YON_TAMAM);
  rzg.ort = 0; atla(YON_TAKILI_SAAT * 7200);
  KONTROL("rüzgârsızken takılı sayılmaz", yon.hata == YON_TAMAM);
  saat = 0xFFFFFFFFu - 3000; baslat(); darbeHz = hzBul(50); ilerle(8000);
  KONTROL("saat başa dönerken yön sürer", yon.var);
  darbeHz = 0;
}

static void protokolTesti() {
  KONTROL("CRC örneği", crc16((const uint8_t*)"123456789", 9) == 0x29B1);
  baslat();
  KONTROL("durum yanıtı", var(sor("durum"), "\"is\":\"bos\"") && Serial1.giden[0] == '#');
  Serial1.giden = ""; Serial1.gelen = "#durum*0000\n"; ilerle(20);
  KONTROL("yanlış CRC'ye susar", Serial1.giden.empty());
  Serial1.gelen = "durum\n"; ilerle(20);
  KONTROL("RS485'te CRC'siz komuta susar", Serial1.giden.empty());
  Serial1.gelen = std::string("\x00\xff#dur\x80", 7) + cerceve("durum"); ilerle(20);
  KONTROL("gürültüden sonra toparlanır", var(Serial1.giden, "surum"));
  Serial1.giden = ""; Serial1.gelen = "#" + std::string(5000, 'x') + "\n" + cerceve("durum"); ilerle(50);
  KONTROL("çok uzun satır taşmaz", var(Serial1.giden, "surum"));
  Serial.giden = ""; Serial.gelen = "durum\r\n"; ilerle(20);
  KONTROL("USB'de düz yazı", Serial.giden[0] == '{');
  KONTROL("bilinmeyen komut", var(sor("durumx"), "bilinmeyen"));
  KONTROL("en uzun yanıt sığar", sor("durum").size() < 900 && Serial1.giden.back() == '\n' && var(Serial1.giden, "\"silme\""));
}

static void olcumTesti() {
  kalici["park"] = 811; kalici["son"] = 2189; baslat();
  for (size_t i = 0; i < sizeof resim; i++) resim[i] = i * 7;
  resim[0] = 0xFF; resim[1] = 0xD8;
  KONTROL("ölçüm başlar", var(sor("olc no=77 sil=1 bekle=5"), "tamam"));
  KONTROL("meşgulken ikinci ölçüm olmaz", var(sor("olc no=78 sil=0"), "mesgul"));
  KONTROL("aynı istek yinelenirse tamam", var(sor("olc no=77 sil=1"), "tamam"));
  KONTROL("meşgulken parça verilmez", var(sor("parca 0 0 100"), "mesgul"));
  cekimMs.clear();
  while (olcDurum == OLC_SILIYOR) loop();
  KONTROL("silerken fotoğraf çekilmez", cekimMs.empty());
  uint32_t bitis = saat;
  while (olcDurum != OLC_BOS) loop();
  KONTROL("2 fotoğraf", fotoSayisi == 2 && foto[0].tur == 'b' && foto[1].tur == 'y');
  KONTROL("ilk fotoğraf silmeden yarım saniye içinde", cekimMs[0] - bitis < 500);
  YAKIN("yağmur fotoğrafı 5. saniyede", foto[1].ms, 5000, 60);
  KONTROL("kamera belleği geri verilir", acikFb == 0);
  std::string l = sor("fotolar");
  KONTROL("liste", var(l, "\"istek\":77") && var(l, "\"sil\":\"yapildi\"") && var(l, "5000"));
  std::string hepsi;
  while (hepsi.size() < 5000) {
    std::string y = sor("parca 1 " + std::to_string(hepsi.size()) + " 2048");
    size_t s = y.find('\n');
    int n, k, b; unsigned c;
    KONTROL("parça başlığı", sscanf(y.c_str(), "@%d %d %d %x", &n, &k, &b, &c) == 4 && y.size() == s + 1 + b);
    hepsi += y.substr(s + 1);
  }
  KONTROL("fotoğraf aynen gelir", hepsi.size() == 5000 && !memcmp(hepsi.data(), resim, 5000));
  KONTROL("olmayan parça", var(sor("parca 9 0 100"), "hata") && var(sor("parca 0 5000 100"), "hata") && var(sor("parca 0 0 0"), "hata"));
  // Donmuş camda ölçüm sürer ama silinmez
  ntcMv = mvOlustur(0); ilerle(1100); sor("olc no=80 sil=1 bekle=1");
  while (olcDurum != OLC_BOS) loop();
  KONTROL("donmuşta silmeden ölçer", fotoSayisi == 2 && var(sor("fotolar"), "\"sil\":\"donmus\""));
  // Kamera bozulursa
  kamHata = 1; sor("olc no=81 bekle=1");
  while (olcDurum != OLC_BOS) loop();
  KONTROL("kamera bozulunca fotoğraf yok, program sürer", fotoSayisi == 0 && !kameraVar && var(sor("durum"), "\"kamera\":false"));
  kamHata = 0; ilerle(61000);
  KONTROL("kamera bir dakikada geri gelir", kameraVar);
  // millis 49,7 günde başa döner
  saat = 0xFFFFFFFFu - 2000; sor("olc no=82 sil=1 bekle=5"); ntcMv = mvOlustur(20);
  uint32_t n = 0; while (olcDurum != OLC_BOS && n++ < 100000) loop();
  KONTROL("saat başa dönerken ölçüm biter", fotoSayisi == 2);
  sor("olc no=83 bekle=0"); ilerle(1000);
  KONTROL("bekle=0: tek fotoğraf", olcDurum == OLC_BOS && fotoSayisi == 1 && foto[0].tur == 'b');
}

int main() {
  isiticiTesti(); silecekTesti(); ruzgarTesti(); yonTesti(); protokolTesti(); olcumTesti();
  return bitir("test_kart");
}
