// ============================================================================
//  İstasyOF hava istasyonu - AYARLAR
//  Değiştirmen gerekebilecek her şey bu dosyada. Diğer dosyalara dokunma.
//  Kuzey yönü, rakım ve saat burada değil: onlar USB'den komutla girilir.
// ============================================================================
#pragma once
#include "veri.h"

// --- 1) SENSÖRLER -----------------------------------------------------------
// Dört sensörün RS485 hızı AYNI olmalı. Kılavuzlarında "baud rate" diye geçer.
#define RS485_HIZ 4800

// Her ölçüm için bir satır. Değerleri SENSÖRÜN KENDİ KILAVUZUNDAN al.
//   adres  : sensöre verdiğin Modbus adresi (1, 2, 3, 4)
//   islev  : 3 = holding register, 4 = input register
//   yazmac : register adresi (kılavuzda 0x0000 gibi yazar)
//   tur    : U16 = işaretsiz, S16 = işaretli (sıcaklık), U32 = iki register
//   carpan : ham sayı x carpan = gerçek değer
//   ekle   : düzeltme (kalibrasyon) payı, normalde 0
//   enaz, encok : bu aralığın dışındaki değer hatalı sayılır, kullanılmaz
//   periyot: kaç saniyede bir okunacak
// Birimler: rüzgâr m/s, yön derece, yağmur mm (artan toplam), sıcaklık °C,
//           nem %, basınç hPa. Kılavuz kPa veriyorsa çarpanı 10 ile çarp.
//
// DİKKAT: Bunlar BAŞLANGIÇ değerleridir. İlk iki satır ve 4800 hızı, Renke
// RS-FSJT-N01 (hız) ve RS-FXJT-N01 (yön) belgelerinden alındı. Yağmur,
// sıcaklık, nem ve basınç satırları TAHMİNDİR. Sensör seçilince hepsini
// kendi kılavuzuyla karşılaştır.
static const SensorTanimi SENSORLER[KANAL_SAYISI] = {
//  ölçüm             adres islev yazmac  tur  carpan  ekle  enaz   encok  periyot
  { RUZGAR_HIZI,       1,    3,   0x0000, U16, 0.1f,   0.0f,   0.0f,   75.0f, 1 },
  { RUZGAR_YONU,       2,    3,   0x0001, U16, 1.0f,   0.0f,   0.0f,  360.0f, 1 },
  { YAGMUR,            3,    3,   0x0000, U16, 0.1f,   0.0f,   0.0f, 6553.6f, 5 },
  { SICAKLIK,          4,    3,   0x01F5, S16, 0.1f,   0.0f, -40.0f,   60.0f, 5 },
  { NEM,               4,    3,   0x01F4, U16, 0.1f,   0.0f,   0.0f,  100.0f, 5 },
  { BASINC,            4,    3,   0x01F9, U16, 1.0f,   0.0f, 800.0f, 1100.0f, 5 },
};

// --- 2) UYARI SINIRLARI -----------------------------------------------------
// Rüzgâr sınırını çanağın/antenin veri sayfasına göre belirle.
#define UYARI_HAMLE_KMSA    62.0f   // bu hamlede kırmızı uyarı (8 Beaufort)
#define UYARI_YAGMUR_MMSA   10.0f   // QO-100 sinyali zayıflayabilir uyarısı
#define UYARI_BUZ_SICAKLIK   1.0f   // bu sıcaklığın altında ve hava nemliyse
#define UYARI_BUZ_NEM       85.0f
#define UYARI_BASINC_3SAAT  -3.0f   // 3 saatte bu kadar düşerse

// --- 3) SAAT ----------------------------------------------------------------
#define UTC_FARKI_SAAT 3            // Türkiye: yaz kış UTC+3

// --- 4) EKRAN VE DÜĞME ------------------------------------------------------
#define EKRAN_TERS        0         // görüntü baş aşağıysa 1 yap
#define EKRAN_SPI_HZ      20000000
#define SAYFA_DONUS_SN    120       // düğmeye basılmazsa Özet'e dönüş süresi

// --- 5) KAYIT ---------------------------------------------------------------
#define SD_SPI_HZ         10000000
#define CSV_VIRGUL        1         // 1: 18,4  (Türkçe Excel)   0: 18.4
#define YAYIN_PERIYOT_SN  10        // USB'den veri satırı aralığı

// --- 6) BAĞLANTI PİNLERİ (bağlantı şemasıyla aynı) --------------------------
#define PIN_RS485_RX   16
#define PIN_RS485_TX   17
#define PIN_RS485_YON   4   // DE ve RE birlikte
#define PIN_SCK        18
#define PIN_MISO       19
#define PIN_MOSI       23
#define PIN_EKRAN_CS    5
#define PIN_EKRAN_DC   27
#define PIN_EKRAN_RST  26
#define PIN_SD_CS      25
#define PIN_SDA        21
#define PIN_SCL        22
#define PIN_DUGME      32   // düğmenin diğer ucu GND2

// --- 7) DEMO ----------------------------------------------------------------
// 1 yaparsan sensör olmadan, uydurma değerlerle açılır (ekranda DEMO yazar).
#ifndef DEMO_ILE_BASLA
#define DEMO_ILE_BASLA 0
#endif
