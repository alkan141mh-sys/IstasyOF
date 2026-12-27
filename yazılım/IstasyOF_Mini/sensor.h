// Dışarıdaki BME280: kendi I2C hattında, beklemeden okunur.
#pragma once
#include "bme280.h"
void sensorBasla();
bool sensorIsle(BmeOlcum& o);          // sık çağır; bir okuma bittiğinde true (hatalıysa değerler NAN)
SensorTur sensorTur();
uint8_t sensorAdres();
int sensorTara(uint8_t* adresler, int enCok);
