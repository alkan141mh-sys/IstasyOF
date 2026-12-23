#include <stdlib.h>
#include <string.h>
#include "protokol.h"

uint16_t crc16(const uint8_t* v, size_t n, uint16_t c) {
  while (n--) {
    c ^= (uint16_t)(*v++) << 8;
    for (int i = 0; i < 8; i++) c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1;
  }
  return c;
}

bool SatirOkur::ekle(char c) {
  if (c == '\n' || c == '\r') {
    bool tamam = n > 0 && !tasti;
    b[n] = 0; n = 0; tasti = false;
    return tamam;
  }
  if (c == '#') { n = 0; tasti = false; }        // hat gürültüsünden sonra yeniden eşlen
  if ((uint8_t)c < 32 || (uint8_t)c > 126) return false;
  if (n >= sizeof b - 1) { tasti = true; return false; }
  b[n++] = c;
  return false;
}

bool cerceveCoz(char* s) {
  size_t n = strlen(s);
  if (s[0] != '#' || n < 6 || s[n - 5] != '*') return false;
  char* son;
  unsigned long c = strtoul(s + n - 4, &son, 16);
  if (*son || c != crc16((const uint8_t*)s + 1, n - 6)) return false;
  memmove(s, s + 1, n - 6);
  s[n - 6] = 0;
  return true;
}
