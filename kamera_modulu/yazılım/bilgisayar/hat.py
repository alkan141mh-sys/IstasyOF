"""Kartla konuşur: komut gönderir, fotoğrafları sağlamlığını denetleyerek alır."""
import binascii, json, random, time


class HatHatasi(Exception):
    pass


def crc16(v, c=0xFFFF):          # CRC-16/CCITT-FALSE, karttakiyle aynı
    return binascii.crc_hqx(v, c)


def port_bul():
    from serial.tools import list_ports
    p = [x.device for x in list_ports.comports()]
    if len(p) == 1:
        return p[0]
    raise HatHatasi("Seri port bulunamadı." if not p else f"Birden çok port var: {', '.join(p)}. ayar.json içindeki \"port\" satırına doğrusunu yaz.")


def port_ac(ad, hiz):
    import serial
    try:
        s = serial.Serial()
        s.port, s.baudrate, s.timeout, s.write_timeout = ad or port_bul(), hiz, 0.05, 2
        s.dtr = s.rts = False      # USB'den bağlıysa kartı yeniden başlatmasın
        s.open()
        return s
    except (OSError, ValueError) as e:
        raise HatHatasi(f"Port açılamadı: {e}")


class Hat:
    PARCA = 2048

    def __init__(self, port, sure=1.5, deneme=4):
        self.p, self.sure, self.deneme, self.tekrar = port, sure, deneme, 0
        self.gozcu, self.gozcu_sn, self._son = None, 5, 0      # gozcu: durumu alan işlev (tehlike uyarısı)

    def _satir(self, bitis):
        b = bytearray()
        while time.monotonic() < bitis:
            c = self.p.read(1)
            if not c:
                continue
            if c in b"#@":
                b = bytearray(c)
            elif c == b"\n":
                if b[:1] in (b"#", b"@"):
                    return bytes(b)
                b.clear()
            elif len(b) < 2000:
                b += c
        return None

    def _bayt(self, n, bitis):
        b = b""
        while len(b) < n and time.monotonic() < bitis:
            b += self.p.read(n - len(b))
        return b

    def _gonder(self, metin):
        self.p.reset_input_buffer()
        self.p.write(b"\n#%s*%04X\n" % (metin.encode("ascii"), crc16(metin.encode("ascii"))))

    def sor(self, metin):
        """Yanıtı sözlük olarak verir. Bozuk ya da eksik yanıtta yeniden sorar."""
        for i in range(self.deneme):
            self.tekrar += i > 0
            self._gonder(metin)
            bitis = time.monotonic() + self.sure
            while (s := self._satir(bitis)) is not None:
                if s[:1] == b"#" and s[-5:-4] == b"*" and s[-4:] == b"%04X" % crc16(s[1:-5]):
                    try:
                        return json.loads(s[1:-5])
                    except ValueError:
                        break
        raise HatHatasi(f"Kart yanıt vermiyor ({metin.split()[0]}). Kabloyu, adaptörü ve A-B uçlarını kontrol et.")

    def durum(self):
        d = self.sor("durum")
        self._son = time.monotonic()
        if self.gozcu:
            self.gozcu(d)
        return d

    def iste(self, metin):
        y = self.sor(metin)
        if "hata" in y:
            raise HatHatasi(f"{metin.split()[0]}: {y['hata']}")
        return y

    def _parca(self, no, konum, boy):
        for i in range(self.deneme):
            self.tekrar += i > 0
            self._gonder(f"parca {no} {konum} {boy}")
            bitis = time.monotonic() + self.sure + boy * 10 / getattr(self.p, "baudrate", 115200)
            while (s := self._satir(bitis)) is not None:
                a = s[1:].split()
                if s[:1] != b"@" or len(a) != 4:
                    if s[:1] == b"#":
                        break
                    continue
                try:
                    n_, k_, b_ = map(int, a[:3])
                    beklenen = int(a[3], 16)
                except ValueError:
                    continue
                if (n_, k_) != (no, konum) or not 0 < b_ <= boy:
                    continue
                v = self._bayt(b_, bitis)
                if len(v) == b_ and crc16(v, crc16(b"@%d %d %d " % (n_, k_, b_))) == beklenen:
                    return v
                break
        raise HatHatasi("Fotoğraf alınamadı: hat çok gürültülü ya da kablo gevşek.")

    def olc(self, sil=False, bekle=5):
        """Ölçümü başlatır, bitmesini bekler, fotoğrafları alır. Arada pervanenin durumuna da bakar."""
        no = random.randrange(1, 2**31)
        self.iste(f"olc no={no} sil={sil:d} bekle={bekle}")
        son = time.monotonic() + bekle + 45
        while True:
            time.sleep(0.3)
            d = self.durum()
            if d["istek"] != no:
                raise HatHatasi("Kart ölçüm sırasında yeniden başladı.")
            if d["is"] == "bos":
                break
            if time.monotonic() > son:
                raise HatHatasi("Ölçüm bitmedi.")
        l = self.iste("fotolar")
        fotolar = []
        for i, (tur, ms, boy, crc) in enumerate(l["foto"]):
            v = b""
            while len(v) < boy:
                v += self._parca(i, len(v), min(self.PARCA, boy - len(v)))
                if self.gozcu and time.monotonic() - self._son >= self.gozcu_sn:
                    self.durum()
            if crc16(v) != int(crc, 16):
                raise HatHatasi("Fotoğraf bozuk geldi.")
            fotolar.append({"tur": tur, "ms": ms, "jpeg": v})
        return {"durum": d, "sil": l["sil"], "foto": fotolar}
