// Modbus RTU çerçeveleri. Donanımdan bağımsızdır.
#pragma once
#include "veri.h"
enum ModbusSonuc : uint8_t { MB_TAMAM, MB_YANIT_YOK, MB_KISA, MB_CRC, MB_YANLIS, MB_RET };
uint16_t modbusCrc(const uint8_t* v, int n);
void modbusIstek(uint8_t* v8, uint8_t adres, uint8_t islev, uint16_t yazmac, uint16_t adet); // 8 bayt
ModbusSonuc modbusCoz(const uint8_t* v, int n, uint8_t adres, uint8_t islev, uint16_t adet, uint16_t* cikis);
const char* modbusMetin(ModbusSonuc s);
bool sensorDegeri(const SensorTanimi& t, const uint16_t* ham, float& deger); // aralık dışıysa false
