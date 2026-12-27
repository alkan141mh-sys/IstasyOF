#include <Arduino.h>
#include <SPI.h>
#include "tft.h"
#include "ayarlar.h"

static Tuval tuval;                       // 25 KB, tek kopya
static const SPISettings AYAR(EKRAN_SPI_HZ, MSBFIRST, SPI_MODE0);

static void komut(uint8_t k, const uint8_t* v = nullptr, int n = 0) {
  digitalWrite(PIN_EKRAN_DC, LOW); SPI.write(k); digitalWrite(PIN_EKRAN_DC, HIGH);
  if (n) SPI.writeBytes(v, n);
}

void tftBasla() {
  pinMode(PIN_EKRAN_CS, OUTPUT); pinMode(PIN_EKRAN_DC, OUTPUT); pinMode(PIN_EKRAN_RST, OUTPUT);
  digitalWrite(PIN_EKRAN_CS, HIGH);
  digitalWrite(PIN_EKRAN_RST, LOW); delay(20); digitalWrite(PIN_EKRAN_RST, HIGH); delay(150);
  // Üreticinin önerdiği açılış dizisi: komut, uzunluk, veriler
  static const uint8_t DIZI[] = {
    0xEF,3,0x03,0x80,0x02, 0xCF,3,0x00,0xC1,0x30, 0xED,4,0x64,0x03,0x12,0x81, 0xE8,3,0x85,0x00,0x78,
    0xCB,5,0x39,0x2C,0x00,0x34,0x02, 0xF7,1,0x20, 0xEA,2,0x00,0x00, 0xC0,1,0x23, 0xC1,1,0x10,
    0xC5,2,0x3E,0x28, 0xC7,1,0x86, 0x36,1,(uint8_t)(EKRAN_TERS ? 0xE8 : 0x28), 0x3A,1,0x55,
    0xB1,2,0x00,0x18, 0xB6,3,0x08,0x82,0x27, 0xF2,1,0x00, 0x26,1,0x01,
    0xE0,15,0x0F,0x31,0x2B,0x0C,0x0E,0x08,0x4E,0xF1,0x37,0x07,0x10,0x03,0x0E,0x09,0x00,
    0xE1,15,0x00,0x0E,0x14,0x03,0x11,0x07,0x31,0xC1,0x48,0x08,0x0F,0x0C,0x31,0x36,0x0F };
  SPI.beginTransaction(AYAR); digitalWrite(PIN_EKRAN_CS, LOW);
  for (size_t i = 0; i < sizeof DIZI; i += 2 + DIZI[i + 1]) komut(DIZI[i], DIZI + i + 2, DIZI[i + 1]);
  komut(0x11);
  digitalWrite(PIN_EKRAN_CS, HIGH); SPI.endTransaction(); delay(120);
  SPI.beginTransaction(AYAR); digitalWrite(PIN_EKRAN_CS, LOW); komut(0x29);
  digitalWrite(PIN_EKRAN_CS, HIGH); SPI.endTransaction();
}

void tftCiz(Sayfa s, const Durum& d) {
  for (int y = 0; y < EKRAN_H; y += SERIT_H) {
    tuval.y0 = y; sayfaCiz(tuval, s, d);
    const uint8_t sutun[4] = {0, 0, (EKRAN_W - 1) >> 8, (EKRAN_W - 1) & 0xFF};
    const uint8_t satir[4] = {0, (uint8_t)y, 0, (uint8_t)(y + SERIT_H - 1)};
    SPI.beginTransaction(AYAR); digitalWrite(PIN_EKRAN_CS, LOW);
    komut(0x2A, sutun, 4); komut(0x2B, satir, 4); komut(0x2C);
    SPI.writePixels(tuval.px, sizeof tuval.px);
    digitalWrite(PIN_EKRAN_CS, HIGH); SPI.endTransaction();
  }
}
