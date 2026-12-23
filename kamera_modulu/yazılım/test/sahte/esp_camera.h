#pragma once
#include <Arduino.h>
#ifndef ESP_OK
#define ESP_OK 0
#endif
enum { LEDC_TIMER_0, LEDC_CHANNEL_0 = 0, PIXFORMAT_JPEG = 4, FRAMESIZE_SVGA = 9, CAMERA_FB_IN_PSRAM = 0, CAMERA_GRAB_LATEST = 1 };
struct camera_config_t {
  int pin_pwdn, pin_reset, pin_xclk, pin_sccb_sda, pin_sccb_scl, pin_d7, pin_d6, pin_d5, pin_d4, pin_d3, pin_d2, pin_d1, pin_d0,
      pin_vsync, pin_href, pin_pclk, xclk_freq_hz, ledc_timer, ledc_channel, pixel_format, frame_size, jpeg_quality;
  size_t fb_count;
  int fb_location, grab_mode;
};
struct camera_fb_t { uint8_t* buf; size_t len; };
struct sensor_t { int (*set_whitebal)(sensor_t*, int); int (*set_awb_gain)(sensor_t*, int); int (*set_wb_mode)(sensor_t*, int);
                  int (*set_hmirror)(sensor_t*, int); int (*set_vflip)(sensor_t*, int); };
int esp_camera_init(const camera_config_t*);
int esp_camera_deinit();
camera_fb_t* esp_camera_fb_get();
void esp_camera_fb_return(camera_fb_t*);
inline int sahteAyar(sensor_t*, int) { return 0; }
inline sensor_t* esp_camera_sensor_get() { static sensor_t s{sahteAyar, sahteAyar, sahteAyar, sahteAyar, sahteAyar}; return &s; }
