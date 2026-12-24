// Sanal kart: gerçek kart yazılımını bilgisayarda çalıştırır. RS485 yerine stdin/stdout.
// Fotoğrafları verilen klasörden alır: b.jpg bulut, y.jpg yağmur. Pervane hızı ruzgar.txt içindedir (km/sa). Zaman 10 kat hızlı akar.
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "../IstasyOF_Goz/IstasyOF_Goz.ino"
#include <Preferences.h>
#include <esp_camera.h>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>
#include <vector>
#include "ruzgar.h"
#include <Wire.h>

static auto t0 = std::chrono::steady_clock::now();
uint32_t sahteMs() { return (uint32_t)(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() * 10); }
void sahteBekle(uint32_t ms) { std::this_thread::sleep_for(std::chrono::microseconds(ms * 100)); }
static uint32_t anlikUs = 0;
uint32_t micros() { return anlikUs; }
HardwareSerial Serial, Serial1;
static std::string klasor;
static std::vector<uint8_t> veri;
static camera_fb_t fb;
int esp_camera_init(const camera_config_t*) { return 0; }
int esp_camera_deinit() { return 0; }
camera_fb_t* esp_camera_fb_get() {
  std::string ad = olcDurum == OLC_BEKLIYOR ? "/y.jpg" : "/b.jpg";
  std::ifstream f(klasor + ad, std::ios::binary);
  veri.assign(std::istreambuf_iterator<char>(f), {});
  fb = {veri.data(), veri.size()};
  return &fb;
}
void esp_camera_fb_return(camera_fb_t*) {}

static void pervane() {
  static double siradaki = 0, hz = 0;
  static uint32_t bakis = 0;
  uint32_t ms = sahteMs();
  if (ms - bakis > 500 || !bakis) { double v = 0; std::ifstream(klasor + "/ruzgar.txt") >> v; hz = v / ruzgarKmsa(1) * MIKNATIS; bakis = ms; }
  if (hz <= 0) { siradaki = ms; return; }
  for (; siradaki <= ms; siradaki += 1000 / hz) { anlikUs = (uint32_t)(int64_t)(siradaki * 1000); pin[PIN_PERVANE] = LOW; kesme(); pin[PIN_PERVANE] = HIGH; }
}

int main(int n, char** a) {
#ifdef _WIN32
  _setmode(0, _O_BINARY); _setmode(1, _O_BINARY);
#endif
  klasor = n > 1 ? a[1] : ".";
  if (n > 2) ntcMv = atof(a[2]);
  kalici["park"] = 811; kalici["son"] = 2189;
  kalici["kuzey"] = 0; sahteAci = 315;       // kuzeybatı
  std::mutex m; std::string gelen; std::atomic<bool> bitti{false};
  std::thread([&] { int c; while ((c = getchar()) != EOF) { std::lock_guard<std::mutex> k(m); gelen += (char)c; } bitti = true; }).detach();
  setup();
  while (!bitti) {
    { std::lock_guard<std::mutex> k(m); Serial1.gelen += gelen; gelen.clear(); }
    pervane();
    loop();
    if (!Serial1.giden.empty()) { fwrite(Serial1.giden.data(), 1, Serial1.giden.size(), stdout); fflush(stdout); Serial1.giden.clear(); }
  }
  _Exit(0);
}
