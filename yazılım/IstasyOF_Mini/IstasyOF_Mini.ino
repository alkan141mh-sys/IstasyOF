// ============================================================================
//  İstasyOF Mini hava istasyonu - ESP32 yazılımı (5.000 TL'lik sürüm)
//  Ek kütüphane gerekmez: yalnız Arduino IDE ve "esp32" kart paketi.
//  Ayarlar: ayarlar.h      Kurulum ve komutlar: OKU_BENI.md
//  Wi-Fi ve Bluetooth hiç açılmaz; veri USB'den ve SD karttan alınır.
// ============================================================================
#include <SPI.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "ayarlar.h"
#include "istasyon.h"
#include "hesap.h"
#include "sensor.h"
#include "ruzgar.h"
#include "tft.h"
#include "saat.h"
#include "kayit.h"
#include "demo.h"

static Istasyon ist;                  // gerçek ölçümler; demo sırasında da çalışır
static Istasyon* demo = nullptr;      // açıksa ekran ve USB bunu gösterir
static Istasyon& gosterilen() { return demo ? *demo : ist; }
static Preferences hafiza;
static Sayfa sayfa = S_OZET;
static uint32_t sonSaniye = 0, sonBasma = 0, sonYazma = 0, demoBas = 0;
static bool yayin = true, cizilsin = true, bekciVar = false;
static bool oncekiUyari[UYARI_SAYISI] = {false};

// ---------------------------------------------------------------- kalıcı hafıza
static void kaliciYaz() {
  if (!ist.d.zaman.gecerli) return;
  Kalici k = ist.kalici(); hafiza.putBytes("gun", &k, sizeof k);
  sonYazma = millis();
}

static void kaliciOku() {
  Kalici k;
  if (hafiza.getBytesLength("gun") == sizeof k && hafiza.getBytes("gun", &k, sizeof k) && k.surum == 2) ist.geriYukle(k);
  ist.d.rakimAyarli = hafiza.isKey("rakim"); ist.d.rakim = hafiza.getFloat("rakim", 0);
  yayin = hafiza.getBool("yayin", true);
  ist.pervaneAyarla(hafiza.getBool("pervane", true));
}

// ------------------------------------------------------------------------ demo
static void demoAyarla(bool ac) {
  delete demo; demo = nullptr;
  if (!ac) return;
  demo = new Istasyon(); demoBas = millis();
  Durum& d = demo->d; d.demo = true;
  d.rakim = ist.d.rakim; d.rakimAyarli = ist.d.rakimAyarli;
  d.zaman = ist.d.zaman; d.utc = ist.d.utc; d.calismaSn = ist.d.calismaSn;
  demo->demoGecmisi(); demo->pervaneAyarla(ist.d.pervaneVar);
}

// --------------------------------------------------------------------- ayarlar
static void sayfaIleri() { sayfa = sonrakiSayfa(sayfa, ist.d); sonBasma = millis(); cizilsin = true; }

static void pervaneKur(bool var) {
  if (var && !ist.d.pervaneVar) ruzgarBasla();        // kapalıyken biriken "dönmedi" süresi silinsin
  ist.pervaneAyarla(var); if (demo) demo->pervaneAyarla(var);
  if (!var && sayfa == S_RUZGAR) sayfa = S_OZET;
  hafiza.putBool("pervane", var); kaliciYaz();
}

// --------------------------------------------------------------- USB çıktısı
static void jsonSayi(const char* ad, float v, int ond = 1) {
  if (isnan(v)) Serial.printf(",\"%s\":null", ad); else Serial.printf(",\"%s\":%.*f", ad, ond, v);
}

static void veriSatiri() {
  const Durum& d = gosterilen().d; const Zaman& u = d.utc;
  if (u.gecerli) Serial.printf("{\"utc\":\"%04d-%02d-%02dT%02d:%02d:%02dZ\"", u.yil, u.ay, u.gun, u.saat, u.dk, u.sn);
  else Serial.print("{\"utc\":null");
  jsonSayi("sicaklik_C", d.sicaklik); jsonSayi("nem", d.nem, 0); jsonSayi("cig_C", d.cig);
  jsonSayi("basinc_hPa", d.basincDeniz); jsonSayi("egilim_3sa", d.basincEgilim);
  jsonSayi("ruzgar_kmsa", d.ruzgar.ort, 0); jsonSayi("hamle_kmsa", d.ruzgar.enHamle, 0);
  Serial.printf(",\"ruzgar_seviye\":\"%s\"", d.pervaneVar ? seviyeAdi(d.ruzgar.seviye) : "pervane yok");
  Serial.print(",\"uyari\":["); bool ilk = true;
  for (int i = 0; i < UYARI_SAYISI; i++) if (d.uyari[i]) { Serial.printf("%s\"%s\"", ilk ? "" : ",", uyariMetni((Uyari)i)); ilk = false; }
  Serial.printf("],\"demo\":%s}\n", d.demo ? "true" : "false");
}

