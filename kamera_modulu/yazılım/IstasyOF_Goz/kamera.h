#pragma once
#include <stddef.h>
#include <stdint.h>
struct Foto {
  uint8_t* veri = nullptr;
  size_t yer = 0, boy = 0;
  uint32_t ms = 0;        // silmenin bitişinden (silinmediyse ölçüm başından) beri
  uint16_t crc = 0;
  char tur = 0;           // 'b' bulut (ilk), 'y' yağmur (sonraki)
};
extern bool kameraVar;
bool kameraBaslat();
void kameraAdim(uint32_t ms);          // açılmadıysa dakikada bir yeniden dener
bool kameraCek(Foto& f);               // o anki görüntüyü f'nin belleğine kopyalar
