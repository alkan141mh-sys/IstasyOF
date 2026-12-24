#include <stdarg.h>
#include "ayarlar.h"
#include "isitici.h"
#include "komut.h"
#include "olcum.h"
#include "ruzgar.h"
#include "yon.h"

static void yaz(Hat& h, bool cerceveli, const char* bicim, ...) {
  char b[900];
  va_list a;
  va_start(a, bicim);
  int n = vsnprintf(b, sizeof b, bicim, a);
  va_end(a);
  if (n < 0) return;
  if (n >= (int)sizeof b) n = sizeof b - 1;
  if (!cerceveli) { h.s->write((const uint8_t*)b, n); h.s->write('\n'); return; }
  char k[8];
  snprintf(k, sizeof k, "*%04X\n", crc16((const uint8_t*)b, n));
  h.s->write('#'); h.s->write((const uint8_t*)b, n); h.s->write((const uint8_t*)k, 6);
}

static long deger(const char* m, const char* ad, long yoksa) {   // "sil=1" gibi
  const char* p = strstr(m, ad);
  return p ? strtol(p + strlen(ad), nullptr, 10) : yoksa;
}

static void durumYaz(Hat& h, bool c) {
  char cam[12] = "null";
  if (!isnan(isi.camC)) snprintf(cam, sizeof cam, "%.1f", isi.camC);
  char der[8] = "null", ad[16] = "null";
  if (yon.var && !yon.degisken) snprintf(der, sizeof der, "%d", (int)(yon.derece + 0.5f) % 360);
  if (yon.var) snprintf(ad, sizeof ad, "\"%s\"", yon.degisken ? "degisken" : yonAdi(yon.derece));
  yaz(h, c, "{\"surum\":\"%s\",\"sure\":%lu,\"is\":\"%s\",\"istek\":%lu,\"kamera\":%s,\"cam\":%s,\"isitici\":\"%s\",\"guc\":%d,\"hedef\":%.0f,\"isi_hata\":\"%s\",\"silecek\":\"%s\",\"park\":%u,\"son\":%u,\"silme\":%lu,\"seviye\":\"%s\",\"hamle\":%.0f,\"en_hamle\":%.0f,\"ort\":%.0f,\"durgun\":%lu,\"ruzgar_hata\":\"%s\",\"yon\":%s,\"yon_derece\":%s,\"yon_anlik\":%d,\"yon_hata\":\"%s\"}",
      SURUM, (unsigned long)(millis() / 1000), olcDurumAdi(), (unsigned long)sonIstek.no, kameraVar ? "true" : "false", cam,
      isi.oto ? "oto" : "kapali", (int)(isi.guc * 100 + 0.5f), isi.hedef, isiHataAdi(isi.hata),
      !silAyar.park ? "ayarsiz" : silecekMesgul() ? "mesgul" : "hazir", silAyar.park, silAyar.son, (unsigned long)silmeSayisi,
      seviyeAdi(rzg.seviye), rzg.hamle, rzg.enHamle, rzg.ort, (unsigned long)rzg.durgunSn, ruzgarHataAdi(rzg.hata),
      ad, der, yon.anlik, yonHataAdi(yon.hata));
}

static void fotolarYaz(Hat& h, bool c) {
  char b[120];
  int n = 0;
  b[0] = 0;
  for (int i = 0; i < fotoSayisi; i++)
    n += snprintf(b + n, sizeof b - n, "%s[\"%c\",%lu,%u,\"%04X\"]", i ? "," : "", foto[i].tur, (unsigned long)foto[i].ms, (unsigned)foto[i].boy, foto[i].crc);
  yaz(h, c, "{\"istek\":%lu,\"sil\":\"%s\",\"foto\":[%s]}", (unsigned long)sonIstek.no, olcSil, b);
}

