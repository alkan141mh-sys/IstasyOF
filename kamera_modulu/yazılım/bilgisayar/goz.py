"""İstasyOF Göz bilgisayar programı.
  python goz.py durum            kartın durumu
  python goz.py silecek          sileceğin iki uç konumunu ayarla (ilk kurulum)
  python goz.py foto [ad.jpg]    bir fotoğraf çek
  python goz.py ruzgar           pervaneyi canlı izle (elle çevirerek dene, arabayla ayarla)
  python goz.py kuzey [derece]   yön göstergesini ayarla (ok ucu kuzeye ya da bilinen bir yöne bakarken)
  python goz.py olc [--sil]      bir ölçüm yap, sonucu yaz
  python goz.py izle             sürekli ölç, tehlikede uyar, günlük CSV dosyasına kaydet
  python goz.py komut "..."      karta doğrudan komut gönder
Gerekenler: python -m pip install pyserial pillow"""
import csv, json, os, sys, time
from datetime import datetime, timedelta
import analiz
from hat import Hat, HatHatasi, port_ac

KOK = os.path.dirname(os.path.abspath(__file__))
SUTUN = ["zaman", "seviye", "yaklasik_hamle_kmsa", "yaklasik_ortalama_kmsa", "yon", "yon_derece", "bulut_yuzde", "bulut", "yagmur", "damla",
         "cam_c", "isitici_yuzde", "silecek", "not"]
SEVIYE = {"sakin": "SAKİN", "dikkat": "DİKKAT", "tehlike": "TEHLİKE", "firtina": "FIRTINA", "bilinmiyor": "BİLİNMİYOR"}
RUZGAR_HATA = {"donmuyor": "pervane 24 saattir hiç dönmedi: buz, kir ya da kopuk kablo olabilir, bak",
               "parazit": "pervane algılayıcısından saçma sayı geliyor, seviyeye güvenme"}

YON = {"kuzey": "kuzeyden", "kuzeydogu": "kuzeydoğudan", "dogu": "doğudan", "guneydogu": "güneydoğudan", "guney": "güneyden",
       "guneybati": "güneybatıdan", "bati": "batıdan", "kuzeybati": "kuzeybatıdan", "degisken": "yönü değişken"}
YON_HATA = {"kopuk": "yön göstergesi yanıt vermiyor: kablosuna bak", "miknatis_yok": "yön göstergesinin mıknatısı görünmüyor",
            "ayarsiz": "yön göstergesinin kuzeyi ayarlanmadı", "takili": "yön göstergesi rüzgârda 6 saattir kıpırdamadı: buz ya da kir olabilir, bak"}


def ayar_oku(yol):
    with open(yol, encoding="utf-8") as f:
        return json.load(f)


def gunes(a, zaman):
    return analiz.gunes_yuksekligi(zaman, a["enlem"], a["boylam"])


def degerlendir(o, a, zaman):
    """Bir ölçümden CSV satırı çıkarır. o["foto"] None ise gecedir, fotoğraf istenmemiştir"""
    d, notlar = o["durum"], []
    s = dict.fromkeys(SUTUN)
    s.update(zaman=zaman.strftime("%Y-%m-%d %H:%M:%S"), seviye=d["seviye"], cam_c=d["cam"], isitici_yuzde=d["guc"], silecek=o["sil"])
    if d["ruzgar_hata"]:
        notlar.append(RUZGAR_HATA[d["ruzgar_hata"]])
    if d["seviye"] != "bilinmiyor":
        s.update(yaklasik_hamle_kmsa=d["en_hamle"], yaklasik_ortalama_kmsa=d["ort"])
    s.update(yon=d["yon"], yon_derece=d["yon_derece"])
    if d["yon_hata"]:
        notlar.append(YON_HATA[d["yon_hata"]])
    if d["isi_hata"]:
        notlar.append("ısıtıcı: " + d["isi_hata"])
    if o["foto"] is None:
        notlar.append("gece: bulut ve yağmur ölçülmez")
    else:
        if o["sil"] not in ("yapildi", "istenmedi"):
            notlar.append("silinemedi: " + o["sil"])
        if not d["kamera"]:
            notlar.append("kamera yok")
        elif not o["foto"]:
            notlar.append("fotoğraf çekilemedi")
        k = {f["tur"]: (f["ms"], analiz.Kare(f["jpeg"])) for f in o["foto"]}
        f, yukseklik = analiz.mercek(a["mercek_derece"]), gunes(a, zaman)
        if "b" in k and yukseklik > 5:
            b = analiz.bulut(k["b"][1], f, a["bulut_esigi"])
            if b:
                s.update(bulut_yuzde=b["yuzde"], bulut=b["sinif"])
        if "b" in k and "y" in k and yukseklik > -3:
            m = analiz.damlalar(k["b"][1], k["y"][1], (k["y"][0] - k["b"][0]) / 1000, f, a["damla_esigi"], a["en_az_damla"])
            s.update(yagmur=m["sinif"], damla=m["damla"])
    s["not"] = "; ".join(notlar)
    return s


