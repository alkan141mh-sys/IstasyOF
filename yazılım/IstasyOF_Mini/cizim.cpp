#include "cizim.h"
#include <math.h>

static inline uint16_t karistir(uint16_t z, uint16_t r, int a) {      // a: 0..32
  uint32_t b = (z | (uint32_t)z << 16) & 0x07E0F81F, f = (r | (uint32_t)r << 16) & 0x07E0F81F;
  uint32_t s = (b + (((f - b) * a) >> 5)) & 0x07E0F81F;
  return s | s >> 16;
}

void Tuval::basla(int y, uint16_t z) { y0 = y; for (auto& p : px) p = z; }

inline void Tuval::nokta(int x, int y, uint16_t r, float a) {
  if (a <= 0 || x < 0 || x >= EKRAN_W) return;
  uint16_t& p = px[(y - y0) * EKRAN_W + x];
  p = a >= 1 ? r : karistir(p, r, (int)(a * 32 + 0.5f));
}

// Şerit ve ekranla kesişen satır/sütun aralığı
#define ARALIK(xa, xb, ya, yb) \
  int X0 = (int)floorf(xa), X1 = (int)ceilf(xb), Y0 = (int)floorf(ya), Y1 = (int)ceilf(yb); \
  X0 = X0 < 0 ? 0 : X0; X1 = X1 > EKRAN_W - 1 ? EKRAN_W - 1 : X1; \
  Y0 = Y0 < y0 ? y0 : Y0; Y1 = Y1 > y0 + SERIT_H - 1 ? y0 + SERIT_H - 1 : Y1; \
  for (int y_ = Y0; y_ <= Y1; y_++) for (int x_ = X0; x_ <= X1; x_++)

void Tuval::kutu(int x, int y, int w, int h, uint16_t r) {
  if (w <= 0 || h <= 0) return;
  ARALIK(x, x + w - 1, y, y + h - 1) px[(y_ - y0) * EKRAN_W + x_] = r;
}

void Tuval::yuvarlakKutu(float x, float y, float w, float h, float c, uint16_t r) {
  float mx = x + w / 2, my = y + h / 2, hx = w / 2 - c, hy = h / 2 - c;
  ARALIK(x - 1, x + w, y - 1, y + h) {
    float dx = fabsf(x_ + 0.5f - mx) - hx, dy = fabsf(y_ + 0.5f - my) - hy;
    float u;
    if (dx <= 0 || dy <= 0) u = fmaxf(dx, dy); else u = sqrtf(dx * dx + dy * dy);
    nokta(x_, y_, r, c - u + 0.5f);
  }
}

void Tuval::daire(float x, float y, float c, uint16_t r) {
  ARALIK(x - c - 1, x + c + 1, y - c - 1, y + c + 1) {
    float dx = x_ + 0.5f - x, dy = y_ + 0.5f - y;
    nokta(x_, y_, r, c - sqrtf(dx * dx + dy * dy) + 0.5f);
  }
}

void Tuval::halka(float x, float y, float c, float k, uint16_t r) {
  ARALIK(x - c - k, x + c + k, y - c - k, y + c + k) {
    float dx = x_ + 0.5f - x, dy = y_ + 0.5f - y;
    nokta(x_, y_, r, k / 2 - fabsf(sqrtf(dx * dx + dy * dy) - c) + 0.5f);
  }
}

void Tuval::cizgi(float x1, float y1, float x2, float y2, float k, uint16_t r) {
  float vx = x2 - x1, vy = y2 - y1, L = vx * vx + vy * vy;
  ARALIK(fminf(x1, x2) - k, fmaxf(x1, x2) + k, fminf(y1, y2) - k, fmaxf(y1, y2) + k) {
    float px_ = x_ + 0.5f - x1, py = y_ + 0.5f - y1;
    float t = L > 0 ? (px_ * vx + py * vy) / L : 0; t = t < 0 ? 0 : t > 1 ? 1 : t;
    float dx = px_ - t * vx, dy = py - t * vy;
    nokta(x_, y_, r, k / 2 - sqrtf(dx * dx + dy * dy) + 0.5f);
  }
}

void Tuval::ucgen(float x1, float y1, float x2, float y2, float x3, float y3, uint16_t r) {
  if ((x2 - x1) * (y3 - y1) - (x3 - x1) * (y2 - y1) < 0) { float t = x2; x2 = x3; x3 = t; t = y2; y2 = y3; y3 = t; }
  float ax[3] = {x1, x2, x3}, ay[3] = {y1, y2, y3};
  ARALIK(fminf(x1, fminf(x2, x3)) - 1, fmaxf(x1, fmaxf(x2, x3)) + 1, fminf(y1, fminf(y2, y3)) - 1, fmaxf(y1, fmaxf(y2, y3)) + 1) {
    float a = 1;
    for (int i = 0; i < 3; i++) {
      int j = (i + 1) % 3; float ex = ax[j] - ax[i], ey = ay[j] - ay[i];
      float u = (ex * (y_ + 0.5f - ay[i]) - ey * (x_ + 0.5f - ax[i])) / sqrtf(ex * ex + ey * ey + 1e-6f) + 0.5f;
      if (u < a) a = u;
    }
    nokta(x_, y_, r, a);
  }
}

static uint16_t harf(const char*& s) {                                 // UTF-8 -> kod
  uint8_t c = *s++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && *s) return (c & 0x1F) << 6 | (*s++ & 0x3F);
  if ((c & 0xF0) == 0xE0 && s[0] && s[1]) { uint16_t k = (c & 0x0F) << 12 | (s[0] & 0x3F) << 6 | (s[1] & 0x3F); s += 2; return k; }
  return '?';
}

static const Glif* bul(const YaziTipi& f, uint16_t k) {
  int a = 0, b = f.adet - 1;
  while (a <= b) { int m = (a + b) / 2; if (f.glif[m].kod == k) return &f.glif[m]; if (f.glif[m].kod < k) a = m + 1; else b = m - 1; }
  return nullptr;
}

int Tuval::genislik(const YaziTipi& f, const char* s) {
  int w = 0; while (*s) if (const Glif* g = bul(f, harf(s))) w += g->ilerle;
  return (w + 2) / 4;
}

int Tuval::yazi(int x, int y, const YaziTipi& f, uint16_t r, const char* s, Hiza h) {
  if (h != SOL) { int w = genislik(f, s); x -= h == SAG ? w : w / 2; }
  int kalem = x * 4;
  while (*s) {
    const Glif* g = bul(f, harf(s)); if (!g) continue;
    int gx = (kalem + 2) / 4 + g->x, gy = y + g->y; kalem += g->ilerle;
    if (gy >= y0 + SERIT_H || gy + g->h <= y0) continue;
    const uint8_t* v = f.veri + g->yer;
    for (int j = 0; j < g->h; j++) {
      int yy = gy + j; if (yy < y0 || yy >= y0 + SERIT_H) continue;
      for (int i = 0; i < g->w; i++) {
        int n = j * g->w + i, a = n & 1 ? v[n >> 1] & 15 : v[n >> 1] >> 4, xx = gx + i;
        if (!a || xx < 0 || xx >= EKRAN_W) continue;
        uint16_t& p = px[(yy - y0) * EKRAN_W + xx];
        p = a == 15 ? r : karistir(p, r, (a * 34) >> 4);
      }
    }
  }
  return (kalem + 2) / 4;
}
