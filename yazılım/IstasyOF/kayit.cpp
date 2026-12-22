#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include "kayit.h"
#include "ayarlar.h"

struct Satir { char dosya[28]; char metin[132]; };
static const int KUYRUK = 60;
static Satir* kuyruk = nullptr; static int bas = 0, adet = 0;
static bool kart = false; static uint32_t sonDeneme = 0, yazilan = 0;

static bool kartAc() {
  sonDeneme = millis();
  SD.end();
  kart = SD.begin(PIN_SD_CS, SPI, SD_SPI_HZ) && SD.cardType() != CARD_NONE;
  if (kart && !SD.exists("/kayit")) SD.mkdir("/kayit");
  return kart;
}

void kayitBasla() { kuyruk = (Satir*)calloc(KUYRUK, sizeof(Satir)); kartAc(); }
bool kayitVar() { return kart; }
uint32_t kayitAdedi() { return yazilan; }

static bool yaz(const Satir& s) {
  bool yeni = !SD.exists(s.dosya);
  File f = SD.open(s.dosya, FILE_APPEND);
  if (!f) return false;
  size_t n = 0;
  if (yeni) {
    f.print("\xEF\xBB\xBF");                          // Excel Türkçe harfleri tanısın
    f.println(strstr(s.dosya, "olay") ? "yerel;utc;olay"
      : "yerel;utc;sicaklik_C;nem_yuzde;cig_C;basinc_istasyon_hPa;basinc_deniz_hPa;ruzgar10_kmsa;hamle10_kmsa;yon_derece;yagmur_1saat_mm;yagmur_bugun_mm");
  }
  n = f.println(s.metin);
  f.close();
  return n > 0;
}

static void ekle(const char* dosya, const char* metin) {
  if (!kuyruk) return;
  if (adet == KUYRUK) { bas = (bas + 1) % KUYRUK; adet--; }       // en eskisi düşer
  Satir& s = kuyruk[(bas + adet++) % KUYRUK];
  strlcpy(s.dosya, dosya, sizeof s.dosya); strlcpy(s.metin, metin, sizeof s.metin);
}

void kayitIsle() {
  if (!kart && millis() - sonDeneme > 30000) kartAc();
  for (int i = 0; kart && adet && i < 5; i++) {                   // her seferinde en çok 5 satır
    if (!yaz(kuyruk[bas])) { kart = false; sonDeneme = millis(); break; }
    bas = (bas + 1) % KUYRUK; adet--; yazilan++;
  }
}

static int zamanYaz(char* b, size_t n, const Durum& d) {
  if (!d.zaman.gecerli) return snprintf(b, n, "acilistan %lu sn;", (unsigned long)d.calismaSn);
  const Zaman &y = d.zaman, &u = d.utc;
  return snprintf(b, n, "%04d-%02d-%02d %02d:%02d:%02d;%04d-%02d-%02d %02d:%02d:%02d",
                  y.yil, y.ay, y.gun, y.saat, y.dk, y.sn, u.yil, u.ay, u.gun, u.saat, u.dk, u.sn);
}

void kayitDakika(const Durum& d) {
  char b[132], dosya[28]; int n = zamanYaz(b, sizeof b, d);
  float yag = d.yagmurVar ? d.yagmurSaat : NAN, bugun = d.yagmurVar ? d.yagmurBugun : NAN;
  const float v[10] = {d.sicaklik, d.nem, d.cig, d.basincYerel, d.basincDeniz, d.ruzgar10, d.hamle10, d.yon, yag, bugun};
  for (int i = 0; i < 10; i++) {
    int once = n;
    n += isnan(v[i]) ? snprintf(b + n, sizeof b - n, ";") : snprintf(b + n, sizeof b - n, ";%.1f", v[i]);
    if (CSV_VIRGUL) for (int j = once; b[j]; j++) if (b[j] == '.') b[j] = ',';
  }
  if (d.zaman.gecerli) snprintf(dosya, sizeof dosya, "/kayit/%04d-%02d-%02d.csv", d.zaman.yil, d.zaman.ay, d.zaman.gun);
  else strcpy(dosya, "/kayit/saatsiz.csv");
  ekle(dosya, b);
}

void kayitOlay(const Durum& d, const char* metin) {
  char b[132]; int n = zamanYaz(b, sizeof b, d);
  snprintf(b + n, sizeof b - n, ";%s", metin);
  ekle("/kayit/olaylar.csv", b);
}