def olc(h, a, zaman, sil=False, bekle=5):
    """Gündüz fotoğraflı ölçüm, gece yalnız pervane"""
    if gunes(a, zaman) > -3:
        return h.olc(sil=sil, bekle=bekle)
    return {"durum": h.durum(), "sil": "istenmedi", "foto": None}


def yazi(s):
    v = lambda k, b="": "-" if s[k] is None else f"{s[k]}{b}".replace(".", ",")
    return (f"{s['zaman']}  rüzgâr {SEVIYE[s['seviye']]} (hamle yaklaşık {v('yaklasik_hamle_kmsa', ' km/sa')}{', ' + YON[s['yon']] if s['yon'] else ''}) | bulut {v('bulut')} "
            f"{v('bulut_yuzde', '%')} | yağmur {v('yagmur')} | cam {v('cam_c', ' °C')}" + (f" | {s['not']}" if s["not"] else ""))


def csv_ekle(yol, sutun, satir):
    os.makedirs(os.path.dirname(yol), exist_ok=True)
    yeni = not os.path.exists(yol)
    with open(yol, "a", encoding="utf-8-sig" if yeni else "utf-8", newline="") as f:
        w = csv.writer(f, delimiter=";")
        if yeni:
            w.writerow(sutun)
        w.writerow(["" if v is None else str(v).replace(".", ",") if isinstance(v, float) else v for v in satir])


def otur():
    try:
        import winsound
        winsound.MessageBeep(winsound.MB_ICONHAND)
    except (ImportError, RuntimeError):
        print("\a", end="", flush=True)


class Nobetci:
    """Seviye değişince yazar, UYARILAR.csv'ye ekler. Tehlike sürdükçe dakikada bir ses verir."""

    def __init__(self, klasor, simdi, ses=otur):
        self.klasor, self.simdi, self.ses, self.seviye, self.son_ses = klasor, simdi, ses, "sakin", None

    def __call__(self, d):
        self.bildir(d["seviye"], d["en_hamle"], d["yon"])

    def bildir(self, seviye, hamle=None, yon=None):
        z = self.simdi()
        if seviye != self.seviye:
            self.seviye, self.son_ses = seviye, None
            ek = f", hamle yaklaşık {hamle} km/sa" if hamle is not None and seviye != "bilinmiyor" else ""
            ek += f", {YON[yon]}" if yon else ""
            print(f"{z:%Y-%m-%d %H:%M:%S}  *** RÜZGÂR {SEVIYE[seviye]}{ek} ***", flush=True)
            csv_ekle(os.path.join(self.klasor, "UYARILAR.csv"), ["zaman", "seviye", "yaklasik_hamle_kmsa", "yon"],
                     [f"{z:%Y-%m-%d %H:%M:%S}", seviye, hamle, yon])
        tekrar = seviye in ("tehlike", "firtina") and (self.son_ses is None or z - self.son_ses >= timedelta(minutes=1))
        if tekrar or (seviye == "bilinmiyor" and self.son_ses is None):
            self.son_ses = z
            self.ses()


def foto_sakla(klasor, jpeg, z, arsiv):
    yollar = [os.path.join(klasor, "son.jpg")]
    if arsiv:
        yollar.append(os.path.join(klasor, z.strftime("%Y-%m-%d"), z.strftime("%H%M%S.jpg")))
    for y in yollar:
        os.makedirs(os.path.dirname(y), exist_ok=True)
        with open(y, "wb") as f:
            f.write(jpeg)


