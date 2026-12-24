"""Bilgisayar programını üretilmiş görüntülerle ve sanal kartla dener."""
import csv, os, random, subprocess, sys, tempfile, threading, time
from concurrent.futures import ProcessPoolExecutor
from datetime import datetime, timedelta, timezone

T = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [T, os.path.join(T, "..", "bilgisayar")]
sys.stdout.reconfigure(encoding="utf-8")
import analiz, goz, hat, uretec

F = 0.4475
sayi = hata = 0


def kontrol(ad, kosul, ek=""):
    global sayi, hata
    sayi += 1
    if not kosul:
        hata += 1
        print("  HATA:", ad, ek)


def yagmur_dene(a):
    once, sonra, sure = a
    return a, analiz.damlalar(*(analiz.Kare(uretec.goruntu(**x)) for x in (once, sonra)), sure, F)


def bulut_dene(a):
    return a, analiz.bulut(analiz.Kare(uretec.goruntu(bulut=a[0], gok=a[1], isik=a[2])), F)


class Boru:
    """Sanal kartın stdin/stdout'unu seri port gibi gösterir. bozuk>0: baytları rastgele bozar, düşürür"""
    baudrate = 1000000

    def __init__(self, komut, bozuk=0.0):
        self.s = subprocess.Popen(komut, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.b, self.k, self.bozuk, self.r = bytearray(), threading.Condition(), bozuk, random.Random(5)
        threading.Thread(target=self._oku, daemon=True).start()

    def _boz(self, v):
        if not self.bozuk:
            return v
        return bytes(c ^ (1 << self.r.randrange(8)) if self.r.random() < self.bozuk else c for c in v if self.r.random() >= self.bozuk / 4)

    def _oku(self):
        while v := os.read(self.s.stdout.fileno(), 4096):
            with self.k:
                self.b += self._boz(v)
                self.k.notify()

    def read(self, n):
        with self.k:
            if not self.b:
                self.k.wait(0.05)
            v, self.b = bytes(self.b[:n]), self.b[n:]
            return v

    def write(self, v):
        self.s.stdin.write(self._boz(v))
        self.s.stdin.flush()

    def reset_input_buffer(self):
        with self.k:
            self.b.clear()

    def close(self):
        self.s.stdin.close()
        self.s.wait(5)


def ruzgar_yaz(k, v):
    with open(os.path.join(k, "ruzgar.txt"), "w") as f:
        f.write(str(v))


def durum(**k):
    return {"seviye": "sakin", "hamle": 5, "en_hamle": 8, "ort": 4, "durgun": 0, "ruzgar_hata": "", "yon": "kuzeybati", "yon_derece": 315, "yon_anlik": 312, "yon_hata": "", "cam": 25.0, "guc": 60, "isi_hata": "", "kamera": True, **k}


def uctan_uca(exe):
    ayar = goz.ayar_oku(os.path.join(T, "..", "bilgisayar", "ayar.json"))
    ogle = datetime(2026, 6, 21, 9, 0, tzinfo=timezone.utc)
    with tempfile.TemporaryDirectory() as k:
        for ad, damla in (("b", 0), ("y", 14)):
            with open(os.path.join(k, ad + ".jpg"), "wb") as f:
                f.write(uretec.jpeg(uretec.goruntu(tohum=damla, damla=damla)))
        ruzgar_yaz(k, 45)
        p = Boru([exe, k])
        h = hat.Hat(p)
        o = h.olc(sil=True, bekle=5)
        kontrol("iki fotoğraf", [f["tur"] for f in o["foto"]] == ["b", "y"])
        for f in o["foto"]:
            with open(os.path.join(k, f["tur"] + ".jpg"), "rb") as g:
                kontrol(f"fotoğraf {f['tur']} bire bir geldi", f["jpeg"] == g.read())
        o["durum"] = h.durum()
        s = goz.degerlendir(o, ayar, ogle)
        kontrol("uçtan uca seviye", s["seviye"] == "dikkat" and abs(s["yaklasik_hamle_kmsa"] - 45) <= 4, s)
        kontrol("uçtan uca yön", s["yon"] == "kuzeybati" and s["yon_derece"] == 315 and "kuzeybatıdan" in goz.yazi(s), s)
        kontrol("uçtan uca bulut", s["bulut"] == "açık", s)
        kontrol("uçtan uca yağmur", s["yagmur"] in ("hafif", "kuvvetli") and s["silecek"] == "yapildi", s)
        # izle: yağmur görünce sonraki ölçümde siler, dosyaya yazar, tehlikede ses verir
        ayar["klasor"] = os.path.join(k, "kayit")
        saat, silmeler, sesler, gercek = [ogle], [], [], h.olc

        def bekle(sn):                     # bekleme arasında fırtına çıkar
            saat[0] += timedelta(seconds=sn)
            if saat[0] >= ogle + timedelta(seconds=20):
                ruzgar_yaz(k, 100)
            time.sleep(0.1)                # sanal kartta 1 saniye
        h.olc = lambda **a: (silmeler.append(a["sil"]), gercek(**a))[1]
        goz.izle(lambda: h, ayar, 2, bekle, lambda: saat[0], lambda: sesler.append(saat[0]))
        kontrol("yağmurdan sonraki ölçümde siler", silmeler == [False, True], silmeler)
        oku = lambda ad: list(csv.reader(open(os.path.join(ayar["klasor"], ad), encoding="utf-8-sig", newline=""), delimiter=";"))
        l, u = oku("GOZ_2026-06-21.csv"), oku("UYARILAR.csv")
        kontrol("CSV", len(l) == 3 and l[0] == goz.SUTUN and all(len(x) == len(goz.SUTUN) for x in l), l)
        kontrol("uyarılar sırayla", [x[1] for x in u[1:]][0] == "dikkat" and u[-1][1] == "firtina" and len(u) <= 5, u)
        kontrol("fırtına ölçümü beklemeden bildirilir", sesler and sesler[0] - ogle < timedelta(seconds=60), sesler)
        kontrol("ses dakikada birden sık değil", len(sesler) <= 4, sesler)
        kontrol("fotoğraf 10 dakikada bir saklanır", len(os.listdir(os.path.join(ayar["klasor"], "2026-06-21"))) == 1)
        # Gece: fotoğraf istemez, pervaneye bakar
        o = goz.olc(h, ayar, ogle + timedelta(hours=12), True)
        s = goz.degerlendir(o, ayar, ogle + timedelta(hours=12))
        kontrol("gece yalnız rüzgâr", o["foto"] is None and s["bulut"] is None and s["yagmur"] is None and s["seviye"] == "firtina" and len(silmeler) == 2, s)
        p.close()
        # Bağlantı koparsa program durmaz, uyarır
        goz.izle(lambda: (_ for _ in ()).throw(hat.HatHatasi("deneme")), ayar, 2, lambda sn: None, lambda: ogle, lambda: sesler.append("koptu"))
        kontrol("bağlantı kopunca bir kez uyarır", oku("UYARILAR.csv")[-1][1] == "bilinmiyor" and sesler.count("koptu") == 1, sesler)
        # Gürültülü hat: her 10.000 baytta 1 bozulma
        p = Boru([exe, k], bozuk=1e-4)
        h = hat.Hat(p, sure=0.5, deneme=8)
        for i in range(3):
            o = h.olc(bekle=1)
            kontrol("gürültülü hatta fotoğraflar sağlam", len(o["foto"]) == 2 and all(f["jpeg"] == open(os.path.join(k, f["tur"] + ".jpg"), "rb").read() for f in o["foto"]))
        kontrol("gürültüde yeniden istedi", h.tekrar > 0, h.tekrar)
        print(f"  gürültülü hatta {h.tekrar} parça yeniden istendi")
        p.close()


def nobetci_testi():
    ogle = datetime(2026, 6, 21, 9, 0, tzinfo=timezone.utc)
    ayar = goz.ayar_oku(os.path.join(T, "..", "bilgisayar", "ayar.json"))
    with tempfile.TemporaryDirectory() as k:
        z, ses = [ogle], []
        n = goz.Nobetci(k, lambda: z[0], lambda: ses.append(z[0]))
        for sn in range(0, 300, 5):
            z[0] = ogle + timedelta(seconds=sn)
            n(durum(seviye="tehlike" if 100 <= sn < 230 else "sakin", en_hamle=70 if 100 <= sn < 230 else 10))
        kontrol("ses hemen ve dakikada bir", [(x - ogle).total_seconds() for x in ses] == [100, 160, 220], ses)
    for d, b in ((durum(ruzgar_hata="donmuyor"), "dönmedi"), (durum(ruzgar_hata="parazit", seviye="bilinmiyor"), "güvenme"), (durum(isi_hata="ntc_kopuk"), "ısıtıcı"), (durum(yon=None, yon_derece=None, yon_hata="kopuk"), "kablosuna"), (durum(kamera=False), "kamera yok")):
        s = goz.degerlendir({"durum": d, "sil": "istenmedi", "foto": []}, ayar, ogle)
        kontrol(f"not: {b}", b in s["not"] and goz.yazi(s), s)
        kontrol("bilinmeyen seviyede hız yazılmaz", (s["yaklasik_hamle_kmsa"] is None) == (d["seviye"] == "bilinmiyor"))
    kontrol("yön yoksa yazılmaz", "None" not in goz.yazi(goz.degerlendir({"durum": durum(yon=None, yon_derece=None), "sil": "istenmedi", "foto": None}, ayar, ogle)))
    kontrol("her yönün adı var", len(goz.YON) == 9 and set(goz.YON_HATA) == {"kopuk", "miknatis_yok", "ayarsiz", "takili"})
    kontrol("her seviyenin adı var", set(goz.SEVIYE) == {"sakin", "dikkat", "tehlike", "firtina", "bilinmiyor"})


def goruntu_testi():
    nobetci_testi()
    parca = dict(bulut=0.4, tohum=1)
    yag = [({}, dict(tohum=2), 10), (parca, {**parca, "tohum": 2, "kaydir": 0.1}, 10), (dict(bulut=0.7), dict(bulut=0.7, tohum=2, kaydir=0.03), 10),
           (parca, {**parca, "kaydir": 0.1, "damla": 8}, 10), ({}, dict(tohum=2, damla=6), 10), ({}, dict(tohum=3, damla=40), 5),
           (dict(damla=12), dict(damla=12), 10)]
    bul = [(0, (70, 120, 200), 1), (0, (70, 120, 200), 0.6), (1, (70, 120, 200), 1), (1, (70, 120, 200), 0.4), (0.3, (70, 120, 200), 1)]
    with ProcessPoolExecutor(max(2, (os.cpu_count() or 4) // 2)) as h:
        r3, r4 = h.map(yagmur_dene, yag), h.map(bulut_dene, bul)
        for i, ((_, m), b) in enumerate(zip(r3, ["yok", "yok", "yok", "hafif", "hafif", "kuvvetli", "yok"])):
            kontrol(f"yağmur {i} {b}", m["sinif"] == b, m)
        for (b, g, i), y in r4:
            kontrol(f"bulut {b} ışık {i}", y and (y["yuzde"] < 5 if b == 0 else y["yuzde"] > 95 if b == 1 else 10 < y["yuzde"] < 90), y)
    kontrol("160° mercek", abs(analiz.mercek(160) - F) < 0.001)
    kontrol("haziran öğle güneşi", abs(analiz.gunes_yuksekligi(datetime(2026, 6, 21, 9, 20, tzinfo=timezone.utc), 40.95, 40.27) - 72.5) < 0.5)
    kontrol("gece yarısı güneş altta", analiz.gunes_yuksekligi(datetime(2026, 12, 21, 21, tzinfo=timezone.utc), 40.95, 40.27) < -60)


def main(exe):
    uctan_uca(exe) if exe else goruntu_testi()
    print(f"test_goz ({'uçtan uca' if exe else 'görüntü'}): {sayi} kontrol, {hata} hata")
    return hata > 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1] if len(sys.argv) > 1 else None))
