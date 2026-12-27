// Örnek BME280 katsayıları. T ve P: Bosch BMP280 veri sayfasındaki hesap örneği.
// Nem: gerçekçi seçilmiş örnek değerler (H1 75, H2 361, H3 0, H4 324, H5 50, H6 30).
#pragma once
#include <stdint.h>
#define IKI(x) (uint8_t)((x) & 255), (uint8_t)(((x) >> 8) & 255)
static const uint8_t ORNEK_K[26] = { IKI(27504), IKI(26435), IKI(-1000), IKI(36477), IKI(-10685), IKI(3024), IKI(2855),
  IKI(140), IKI(-7), IKI(15500), IKI(-14600), IKI(6000), 0, 75 };
static const uint8_t ORNEK_N[7] = { IKI(361), 0, 324 >> 4, (324 & 15) | (50 & 15) << 4, 50 >> 4, 30 };