def izle(hat_ac, a, tur=None, bekle=time.sleep, simdi=lambda: datetime.now().astimezone(), ses=otur):
    """Dakikada bir ölçer, arada birkaç saniyede bir pervaneye bakar. Yağmur görülünce sonraki ölçümden önce cam silinir."""
    klasor = os.path.join(KOK, a["klasor"])
    nobetci = Nobetci(klasor, simdi, ses if a["sesli_uyari"] else lambda: None)
    h, islak, sure, son_foto, son_hata = None, False, 10, None, None
    while tur is None or tur > 0:
        z = simdi()
        try:
            h = h or hat_ac()
            h.gozcu, h.gozcu_sn = nobetci, a["nobet_saniye"]
            h.durum()
            son_hata = None
            o = olc(h, a, z, islak, sure)
            s = degerlendir(o, a, z)
            if s["yagmur"] is not None:
                islak = s["yagmur"] != "yok"
                sure = 3 if s["yagmur"] == "kuvvetli" else 10
            print(yazi(s), flush=True)
            csv_ekle(os.path.join(klasor, z.strftime("GOZ_%Y-%m-%d.csv")), SUTUN, [s[k] for k in SUTUN])
            if o["foto"]:
                arsiv = son_foto is None or z - son_foto >= timedelta(minutes=a["foto_dakika"])
                son_foto = z if arsiv else son_foto
                foto_sakla(klasor, o["foto"][0]["jpeg"], z, arsiv)
            while (kalan := a["dakika"] * 60 - (simdi() - z).total_seconds()) > 0:
                bekle(min(kalan, a["nobet_saniye"]))
                h.durum()
        except (HatHatasi, OSError) as e:
            if str(e) != son_hata:             # aynı hatayı her denemede yazma
                print(f"{z:%Y-%m-%d %H:%M:%S}  HATA: {e}", flush=True)
            son_hata = str(e)
            nobetci.bildir("bilinmiyor")       # bağlantı yoksa tehlike de görülmez
            try:
                h and h.p.close()
            except OSError:
                pass
            h = None
            bekle(5)
        if tur is not None:
            tur -= 1


def silecek_ayarla(h):
    print("Kolu sökük ya da elinin altında tut, parmağını uzak tut. Bir sayı yaz (600-2400), servo oraya yavaşça gider.\n"
          "p: burası PARK (cam açıkta)   s: burası SON (camın öbür ucu)   d: dene   q: çık\n"
          "1500 orta konumdur. Uçlar arası yaklaşık 124° yani 1380 kadar olmalı. Kol bir yere dayanırsa hemen geri dön.")
    simdi, park, son = None, None, None
    while (g := input("> ").strip().lower()) != "q":
        try:
            if g.isdigit():
                h.iste(f"servo {g}")
                simdi = int(g)
            elif g in ("p", "s") and simdi:
                park, son = (simdi, son) if g == "p" else (park, simdi)
                if park and son:
                    h.iste(f"silecek_ayar {park} {son}")
                    print(f"Kaydedildi: park {park}, son {son}")
            elif g == "d":
                h.iste("sil")
            else:
                print("Sayı, p, s, d ya da q yaz.")
        except HatHatasi as e:
            print(e)


def main(arg):
    if not arg or arg[0] not in ("durum", "silecek", "foto", "ruzgar", "kuzey", "olc", "izle", "komut"):
        print(__doc__)
        return 1
    a = ayar_oku(os.path.join(KOK, "ayar.json"))
    ac = lambda: Hat(port_ac(a["port"], a["hiz"]))
    simdi = datetime.now().astimezone()
    try:
        if arg[0] == "izle":
            izle(ac, a)
        h = ac()
        if arg[0] == "durum":
            for k, v in h.sor("durum").items():
                print(f"{k:11} {v}")
        elif arg[0] == "komut":
            print(h.sor(" ".join(arg[1:]) or "durum"))
        elif arg[0] == "silecek":
            silecek_ayarla(h)
        elif arg[0] == "ruzgar":
            print("Ctrl+C ile durur.")
            while True:
                d = h.sor("durum")
                print(f"{datetime.now():%H:%M:%S}  son 3 sn {d['hamle']:>3} km/sa   1 dk ort. {d['ort']:>3}   5 dk en çok {d['en_hamle']:>3}   {SEVIYE[d['seviye']]}"
                      + f"   ok ucu {d['yon_anlik']}°" + (f" {YON[d['yon']]}" if d["yon"] else "")
                      + "".join(f"   {x}" for x in (d["ruzgar_hata"], YON_HATA.get(d["yon_hata"])) if x), flush=True)
                time.sleep(1)
        elif arg[0] == "kuzey":
            h.iste("kuzey " + (arg[1] if len(arg) > 1 else "0"))
            print("Kaydedildi. Şimdi okun ucunu elle doğuya çevir: 'python goz.py ruzgar' 90 dolayını göstermeli. 270 gösterirse ayarlar.h içinde YON_TERS değerini değiştir, yeniden yükle, bu ayarı yinele.")
        elif arg[0] == "foto":
            o = h.olc(bekle=0)
            if not o["foto"]:
                raise HatHatasi("Fotoğraf çekilemedi. Kamera kablosuna ve soketine bak.")
            ad = arg[1] if len(arg) > 1 else "foto.jpg"
            with open(ad, "wb") as f:
                f.write(o["foto"][0]["jpeg"])
            print("Kaydedildi:", os.path.abspath(ad))
        elif arg[0] == "olc":
            print(yazi(degerlendir(olc(h, a, simdi, "--sil" in arg), a, simdi)))
    except HatHatasi as e:
        print("HATA:", e)
        return 1
    except KeyboardInterrupt:
        print("\nDurduruldu.")
    return 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main(sys.argv[1:]))
