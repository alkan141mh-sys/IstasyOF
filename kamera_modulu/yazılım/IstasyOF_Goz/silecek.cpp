#include <Arduino.h>
#include <Preferences.h>
#include "ayarlar.h"
#include "isitici.h"
#include "silecek.h"

// Kamera saati LEDC kanal 0 / zamanlayıcı 0 kullanır; servo kanal 4 (zamanlayıcı 2).
#define SERVO_KANAL 4
#define SERVO_HZ    50
#define SERVO_BIT   14

SilecekAyar silAyar;
uint32_t silmeSayisi = 0;
enum Durum : uint8_t { BOSTA, PARKA, GIDIS, UC, DONUS, OTUR, AYAR_GIT, AYAR_BEKLE };
static Durum durum = BOSTA;
static uint32_t basi = 0, sonYaz = 0, ayarSure = 0;
static float simdi = 0;               // son yazılan darbe. 0: konum bilinmiyor
static float bas = 0, hedef = 0;

static void darbe(float us) {
  simdi = us;
  ledcWriteChannel(SERVO_KANAL, (uint32_t)(us * SERVO_HZ * (1 << SERVO_BIT) / 1e6f + 0.5f));
}
static void birak() { ledcWriteChannel(SERVO_KANAL, 0); }   // darbe yok: servo susar, dişli yerinde tutar
static void gec(Durum d, uint32_t ms) { durum = d; basi = ms; }
static bool gecerli(int us) { return us >= SERVO_EN_AZ && us <= SERVO_EN_COK; }

const char* silSonucAdi(SilSonuc s) {
  static const char* ad[] = {"yapildi", "ayarsiz", "donmus", "sicaklik_yok", "mesgul"};
  return ad[s];
}

void silecekBaslat() {
  durum = BOSTA; simdi = 0; silmeSayisi = 0; silAyar = SilecekAyar();
  Preferences p;
  p.begin("goz", true);
  int a = p.getUInt("park", 0), b = p.getUInt("son", 0);
  p.end();
  if (gecerli(a) && gecerli(b)) { silAyar.park = a; silAyar.son = b; }
  ledcAttachChannel(PIN_SERVO, SERVO_HZ, SERVO_BIT, SERVO_KANAL);
  birak();
}

bool silecekAyarla(int park, int son) {
  if (!gecerli(park) || !gecerli(son) || abs(park - son) < 200 || silecekMesgul()) return false;
  Preferences p;
  p.begin("goz", false);
  p.putUInt("park", park);
  p.putUInt("son", son);
  p.end();
  silAyar.park = park; silAyar.son = son;
  return true;
}

bool silecekMesgul() { return durum != BOSTA && durum != AYAR_BEKLE; }

SilSonuc silecekSil(bool zorla) {
  if (silecekMesgul()) return SIL_MESGUL;
  if (!silAyar.park) return SIL_AYARSIZ;
  if (!zorla && isnan(isi.camC)) return SIL_SICAKLIK_YOK;
  if (!zorla && isi.camC < SIL_EN_SOGUK) return SIL_DONMUS;
  isiticiDuraklat(true);
  // Açılıştan sonra kolun yeri bilinmez: önce park konumuna alınır.
  bool parkta = simdi == silAyar.park;
  darbe(silAyar.park);
  gec(parkta ? GIDIS : PARKA, millis());
  return SIL_OLDU;
}

bool silecekGit(int us) {
  if (!gecerli(us) || silecekMesgul()) return false;
  isiticiDuraklat(true);
  bas = simdi ? simdi : us;
  hedef = us;
  ayarSure = (uint32_t)(fabsf(hedef - bas) * 3) + 100;   // saniyede yaklaşık 30°
  gec(AYAR_GIT, millis());
  return true;
}

// 0..1 arası yumuşak kalkış ve duruş
static float yol(uint32_t gecen, uint32_t sure) {
  if (gecen >= sure) return 1;
  return 0.5f - 0.5f * cosf(PI * gecen / sure);
}

void silecekAdim(uint32_t ms) {
  if (durum == BOSTA || ms - sonYaz < 20) return;
  sonYaz = ms;
  uint32_t g = ms - basi;
  float fark = (float)silAyar.son - silAyar.park;
  switch (durum) {
    case PARKA: if (g >= 800) gec(GIDIS, ms); break;
    case GIDIS: darbe(silAyar.park + fark * yol(g, SIL_SURE_MS)); if (g >= SIL_SURE_MS) gec(UC, ms); break;
    case UC:    if (g >= SIL_BEKLE_MS) gec(DONUS, ms); break;
    case DONUS: darbe(silAyar.son - fark * yol(g, SIL_SURE_MS)); if (g >= SIL_SURE_MS) { darbe(silAyar.park); gec(OTUR, ms); } break;
    case OTUR:  if (g >= SIL_BEKLE_MS) { birak(); isiticiDuraklat(false); silmeSayisi++; gec(BOSTA, ms); } break;
    case AYAR_GIT: darbe(bas + (hedef - bas) * yol(g, ayarSure)); if (g >= ayarSure) gec(AYAR_BEKLE, ms); break;
    case AYAR_BEKLE: if (g >= 10000) { birak(); isiticiDuraklat(false); gec(BOSTA, ms); } break;
    default: break;
  }
}
