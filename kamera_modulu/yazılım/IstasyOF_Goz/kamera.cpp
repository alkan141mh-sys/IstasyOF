#include <Arduino.h>
#include <esp_camera.h>
#include "ayarlar.h"
#include "kamera.h"
#include "protokol.h"

bool kameraVar = false;
static uint32_t sonDeneme = 0;
static uint8_t bosSayisi = 0;

bool kameraBaslat() {
  sonDeneme = millis();
  bosSayisi = 0;
  camera_config_t c = {};
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.pin_xclk = CAM_XCLK; c.pin_sccb_sda = CAM_SDA; c.pin_sccb_scl = CAM_SCL;
  c.pin_d0 = CAM_D0; c.pin_d1 = CAM_D1; c.pin_d2 = CAM_D2; c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4; c.pin_d5 = CAM_D5; c.pin_d6 = CAM_D6; c.pin_d7 = CAM_D7;
  c.pin_vsync = CAM_VSYNC; c.pin_href = CAM_HREF; c.pin_pclk = CAM_PCLK;
  c.xclk_freq_hz = KAMERA_XCLK_HZ;
  c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_SVGA;           // 800 x 600
  c.jpeg_quality = JPEG_KALITE;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  kameraVar = psramFound() && esp_camera_init(&c) == ESP_OK;
  if (!kameraVar) return false;
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    // Renkten bulut ayırmak için beyaz ayarı sabit kalmalı: otomatik olursa
    // kamera mavi gökyüzünü griye çeker.
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
    s->set_wb_mode(s, 1);                  // 1: güneşli
    s->set_hmirror(s, 0);
    s->set_vflip(s, 0);
  }
  return true;
}

void kameraAdim(uint32_t ms) {
  if (!kameraVar && ms - sonDeneme >= 60000) { esp_camera_deinit(); kameraBaslat(); }
}

bool kameraCek(Foto& f) {
  f.boy = 0;
  if (!kameraVar) return false;
  camera_fb_t* k = esp_camera_fb_get();
  if (k) { esp_camera_fb_return(k); k = esp_camera_fb_get(); }   // ilki eski olabilir
  bool saglam = k && k->len > 100 && k->buf[0] == 0xFF && k->buf[1] == 0xD8;
  if (saglam && f.yer < k->len) {
    free(f.veri);
    f.yer = k->len + 16384;
    f.veri = (uint8_t*)ps_malloc(f.yer);
    if (!f.veri) { f.yer = 0; saglam = false; }
  }
  if (saglam) {
    memcpy(f.veri, k->buf, k->len);
    f.boy = k->len;
    f.crc = crc16(f.veri, f.boy);
  }
  if (k) esp_camera_fb_return(k);
  if (saglam) bosSayisi = 0;
  else if (++bosSayisi >= 2) { esp_camera_deinit(); kameraVar = false; }
  return saglam;
}
