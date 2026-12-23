#pragma once
#include <Arduino.h>
#include "protokol.h"
// Aynı komutlar iki yoldan gelir: USB (düz yazı da olur) ve RS485 (yalnız CRC'li satır).
struct Hat { Stream* s; bool duzYaziOlur; SatirOkur o; };
void hatAdim(Hat& h);
