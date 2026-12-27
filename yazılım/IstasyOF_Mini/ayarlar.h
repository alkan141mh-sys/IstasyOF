// ============================================================================
//  İstasyOF Mini hava istasyonu - AYARLAR
//  Değiştirmen gerekebilecek her şey bu dosyada. Diğer dosyalara dokunma.
//  Rakım ve saat burada değil: onlar USB'den komutla girilir.
// ============================================================================
#pragma once
#include "veri.h"

// --- 1) SENSÖR: BME280, I2C -------------------------------------------------
// Adres (0x76 ya da 0x77) kendiliğinden bulunur. Üretici katsayıları sensörün
// içinden okunur, elle girilecek register yoktur.
#define SENSOR_I2C_HZ      50000   // 1,5 m kablo için yavaş tutuldu
#define SENSOR_PERIYOT_SN  5       // kaç saniyede bir ölçülecek

// Güvendiğin bir ölçerle yan yana koyup farkı buraya yaz (gerçek - okunan).
#define DUZELT_SICAKLIK    0.0f    // °C
#define DUZELT_NEM         0.0f    // % puan
#define DUZELT_BASINC      0.0f    // hPa

// --- 2) UYARI SINIRLARI -----------------------------------------------------
#define UYARI_BUZ_SICAKLIK   1.0f   // bu sıcaklıkta ve altında, hava nemliyse
#define UYARI_BUZ_NEM       85.0f
#define UYARI_BASINC_3SAAT  -3.0f   // 3 saatte bu kadar düşerse

// --- 3) RÜZGÂR PERVANESİ ----------------------------------------------------
#define KEPCE_R_MM     44.0f  // milden kepçenin ortasına
#define KEPCE_K        3.0f   // rüzgâr, kepçeden bu kadar kat hızlı. TAHMİN (2,5-3,5): arabayla denenince düzeltilir
#define MIKNATIS       2      // bir turda gelen darbe
#define DARBE_EN_AZ_US 3000   // bundan sık gelen darbe sayılmaz
#define SEVIYE_DIKKAT  39.0f  // km/sa, 3 saniyelik hamle (6 Beaufort)
#define SEVIYE_TEHLIKE 62.0f  // 8 Beaufort
#define SEVIYE_FIRTINA 89.0f  // 10 Beaufort
#define SEVIYE_TUT_DK  5      // hamle geçince uyarı bu kadar dakika daha kalkmaz
#define DONMEZSE_SAAT  24     // bu kadar süre hiç dönmezse uyarır: buz, kir ya da kopuk kablo
#define RUZGAR_EN_COK  200.0f // üstü parazit sayılır

// --- 4) SAAT ----------------------------------------------------------------
#define UTC_FARKI_SAAT 3            // Türkiye: yaz kış UTC+3

// --- 5) EKRAN VE DÜĞME ------------------------------------------------------
#define EKRAN_TERS        0         // görüntü baş aşağıysa 1 yap
#define EKRAN_SPI_HZ      20000000
#define SAYFA_DONUS_SN    120       // düğmeye basılmazsa Özet'e dönüş süresi

// --- 6) KAYIT ---------------------------------------------------------------
#define SD_SPI_HZ         10000000
#define CSV_VIRGUL        1         // 1: 18,4  (Türkçe Excel)   0: 18.4
#define YAYIN_PERIYOT_SN  10        // USB'den veri satırı aralığı

// --- 7) BAĞLANTI PİNLERİ (bağlantı şemasıyla aynı) --------------------------
#define PIN_SENSOR_SDA 16   // sensörün I2C hattı saatten AYRIDIR: dış kablo
#define PIN_SENSOR_SCL 17   // kısa devre olsa da saat çalışmaya devam eder
#define PIN_SCK        18
#define PIN_MISO       19
#define PIN_MOSI       23
#define PIN_EKRAN_CS    5
#define PIN_EKRAN_DC   27
#define PIN_EKRAN_RST  26
#define PIN_SD_CS      25
#define PIN_SDA        21   // DS3231 saat
#define PIN_SCL        22
#define PIN_DUGME      32   // düğmenin diğer ucu GND
#define PIN_PERVANE    33   // A3144 çıkışı; 3V3'e 4,7 kΩ. 5 V'a BAĞLAMA

// --- 8) DEMO ----------------------------------------------------------------
// 1 yaparsan sensör olmadan, uydurma değerlerle açılır (ekranda DEMO yazar).
#ifndef DEMO_ILE_BASLA
#define DEMO_ILE_BASLA 0
#endif
