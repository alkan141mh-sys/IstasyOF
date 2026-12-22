// Hesap, Modbus ve Istasyon sınıfı: bilinen değerlerle birim testleri
#include "kontrol.h"
#include "istasyon.h"
#include "hesap.h"
#include "modbus.h"
#include <string.h>

static void saniye(Istasyon& s, uint32_t& ms, float ruzgar, float yon, float yagmur) {
  ms += 1000;
  s.olcum(RUZGAR_HIZI, ruzgar, ms); s.olcum(RUZGAR_YONU, yon, ms); s.olcum(YAGMUR, yagmur, ms);
  s.saniye(ms, zamanYap(1797940800 + ms / 1000), zamanYap(1797930000 + ms / 1000));
}

int main() {
  // Hava hesapları
  YAKIN("çiy 20 °C %50", cigNoktasi(20, 50), 9.3, 0.1);
  YAKIN("çiy %100", cigNoktasi(12, 100), 12, 0.01);
  KONTROL("nem yoksa çiy yok", isnan(cigNoktasi(20, NAN)));
  YAKIN("rakım 0", denizSeviyesi(1010, 0, 15), 1010, 0.01);
  YAKIN("rakım 100 m", denizSeviyesi(1000, 100, 15), 1011.9, 0.2);
  KONTROL("yön adları", !strcmp(yonAdi(0), "K") && !strcmp(yonAdi(318), "KB") && !strcmp(yonAdi(359), "K"));
  KONTROL("Beaufort", beaufort(0) == 0 && beaufort(61.9f) == 7 && beaufort(62) == 8 && beaufort(200) == 12);

  // Takvim
  KONTROL("1970", gunSayisi(1970, 1, 1) == 0);
  KONTROL("2026-12-22", gunSayisi(2026, 12, 22) == 20809);
  KONTROL("29 Şubat", tarihDogru(2028, 2, 29, 0, 0, 0) && !tarihDogru(2026, 2, 29, 0, 0, 0));
  for (int64_t g = 19723; g < 47482; g += 7) KONTROL("takvim gidiş dönüş", saniyeYap(zamanYap(g * 86400 + 3661)) == g * 86400 + 3661);

  // Modbus: bilinen çerçeve 01 03 00 00 00 01 84 0A
  uint8_t v[8]; const uint8_t bilinen[8] = {1, 3, 0, 0, 0, 1, 0x84, 0x0A};
  modbusIstek(v, 1, 3, 0, 1); KONTROL("istek ve CRC", !memcmp(v, bilinen, 8));
  uint8_t y[7] = {1, 3, 2, 0x01, 0x02}; uint16_t c = modbusCrc(y, 5), ham[2]; y[5] = c; y[6] = c >> 8;
  KONTROL("yanıt", modbusCoz(y, 7, 1, 3, 1, ham) == MB_TAMAM && ham[0] == 0x0102);
  KONTROL("yarım yanıt", modbusCoz(y, 6, 1, 3, 1, ham) == MB_KISA);
  KONTROL("yanıt yok", modbusCoz(y, 0, 1, 3, 1, ham) == MB_YANIT_YOK);
  y[3] ^= 1; KONTROL("bozuk yanıt", modbusCoz(y, 7, 1, 3, 1, ham) == MB_CRC);

  // Rüzgâr: 3 saniyelik hamle ve kuzeyi aşan yön ortalaması
  { Istasyon s; uint32_t ms = 0;
    for (int i = 0; i < 100; i++) saniye(s, ms, 5, i % 2 ? 350 : 10, 0);
    YAKIN("ortalama rüzgâr", s.d.ruzgar10, 18, 0.1);
    KONTROL("kuzey ortalaması", s.d.yon < 1 || s.d.yon > 359);
    saniye(s, ms, 20, 0, 0); YAKIN("tek saniyelik sıçrama", s.d.hamle10, 36, 0.1);
    saniye(s, ms, 20, 0, 0); saniye(s, ms, 20, 0, 0); YAKIN("3 saniyelik hamle", s.d.hamle10, 72, 0.1); }

  // Yağmur sayacı
  { Istasyon s; uint32_t ms = 0;
    saniye(s, ms, 0, 0, 6553.4f); saniye(s, ms, 0, 0, 0.2f); YAKIN("sayaç başa sardı", s.d.yagmurBugun, 0.4, 0.01);
    saniye(s, ms, 0, 0, 500); YAKIN("mantıksız sıçrama sayılmaz", s.d.yagmurBugun, 0.4, 0.01); }

  return bitir("test_hesap");
}
