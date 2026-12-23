#pragma once
#include <stddef.h>
#include <stdint.h>
// Satır biçimi:  #metin*ABCD\n   (ABCD: metnin CRC-16'sı, onaltılık)
// Bozuk satıra yanıt verilmez, bilgisayar yeniden sorar.
uint16_t crc16(const uint8_t* v, size_t n, uint16_t c = 0xFFFF);   // CRC-16/CCITT-FALSE
struct SatirOkur {
  char b[128];
  uint8_t n = 0;
  bool tasti = false;
  bool ekle(char c);             // satır tamamlanınca true, metin b'de
};
bool cerceveCoz(char* satir);    // "#...*ABCD" ise sağlamlığını denetler, metni başa kaydırır
