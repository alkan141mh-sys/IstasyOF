#include <Arduino.h>
#include "hat.h"
#include "ayarlar.h"

static HardwareSerial& H = Serial2;
static SemaphoreHandle_t kilit;       // hattı aynı anda yalnız biri kullanır
static QueueHandle_t kuyruk;

ModbusSonuc hatSor(uint8_t adres, uint8_t islev, uint16_t yazmac, uint16_t adet, uint16_t* cikis, uint32_t bekle) {
  uint8_t v[64]; int n = 0;
  if (adet < 1 || adet > 16) return MB_YANLIS;
  xSemaphoreTake(kilit, portMAX_DELAY);
  while (H.available()) H.read();
  modbusIstek(v, adres, islev, yazmac, adet);
  digitalWrite(PIN_RS485_YON, HIGH); delayMicroseconds(100);
  H.write(v, 8); H.flush();
  digitalWrite(PIN_RS485_YON, LOW);
  const uint32_t ara = 2 + 40000 / RS485_HIZ;          // ~4 karakterlik sessizlik = yanıt bitti
  uint32_t t0 = millis(), son = t0;
  while (n < (int)sizeof v) {
    if (H.available()) { v[n++] = H.read(); son = millis(); continue; }
    uint32_t t = millis();
    if (n ? (n >= 5 && t - son > ara) || t - son > 60 : t - t0 > bekle) break;
    vTaskDelay(1);
  }
  ModbusSonuc s = modbusCoz(v, n, adres, islev, adet, cikis);
  vTaskDelay(pdMS_TO_TICKS(ara + 5));
  xSemaphoreGive(kilit);
  return s;
}

static void gorev(void*) {
  uint32_t sira[KANAL_SAYISI] = {0};
  for (;;) {
    for (int k = 0; k < KANAL_SAYISI; k++) {
      const SensorTanimi& t = SENSORLER[k];
      if ((int32_t)(millis() - sira[k]) < 0) continue;
      sira[k] = millis() + t.periyot * 1000 - 40;
      uint16_t ham[2]; Okuma o = {t.kanal, false, 0};
      if (hatSor(t.adres, t.islev, t.yazmac, t.tur == U32 ? 2 : 1, ham) == MB_TAMAM) o.tamam = sensorDegeri(t, ham, o.deger);
      xQueueSend(kuyruk, &o, 0);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void hatBasla() {
  pinMode(PIN_RS485_YON, OUTPUT); digitalWrite(PIN_RS485_YON, LOW);
  H.begin(RS485_HIZ, SERIAL_8N1, PIN_RS485_RX, PIN_RS485_TX);
  kilit = xSemaphoreCreateMutex(); kuyruk = xQueueCreate(24, sizeof(Okuma));
  xTaskCreatePinnedToCore(gorev, "rs485", 4096, nullptr, 2, nullptr, 0);
}
bool hatAl(Okuma& o) { return xQueueReceive(kuyruk, &o, 0) == pdTRUE; }
