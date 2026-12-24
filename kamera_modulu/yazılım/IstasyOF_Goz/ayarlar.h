// ============================================================================
//  İstasyOF Göz gökyüzü kamerası - AYARLAR
//  Değiştirmen gerekebilecek her şey bu dosyada. Diğer dosyalara dokunma.
//  Sileceğin iki uç konumu burada değil: onlar "silecek_ayar" komutuyla girilir.
// ============================================================================
#pragma once

#define SURUM "2.1"

// --- 1) BAĞLANTI PİNLERİ (raporun 3. sayfasındaki şemayla aynı) -------------
#define PIN_RS485_TX   41   // MAX485 DI
#define PIN_RS485_RX   42   // MAX485 RO (1 kΩ / 2 kΩ dirençlerden sonra)
#define PIN_RS485_YON   2   // MAX485 DE + RE
#define PIN_ISITICI    14   // MOSFET modülünün PWM ucu
#define PIN_NTC         1   // 3V3 - 10 kΩ - [pin] - NTC - GND
#define PIN_SERVO      21
#define PIN_PERVANE    47   // pervanenin mıknatıslarını gören hall algılayıcı
#define PIN_YON_SDA    38   // yön göstergesinin AS5600 algılayıcısı. Karttaki SD kart yuvası boş kalmalı
#define PIN_YON_SCL    39

// Kamera soketi. OV2640 soketli yaygın ESP32-S3 N16R8 kartının pinleri.
// Kendi kartının belgesiyle KARŞILAŞTIR: yanlışsa kamera açılmaz.
#define CAM_XCLK 15
#define CAM_SDA   4
#define CAM_SCL   5
#define CAM_D0   11
#define CAM_D1    9
#define CAM_D2    8
#define CAM_D3   10
#define CAM_D4   12
#define CAM_D5   18
#define CAM_D6   17
#define CAM_D7   16
#define CAM_VSYNC 6
#define CAM_HREF  7
#define CAM_PCLK 13

// --- 2) HABERLEŞME ----------------------------------------------------------
#define RS485_HIZ   115200  // bilgisayardaki ayar.json ile aynı olmalı
#define PARCA_BOYU  2048    // fotoğraf bu boyda parçalarla gönderilir (bayt)

// --- 3) KAMERA --------------------------------------------------------------
#define KAMERA_XCLK_HZ 20000000
#define JPEG_KALITE    10   // 4-63, küçük sayı daha iyi görüntü, daha büyük dosya

// --- 4) ISITICI -------------------------------------------------------------
#define ISI_HEDEF      30.0f  // cam kenarının hedef sıcaklığı, °C
#define ISI_BANT        8.0f  // hedefin bu kadar altında tam güç
#define ISI_KES        60.0f  // bu sıcaklıkta kapanır (sigorta 72 °C'de atar)
#define ISI_DON        50.0f  // buraya inince yeniden çalışır
#define ISI_PENCERE_MS 2000UL // aç-kapa süresi. Yavaş: alıcıya parazit yapmasın
#define ISI_DENEME_MS  300000UL   // bu kadar süre tam güçte...
#define ISI_EN_AZ_ARTIS 3.0f      // ...en az bu kadar ısınmalı
#define ISI_CEZA_MS    1800000UL  // ısınmazsa bu kadar kapalı kalır, sonra yeniden dener
#define NTC_BETA    3950.0f
#define NTC_SERI   10000.0f
#define NTC_BESLEME 3300.0f   // mV

// --- 5) SİLECEK -------------------------------------------------------------
#define SIL_SURE_MS     700   // bir yöne gidiş süresi
#define SIL_BEKLE_MS    300   // servonun yetişmesi için uçlarda bekleme
#define SIL_EN_SOGUK   2.0f   // cam bundan soğuksa silmez: buz lastiği yırtar
#define SERVO_EN_AZ     600   // µs
#define SERVO_EN_COK   2400

// --- 6) RÜZGÂR PERVANESİ ----------------------------------------------------
#define KEPCE_R_MM     44.0f  // milden kepçenin ortasına
#define KEPCE_K        3.0f   // rüzgâr, kepçeden bu kadar kat hızlı. TAHMİN (2,5-3,5): arabayla denenince düzeltilir
#define MIKNATIS       2      // bir turda gelen darbe
#define DARBE_EN_AZ_US 3000   // bundan sık gelen darbe sayılmaz
#define SEVIYE_DIKKAT  39.0f  // km/sa, 3 saniyelik hamle (6 Beaufort)
#define SEVIYE_TEHLIKE 62.0f  // 8 Beaufort, büyük istasyondaki kırmızı uyarıyla aynı
#define SEVIYE_FIRTINA 89.0f  // 10 Beaufort
#define SEVIYE_TUT_DK  5      // hamle geçince seviye bu kadar dakika daha düşmez
#define DONMEZSE_SAAT  24     // bu kadar süre hiç dönmezse "donmuyor" uyarısı verir
#define RUZGAR_EN_COK  200.0f // üstü parazit sayılır

// --- 7) YÖN GÖSTERGESİ (OK) --------------------------------------------------
//  Kuzey ayarı burada değil: "kuzey" komutuyla girilir.
#define YON_TERS         0        // doğuya çevirince "bati" diyorsa 1 yap
#define YON_I2C_HIZ      50000    // yavaş: kablo uzun, yanında telsiz var
#define YON_ORTALAMA_SN  30       // yön yaklaşık bu kadar sürenin ortalamasıdır
#define YON_EN_AZ_RUZGAR 16.0f    // km/sa, 1 dakikalık ortalama. Altında yön yazılmaz: ok henüz dönmüyor olabilir (hesap)
#define YON_TAKILI_SAAT  6        // rüzgârda bu kadar süre kıpırdamazsa "takili" uyarısı
