// ============================================================================
//  İstasyOF hava istasyonu - ESP32 yazılımı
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
#include "hat.h"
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
static float yazilanYagmur = 0;
static bool yazilanCanak = false;

// ---------------------------------------------------------------- kalıcı hafıza
static void kaliciYaz() {
  if (!ist.d.zaman.gecerli) return;
  Kalici k = ist.kalici(); hafiza.putBytes("gun", &k, sizeof k);
  yazilanYagmur = k.yagmurBugun; sonYazma = millis();
}

static void kaliciOku() {
  Kalici k;
  if (hafiza.getBytesLength("gun") == sizeof k && hafiza.getBytes("gun", &k, sizeof k) && k.surum == 1)
    ist.geriYukle(k, saatYerel());
  // Fırtınada elektrik kesilse de "çanağı kontrol et" uyarısı onaylanana kadar kalır
  yazilanCanak = hafiza.getBool("canak", false);
  ist.d.uyari[U_CANAK] = oncekiUyari[U_CANAK] = yazilanCanak;
  ist.d.kuzeyAyarli = hafiza.isKey("kuzey"); ist.d.kuzey = hafiza.getFloat("kuzey", 0);
  ist.d.rakimAyarli = hafiza.isKey("rakim"); ist.d.rakim = hafiza.getFloat("rakim", 0);
  yayin = hafiza.getBool("yayin", true);
}

// ------------------------------------------------------------------------ demo
static void demoAyarla(bool ac) {
  delete demo; demo = nullptr;
  if (!ac) return;
  demo = new Istasyon(); demoBas = millis();
  Durum& d = demo->d; d.demo = true;
  d.kuzey = ist.d.kuzey; d.kuzeyAyarli = ist.d.kuzeyAyarli; d.rakim = ist.d.rakim; d.rakimAyarli = ist.d.rakimAyarli;
  d.zaman = ist.d.zaman; d.utc = ist.d.utc; d.calismaSn = ist.d.calismaSn;
  demo->demoGecmisi();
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
  jsonSayi("ruzgar_kmsa", d.ruzgarSimdi); jsonSayi("ruzgar10_kmsa", d.ruzgar10); jsonSayi("hamle10_kmsa", d.hamle10);
  jsonSayi("yon", d.yon, 0); jsonSayi("yagmur_1sa_mm", d.yagmurVar ? d.yagmurSaat : NAN); jsonSayi("yagmur_bugun_mm", d.yagmurVar ? d.yagmurBugun : NAN);
  Serial.print(",\"uyari\":["); bool ilk = true;
  for (int i = 0; i < UYARI_SAYISI; i++) if (d.uyari[i]) { Serial.printf("%s\"%s\"", ilk ? "" : ",", uyariMetni((Uyari)i)); ilk = false; }
  Serial.printf("],\"demo\":%s}\n", d.demo ? "true" : "false");
}

// -------------------------------------------------------------- USB komutları
static void yardim() {
  Serial.print(
    "Komutlar:\n"
    "  durum                     her şeyin özeti\n"
    "  saat 2026-12-22 14:30:00  saati ayarla (Türkiye saati)\n"
    "  kuzey 12                  yön sensörünün kuzey işaretinin baktığı açı\n"
    "  rakim 35                  sensörün denizden yüksekliği, metre\n"
    "  tara                      hattaki sensör adreslerini ara (1-20)\n"
    "  oku 1 3 0 2               adres, işlev, register, adet: ham değer oku\n"
    "  yayin ac / yayin kapat    düzenli veri satırları\n"
    "  demo ac / demo kapat      sensörsüz gösterim\n"
    "  onayla                    fırtına sonrası uyarıyı kapat\n"
    "  yagmur sifirla            bugünün yağışını sıfırla\n"
    "  sayfa                     sonraki ekran sayfası\n");
}