// -------------------------------------------------------------- USB komutları
static void yardim() {
  Serial.print(
    "Komutlar:\n"
    "  durum                     her şeyin özeti\n"
    "  saat 2026-12-23 14:30:00  saati ayarla (Türkiye saati)\n"
    "  rakim 35                  sensörün denizden yüksekliği, metre\n"
    "  tara                      sensör kablosundaki I2C adreslerini ara\n"
    "  pervane                   sayılan darbe: elle bir tur çevirince 2 artmalı\n"
    "  pervane yok / pervane var rüzgâr ölçümünü kapat, aç\n"
    "  yayin ac / yayin kapat    düzenli veri satırları\n"
    "  demo ac / demo kapat      sensörsüz gösterim\n"
    "  sayfa                     sonraki ekran sayfası\n");
}

static void sayiYaz(const char* ad, float v, const char* birim) {
  if (isnan(v)) Serial.printf("  %s: YOK\n", ad); else Serial.printf("  %s: %.1f %s\n", ad, v, birim);
}

static void durumYaz() {
  const Durum& d = gosterilen().d;
  Serial.printf("Saat: %s, saat modülü %s\n", d.zaman.gecerli ? "ayarlı" : "AYARLI DEĞİL", saatModulVar() ? "var" : "YOK");
  Serial.printf("SD kart: %s, yazılan satır %lu\n", kayitVar() ? "var" : "YOK", (unsigned long)kayitAdedi());
  Serial.printf("Rakım: %.0f m%s\n", d.rakim, d.rakimAyarli ? "" : " (ayarlanmadı)");
  Serial.printf("Sensör: %s, adres 0x%02X, hatalı okuma %lu\n", sensorAdi(sensorTur()), sensorAdres(), (unsigned long)ist.d.hataSayisi);
  sayiYaz("Sıcaklık", d.sicaklik, "°C"); sayiYaz("Nem", d.nem, "%"); sayiYaz("Yerel basınç", d.basincYerel, "hPa");
  if (!d.pervaneVar) Serial.println("  Pervane: takılı değil, rüzgâr ölçülmüyor");
  else {
    sayiYaz("Rüzgâr (1 dk)", d.ruzgar.ort, "km/sa"); sayiYaz("En büyük hamle (5 dk)", d.ruzgar.enHamle, "km/sa");
    Serial.printf("  Rüzgâr seviyesi: %s\n", seviyeAdi(d.ruzgar.seviye));
  }
  Serial.printf("Çalışma: %lu sn, boş bellek %u bayt%s\n", (unsigned long)d.calismaSn, (unsigned)ESP.getFreeHeap(), d.demo ? ", DEMO AÇIK" : "");
}

static void komutIsle(char* s) {
  int a, b, c, e, f, g; float v; char k[12];
  while (*s == ' ') s++;
  for (int n = strlen(s); n && (s[n - 1] == ' ' || s[n - 1] == '\r'); ) s[--n] = 0;
  if (!*s) return;
  int n = sscanf(s, "saat %d-%d-%d %d:%d:%d", &a, &b, &c, &e, &f, &g);
  if (n >= 5) {
    if (n == 5) g = 0;
    if (!tarihDogru(a, b, c, e, f, g)) Serial.println("Bu tarih ya da saat geçerli değil.");
    else if (saatKur(a, b, c, e, f, g)) Serial.println("Saat ayarlandı.");
    else Serial.println("Saat ayarlandı ama saat modülü yanıt vermiyor: elektrik kesilince unutulur.");
  } else if (sscanf(s, "rakim %f", &v) == 1) {
    if (!(v >= -100 && v <= 5000)) { Serial.println("Metre olarak -100 ile 5000 arasında yaz."); return; }
    ist.rakimAyarla(v); if (demo) demo->rakimAyarla(v);
    hafiza.putFloat("rakim", v); Serial.printf("Rakım %.0f m.\n", v);
  } else if (!strcmp(s, "tara")) {
    uint8_t ad[8]; int m = sensorTara(ad, 8);
    for (int i = 0; i < m; i++) Serial.printf("  0x%02X%s\n", ad[i], ad[i] == 0x76 || ad[i] == 0x77 ? "  BME280 adresi" : "");
    if (!m) Serial.println("  Hiç yanıt yok. 3,3 V, GND, SDA ve SCL kablolarına bak.");
  } else if (!strcmp(s, "pervane")) {
    Serial.printf("  Darbe: %lu, %lu saniyedir dönmüyor\n", (unsigned long)ruzgarDarbe(), (unsigned long)rzg.durgunSn);
    sayiYaz("Son 3 saniye", rzg.hamle, "km/sa");
    if (!ist.d.pervaneVar) Serial.println("  Pervane kapalı. Taktıysan: pervane var");
  } else if (!strcmp(s, "pervane yok") || !strcmp(s, "pervane var")) {
    pervaneKur(!strcmp(s, "pervane var"));
    Serial.println(ist.d.pervaneVar ? "Pervane var: rüzgâr ölçülüyor." : "Pervane yok: rüzgâr gösterilmez, RÜZGÂR UYARISI VERİLMEZ.");
  } else if (sscanf(s, "yayin %11s", k) == 1) {
    yayin = !strcmp(k, "ac"); hafiza.putBool("yayin", yayin); Serial.println(yayin ? "Yayın açık." : "Yayın kapalı.");
  } else if (sscanf(s, "demo %11s", k) == 1) {
    bool ac = !strcmp(k, "ac"); if (ac != (demo != nullptr)) demoAyarla(ac);
    Serial.println(ac ? "Demo açık: değerler uydurma, kayda geçmez." : "Demo kapalı.");
  } else if (!strcmp(s, "sayfa")) { sayfaIleri();
  } else if (!strcmp(s, "durum")) durumYaz();
  else yardim();
  cizilsin = true;
}

