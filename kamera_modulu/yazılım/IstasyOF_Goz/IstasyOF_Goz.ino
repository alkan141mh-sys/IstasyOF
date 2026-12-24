// İstasyOF Göz gökyüzü kamerası - ESP32-S3 (N16R8), OV2640
// Kart: ESP32S3 Dev Module · PSRAM: OPI PSRAM · Flash: 16MB
// Kart kendi başına ısıtıcıyı yönetir ve pervaneyi sayar. Ne zaman fotoğraf çekileceğine bilgisayar karar verir.
#include <esp_task_wdt.h>
#include "ayarlar.h"
#include "isitici.h"
#include "komut.h"
#include "olcum.h"
#include "ruzgar.h"
#include "yon.h"

static Hat usb{&Serial, true, {}}, rs485{&Serial1, false, {}};

void setup() {
  isiticiBaslat();                       // önce ısıtıcıyı kapat
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
  Serial1.setRxBufferSize(512);
  Serial1.setTxBufferSize(PARCA_BOYU + 256);
  Serial1.begin(RS485_HIZ, SERIAL_8N1, PIN_RS485_RX, PIN_RS485_TX);
  Serial1.setPins(-1, -1, -1, PIN_RS485_YON);
  Serial1.setMode(UART_MODE_RS485_HALF_DUPLEX);   // yön ucunu donanım sürer
  silecekBaslat();
  olcumBaslat();
  ruzgarBaslat();
  yonBaslat();
  kameraBaslat();
  // Program takılırsa 20 saniyede yeniden başlar, ısıtıcı açık kalmaz.
  esp_task_wdt_config_t w = {.timeout_ms = 20000, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);
  esp_task_wdt_add(NULL);
  Serial.printf("\nIstasyOF Goz %s - kamera %s - yardim yaz\n", SURUM, kameraVar ? "var" : "YOK");
}

void loop() {
  esp_task_wdt_reset();
  uint32_t ms = millis();
  isiticiAdim(ms);
  silecekAdim(ms);
  ruzgarAdim(ms);
  yonAdim(ms);
  olcumAdim(ms);
  kameraAdim(ms);
  hatAdim(usb);
  hatAdim(rs485);
  delay(1);
}