static void durumYaz() {
  const Durum& d = gosterilen().d;
  Serial.printf("Saat: %s, saat modülü %s\n", d.zaman.gecerli ? "ayarlı" : "AYARLI DEĞİL", saatModulVar() ? "var" : "YOK");
  Serial.printf("SD kart: %s, yazılan satır %lu\n", kayitVar() ? "var" : "YOK", (unsigned long)kayitAdedi());
  Serial.printf("Kuzey: %.0f derece%s, rakım: %.0f m%s\n", d.kuzey, d.kuzeyAyarli ? "" : " (ayarlanmadı)", d.rakim, d.rakimAyarli ? "" : " (ayarlanmadı)");
  for (int k = 0; k < KANAL_SAYISI; k++)
    Serial.printf("  %s: adres %d, %s, hatalı okuma %lu\n", kanalAdi(k), SENSORLER[k].adres, d.kanalVar[k] ? "çalışıyor" : "YANIT YOK", (unsigned long)d.hataSayisi[k]);
  Serial.printf("Çalışma: %lu sn, boş bellek %u bayt%s\n", (unsigned long)d.calismaSn, (unsigned)ESP.getFreeHeap(), d.demo ? ", DEMO AÇIK" : "");
}

static void komutIsle(char* s) {
  int a, b, c, e, f, g; float v; char k[12];
  while (*s == ' ') s++;
  for (int n = strlen(s); n && (s[n - 1] == ' ' || s[n - 1] == '\r'); ) s[--n] = 0;
  if (!*s) return;
  if (sscanf(s, "saat %d-%d-%d %d:%d:%d", &a, &b, &c, &e, &f, &g) >= 5) {
    if (sscanf(s, "saat %*d-%*d-%*d %*d:%*d:%d", &g) != 1) g = 0;
    if (!tarihDogru(a, b, c, e, f, g)) Serial.println("Bu tarih ya da saat geçerli değil.");
    else if (saatKur(a, b, c, e, f, g)) Serial.println("Saat ayarlandı.");
    else Serial.println("Saat ayarlandı ama saat modülü yanıt vermiyor: elektrik kesilince unutulur.");
  } else if (sscanf(s, "kuzey %f", &v) == 1) {
    if (v < 0 || v > 360) { Serial.println("0 ile 360 arasında bir açı yaz."); return; }
    for (Istasyon* i : {&ist, demo}) if (i) { i->d.kuzey = v; i->d.kuzeyAyarli = true; }
    hafiza.putFloat("kuzey", v); Serial.printf("Kuzey %.0f derece.\n", v);
  } else if (sscanf(s, "rakim %f", &v) == 1) {
    if (v < -100 || v > 5000) { Serial.println("Metre olarak -100 ile 5000 arasında yaz."); return; }
    for (Istasyon* i : {&ist, demo}) if (i) i->rakimAyarla(v);
    hafiza.putFloat("rakim", v); Serial.printf("Rakım %.0f m.\n", v);
  } else if (sscanf(s, "oku %i %i %i %i", &a, &b, &c, &e) == 4) {
    uint16_t h[16];
    if (a < 1 || a > 247 || (b != 3 && b != 4) || c < 0 || c > 65535 || e < 1 || e > 16) { Serial.println("Örnek: oku 1 3 0 2"); return; }
    ModbusSonuc r = hatSor(a, b, c, e, h, 500);
    if (r != MB_TAMAM) { Serial.printf("Sonuç: %s\n", modbusMetin(r)); return; }
    for (int i = 0; i < e; i++) Serial.printf("  register 0x%04X = %u (işaretli %d)\n", c + i, h[i], (int16_t)h[i]);
  } else if (!strcmp(s, "tara")) {
    Serial.printf("1-20 arası adresler %d hızında aranıyor...\n", RS485_HIZ); int n = 0; uint16_t h[1];
    for (int i = 1; i <= 20; i++) {
      ModbusSonuc r = hatSor(i, 3, 0, 1, h, 200);
      if (r == MB_YANIT_YOK) r = hatSor(i, 4, 0, 1, h, 200);
      if (r != MB_YANIT_YOK) { Serial.printf("  adres %d: %s\n", i, r == MB_TAMAM || r == MB_RET ? "sensör var" : modbusMetin(r)); n++; }
      if (bekciVar) esp_task_wdt_reset();
    }
    if (!n) Serial.println("  Hiç yanıt yok. 12 V, A-B sırası ve RS485_HIZ değerine bak.");
  } else if (sscanf(s, "yayin %11s", k) == 1) {
    yayin = !strcmp(k, "ac"); hafiza.putBool("yayin", yayin); Serial.println(yayin ? "Yayın açık." : "Yayın kapalı.");
  } else if (sscanf(s, "demo %11s", k) == 1) {
    bool ac = !strcmp(k, "ac"); if (ac != (demo != nullptr)) demoAyarla(ac); Serial.println(ac ? "Demo açık: değerler uydurma, kayda geçmez." : "Demo kapalı.");
  } else if (!strcmp(s, "onayla")) { gosterilen().onayla(); Serial.println("Onaylandı.");
  } else if (!strcmp(s, "yagmur sifirla")) { gosterilen().yagmurSifirla(); kaliciYaz(); Serial.println("Bugünün yağışı sıfırlandı.");
  } else if (!strcmp(s, "sayfa")) { sayfa = (Sayfa)((sayfa + 1) % SAYFA_SAYISI); sonBasma = millis();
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
  static bool basili = false, uzunOldu = false; static uint32_t degisim = 0, basla = 0;
  bool simdi = digitalRead(PIN_DUGME) == LOW; uint32_t t = millis();
  if (simdi != basili && t - degisim > 40) {
    basili = simdi; degisim = t;
    if (basili) { basla = t; uzunOldu = false; }
    else if (!uzunOldu) { sayfa = (Sayfa)((sayfa + 1) % SAYFA_SAYISI); sonBasma = t; cizilsin = true; }
  }
  if (basili && !uzunOldu && t - basla > 1500) { uzunOldu = true; gosterilen().onayla(); cizilsin = true; }
}

// ----------------------------------------------------------- her saniye bir kez
static void saniyeIsle(uint32_t ms) {
  Durum& d = ist.d;
  d.calismaSn++;
  saatIsle();
  d.sdVar = kayitVar(); d.kayitAdet = kayitAdedi();
  ist.saniye(ms, saatYerel(), saatUtc());
  if (demo) {
    uint32_t s = (ms - demoBas) / 1000 + 1;
    for (int k = 0; k < KANAL_SAYISI; k++) demo->olcum((Kanal)k, demoDeger((Kanal)k, s), ms);
    demo->d.calismaSn = d.calismaSn;
    demo->saniye(ms, d.zaman, d.utc);
  }

  if (d.uyari[U_CANAK] != yazilanCanak) { yazilanCanak = d.uyari[U_CANAK]; hafiza.putBool("canak", yazilanCanak); }
  for (int i = 0; !demo && i < UYARI_SAYISI; i++) if (d.uyari[i] != oncekiUyari[i]) {
    oncekiUyari[i] = d.uyari[i];
    char b[80]; snprintf(b, sizeof b, "%s: %s", d.uyari[i] ? "BASLADI" : "BITTI", uyariMetni((Uyari)i));
    if (i != U_SD) kayitOlay(d, b);
  }
  if (!demo && d.calismaSn % 60 == 0) kayitDakika(d);
  kayitIsle();
  if (yayin && d.calismaSn % YAYIN_PERIYOT_SN == 0) veriSatiri();
  // Hafızayı yıpratmamak için: 10 dakikada bir, yağmur yağıyorsa 2 dakikada bir
  uint32_t gecen = ms - sonYazma;
  if (gecen > 600000 || (gecen > 120000 && d.yagmurBugun - yazilanYagmur > 0.05f)) kaliciYaz();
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
  hafiza.begin("istasyof", false);
  saatBasla(); kayitBasla(); kaliciOku(); hatBasla();
  if (DEMO_ILE_BASLA) demoAyarla(true);
  Serial.println("\nİstasyOF hava istasyonu açıldı. Komutlar için: yardim");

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
  Okuma o;
  while (hatAl(o)) { if (o.tamam) ist.olcum(o.kanal, o.deger, ms); else ist.hata(o.kanal); }
  seriOku(); dugmeOku();
  if (ms - sonSaniye >= 1000) { sonSaniye += 1000; if (ms - sonSaniye > 5000) sonSaniye = ms; saniyeIsle(ms); }
  if (cizilsin) { cizilsin = false; tftCiz(sayfa, gosterilen().d); }
  delay(5);
}
