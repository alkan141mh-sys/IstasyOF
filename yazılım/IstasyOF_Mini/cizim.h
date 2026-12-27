// Ekrana çizim. Görüntü, bellekte yer kazanmak için 40 satırlık şeritler
// hâlinde hazırlanır: sayfa her şerit için yeniden çizilir, şeridin dışı atılır.
#pragma once
#include <stdint.h>
#include <stddef.h>

struct Glif { uint16_t kod; uint32_t yer; uint8_t w, h; int8_t x, y; uint16_t ilerle; }; // ilerle: 1/4 piksel
struct YaziTipi { const uint8_t* veri; const Glif* glif; int adet; int buyukHarf; };
enum Hiza : uint8_t { SOL, ORTA_H, SAG };

constexpr int EKRAN_W = 320, EKRAN_H = 240, SERIT_H = 40;
constexpr uint16_t renk(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3; }

class Tuval {
public:
  uint16_t px[EKRAN_W * SERIT_H];
  int y0 = 0;
  void basla(int y, uint16_t zemin);
  void kutu(int x, int y, int w, int h, uint16_t r);
  void yuvarlakKutu(float x, float y, float w, float h, float yaricap, uint16_t r);
  void daire(float x, float y, float yaricap, uint16_t r);
  void halka(float x, float y, float yaricap, float kalinlik, uint16_t r);
  void cizgi(float x1, float y1, float x2, float y2, float kalinlik, uint16_t r);
  void ucgen(float x1, float y1, float x2, float y2, float x3, float y3, uint16_t r);
  // y, harflerin oturduğu taban çizgisidir. Dönüş: yazının bittiği x
  int yazi(int x, int y, const YaziTipi& f, uint16_t r, const char* s, Hiza h = SOL);
  static int genislik(const YaziTipi& f, const char* s);
private:
  void nokta(int x, int y, uint16_t r, float a);
};
