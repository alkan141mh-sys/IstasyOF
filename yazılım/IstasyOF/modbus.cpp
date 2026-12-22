#include "modbus.h"

uint16_t modbusCrc(const uint8_t* v, int n) {
  uint16_t c = 0xFFFF;
  while (n--) { c ^= *v++; for (int i = 0; i < 8; i++) c = c & 1 ? (c >> 1) ^ 0xA001 : c >> 1; }
  return c;
}

void modbusIstek(uint8_t* v, uint8_t adres, uint8_t islev, uint16_t yazmac, uint16_t adet) {
  v[0] = adres; v[1] = islev; v[2] = yazmac >> 8; v[3] = yazmac; v[4] = adet >> 8; v[5] = adet;
  uint16_t c = modbusCrc(v, 6); v[6] = c; v[7] = c >> 8;
}

ModbusSonuc modbusCoz(const uint8_t* v, int n, uint8_t adres, uint8_t islev, uint16_t adet, uint16_t* cikis) {
  if (n == 0) return MB_YANIT_YOK;
  if (n < 5) return MB_KISA;
  if (v[0] != adres || (v[1] & 0x7F) != islev) return MB_YANLIS;
  int boy = v[1] & 0x80 ? 5 : 5 + v[2];
  if (n < boy) return MB_KISA;
  if (modbusCrc(v, boy - 2) != (uint16_t)(v[boy - 2] | v[boy - 1] << 8)) return MB_CRC;
  if (v[1] & 0x80) return MB_RET;                       // sensör "bu register yok" dedi
  if (v[2] != adet * 2) return MB_YANLIS;
  for (int i = 0; i < adet; i++) cikis[i] = v[3 + 2 * i] << 8 | v[4 + 2 * i];
  return MB_TAMAM;
}

const char* modbusMetin(ModbusSonuc s) {
  static const char* m[] = {"tamam", "yanıt yok", "yanıt yarım kaldı", "yanıt bozuk (CRC)",
                            "beklenmeyen yanıt", "sensör bu register'ı reddetti"};
  return m[s];
}

bool sensorDegeri(const SensorTanimi& t, const uint16_t* h, float& d) {
  float ham = t.tur == S16 ? (float)(int16_t)h[0]
            : t.tur == U32 ? (float)((uint32_t)h[0] << 16 | h[1]) : (float)h[0];
  d = ham * t.carpan + t.ekle;
  return d >= t.enaz && d <= t.encok;
}
