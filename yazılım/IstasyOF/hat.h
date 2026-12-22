// RS485 hattı: sensörleri ayrı bir görevde sırayla okur.
#pragma once
#include "modbus.h"
struct Okuma { Kanal kanal; bool tamam; float deger; };
void hatBasla();
bool hatAl(Okuma& o);                 // okunmuş bir ölçüm varsa verir
ModbusSonuc hatSor(uint8_t adres, uint8_t islev, uint16_t yazmac, uint16_t adet, uint16_t* cikis, uint32_t bekle = 250);