// Yanıt: "@no konum boy CRC\n" ve ardından ham baytlar. CRC başlığı da kapsar.
static void parcaYaz(Hat& h, const char* m) {
  unsigned i, konum, boy;
  if (olcDurum != OLC_BOS) { yaz(h, true, "{\"hata\":\"mesgul\"}"); return; }
  if (sscanf(m, "%u %u %u", &i, &konum, &boy) != 3 || i >= fotoSayisi || konum >= foto[i].boy || !boy) { yaz(h, true, "{\"hata\":\"parca\"}"); return; }
  if (boy > PARCA_BOYU) boy = PARCA_BOYU;
  if (boy > foto[i].boy - konum) boy = foto[i].boy - konum;
  char b[48];
  int n = snprintf(b, sizeof b, "@%u %u %u ", i, konum, boy);
  uint16_t c = crc16(foto[i].veri + konum, boy, crc16((const uint8_t*)b, n));
  n += snprintf(b + n, sizeof b - n, "%04X\n", c);
  h.s->write((const uint8_t*)b, n);
  h.s->write(foto[i].veri + konum, boy);
}

static void calistir(Hat& h, const char* m, bool c) {
  auto bas = [&](const char* k) -> const char* {
    size_t n = strlen(k);
    if (strncmp(m, k, n) || (m[n] && m[n] != ' ')) return nullptr;
    return m[n] ? m + n + 1 : m + n;
  };
  auto sonuc = [&](bool t, const char* neden) { t ? yaz(h, c, "{\"tamam\":true}") : yaz(h, c, "{\"hata\":\"%s\"}", neden); };
  const char* p;
  if ((p = bas("durum"))) durumYaz(h, c);
  else if ((p = bas("olc"))) {
    Istek i;
    i.no = deger(p, "no=", 0);
    i.sil = deger(p, "sil=", 0);
    i.bekle = constrain(deger(p, "bekle=", 5), 0L, 30L);
    sonuc(olcumIste(i), "mesgul");
  }
  else if ((p = bas("fotolar"))) { if (olcDurum != OLC_BOS) sonuc(false, "mesgul"); else fotolarYaz(h, c); }
  else if ((p = bas("parca")) && c) parcaYaz(h, p);
  else if ((p = bas("sil"))) {
    if (olcDurum != OLC_BOS) { sonuc(false, "mesgul"); return; }
    SilSonuc s = silecekSil(!strcmp(p, "zorla"));
    sonuc(s == SIL_OLDU, silSonucAdi(s));
  }
  else if ((p = bas("servo"))) sonuc(olcDurum == OLC_BOS && silecekGit(atoi(p)), "600-2400 arasi olmali ya da mesgul");
  else if ((p = bas("silecek_ayar"))) {
    int a = 0, b = 0;
    sonuc(sscanf(p, "%d %d", &a, &b) == 2 && silecekAyarla(a, b), "ornek: silecek_ayar 811 2189");
  }
  else if ((p = bas("isitici"))) {
    if (!strcmp(p, "oto")) isi.oto = true;
    else if (!strcmp(p, "kapali")) isi.oto = false;
    else { sonuc(false, "oto ya da kapali"); return; }
    sonuc(true, "");
  }
  else if ((p = bas("hedef"))) {
    float t = atof(p);
    bool t2 = t >= 5 && t <= 45;
    if (t2) isi.hedef = t;
    sonuc(t2, "5-45 arasi olmali");
  }
  else if ((p = bas("kuzey"))) sonuc(yonKuzey(atof(p)), "algilayici okunamiyor ya da aci 0-359 degil");
  else if ((p = bas("yeniden")) && olcDurum == OLC_BOS && !silecekMesgul()) { sonuc(true, ""); h.s->flush(); delay(50); ESP.restart(); }
  else if ((p = bas("yardim")) && !c)
    yaz(h, c, "durum | sil | servo 1500 | silecek_ayar PARK SON | isitici oto/kapali | hedef 30 | kuzey | olc sil=1 bekle=5 | fotolar | yeniden");
  else sonuc(false, "bilinmeyen komut");
}

void hatAdim(Hat& h) {
  while (h.s->available()) {
    if (!h.o.ekle((char)h.s->read())) continue;
    bool c = h.o.b[0] == '#';
    if (c ? !cerceveCoz(h.o.b) : !h.duzYaziOlur) continue;
    if (c) delay(3);      // bilgisayar tarafındaki çevirici hattı bıraksın
    calistir(h, h.o.b, c);
    return;
  }
}