static void seriOku() {
  static char b[80]; static int n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { b[n] = 0; n = 0; komutIsle(b); }
    else if (n < (int)sizeof b - 1) b[n++] = c;
  }
}

// --------------------------------------------------------------------- düğme
static void dugmeOku() {
  static bool basili = false; static uint32_t degisim = 0;
  bool simdi = digitalRead(PIN_DUGME) == LOW; uint32_t t = millis();
  if (simdi == basili || t - degisim <= 40) return;
  basili = simdi; degisim = t;
  if (basili) sayfaIleri();
}

// --------------------------------------------------------------------- sensör
static void olcumAl(uint32_t ms) {
  BmeOlcum o;
  if (!sensorIsle(o)) return;
  if (isnan(o.sicaklik)) { ist.hata(); return; }
  ist.olcum(SICAKLIK, o.sicaklik + DUZELT_SICAKLIK, ms);
  if (!isnan(o.basinc)) ist.olcum(BASINC, o.basinc + DUZELT_BASINC, ms); else ist.hata();
  if (!isnan(o.nem)) { float n = o.nem + DUZELT_NEM; ist.olcum(NEM, n < 0 ? 0 : n > 100 ? 100 : n, ms); }
  else if (sensorTur() == SENSOR_BME280) ist.hata();
}

// ----------------------------------------------------------- her saniye bir kez
static void saniyeIsle(uint32_t ms) {
  Durum& d = ist.d;
  d.calismaSn++;
  saatIsle();
  d.sdVar = kayitVar(); d.kayitAdet = kayitAdedi(); d.sensor = sensorTur(); d.sensorAdres = sensorAdres();
  ist.ruzgar(rzg);
  ist.saniye(ms, saatYerel(), saatUtc());
  if (demo) {
    uint32_t s = (ms - demoBas) / 1000 + 1;
    for (int k = 0; k < KANAL_SAYISI; k++) demo->olcum((Kanal)k, demoDeger((Kanal)k, s), ms);
    demo->d.calismaSn = d.calismaSn;
    demo->ruzgar(demoRuzgar(s));
    demo->saniye(ms, d.zaman, d.utc);
  }

  for (int i = 0; !demo && i < UYARI_SAYISI; i++) if (d.uyari[i] != oncekiUyari[i]) {
    oncekiUyari[i] = d.uyari[i];
    char b[80]; snprintf(b, sizeof b, "%s: %s", d.uyari[i] ? "BASLADI" : "BITTI", uyariMetni((Uyari)i));
    if (i != U_SD) kayitOlay(d, b);
  }
  if (!demo && d.calismaSn % 60 == 0) kayitDakika(d);
  kayitIsle();
  if (yayin && d.calismaSn % YAYIN_PERIYOT_SN == 0) veriSatiri();
  if (ms - sonYazma > 600000) kaliciYaz();            // hafızayı yıpratmamak için 10 dakikada bir
  if (sayfa != S_OZET && ms - sonBasma > SAYFA_DONUS_SN * 1000UL) sayfa = S_OZET;
  cizilsin = true;
}

void setup() {
  Serial.setTxBufferSize(1024); Serial.begin(115200);
  pinMode(PIN_DUGME, INPUT_PULLUP);
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);
  pinMode(PIN_EKRAN_CS, OUTPUT); digitalWrite(PIN_EKRAN_CS, HIGH);
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI);
  tftBasla();
  hafiza.begin("istasyofmini", false);
  saatBasla(); kayitBasla(); kaliciOku(); sensorBasla(); ruzgarBasla();
  if (DEMO_ILE_BASLA) demoAyarla(true);
  Serial.println("\nİstasyOF Mini açıldı. Komutlar için: yardim");

  // Program takılırsa 20 saniye sonra kendini yeniden başlatır
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t w = {.timeout_ms = 20000, .idle_core_mask = 1, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);
#else
  esp_task_wdt_init(20, true);
#endif
  bekciVar = esp_task_wdt_add(NULL) == ESP_OK;
  sonSaniye = millis();
}

void loop() {
  if (bekciVar) esp_task_wdt_reset();
  uint32_t ms = millis();
  olcumAl(ms); ruzgarIsle(ms); seriOku(); dugmeOku();
  if (ms - sonSaniye >= 1000) { sonSaniye += 1000; if (ms - sonSaniye > 5000) sonSaniye = ms; saniyeIsle(ms); }
  if (cizilsin) { cizilsin = false; tftCiz(sayfa, gosterilen().d); }
  delay(5);
}
