"""Fotoğraftan bulut ve yağmur çıkarır. Yalnız Pillow ister. Rüzgârı kart ölçer (pervane).

Eşikler TAHMİNDİR: gerçek fotoğrafla ayarlanmalıdır.
"""
import io, math
from datetime import timezone
from PIL import Image, ImageDraw, ImageFilter

EN = 400                                   # çalışma genişliği, piksel


def mercek(derece):
    """Balıkgözü mercekte görüntü genişliğinin radyan başına payı. derece: köşeden köşeye görüş (4:3)"""
    return 0.625 / math.radians(derece / 2)


class Kare:
    def __init__(self, kaynak):
        im = kaynak if isinstance(kaynak, Image.Image) else Image.open(io.BytesIO(kaynak) if isinstance(kaynak, bytes) else kaynak)
        im = im.convert("RGB")
        self.im = im.resize((EN, round(EN * im.height / im.width)), Image.BOX)
        self.w, self.h = self.im.size
        self.r, self.g, self.b = (c.tobytes() for c in self.im.split())


def koni(kare, f, derece):
    """Eksenden 'derece' kadar açılan daire 255, dışı 0"""
    m, r = Image.new("L", (kare.w, kare.h), 0), f * kare.w * math.radians(derece)
    ImageDraw.Draw(m).ellipse((kare.w / 2 - r, kare.h / 2 - r, kare.w / 2 + r, kare.h / 2 + r), fill=255)
    return m


def bulut(kare, f, esik=0.75):
    """Gökyüzünün bulutlu yüzdesi. Mavi gökte kırmızı/mavi oranı düşük, bulutta 1'e yakındır."""
    m = koni(kare, f, 50).tobytes()
    gok = kapali = 0
    for i in range(0, len(m), 3):
        if m[i] and kare.b[i] > 25 and min(kare.r[i], kare.g[i], kare.b[i]) < 250:   # güneşin kendisi sayılmaz
            gok += 1
            kapali += kare.r[i] / kare.b[i] > esik
    if gok < 300:
        return None
    y = 100 * kapali / gok
    return {"yuzde": round(y), "sinif": "açık" if y < 20 else "parçalı" if y < 70 else "kapalı"}


def damlalar(once, sonra, sure_sn, f, esik=0.06, en_az=3):
    """İki fotoğraf arasında cama düşen yeni damlaları sayar.
    Eski damla yerinde durur, bulut ise kayar. Bu yüzden her nokta hem önceki fotoğrafın aynı yeriyle
    hem de bulut kayması kadar ötesiyle karşılaştırılır; ikisine de benzemeyen yer yeni damladır."""
    G, Y, B, ARA = 200, 150, 25, 12

    def yerel(k):
        g = k.im.convert("L").resize((G, Y), Image.BOX)
        ort = sum(g.tobytes()) / (G * Y) + 5
        return [(a - b) / ort for a, b in zip(g.tobytes(), g.filter(ImageFilter.GaussianBlur(9)).tobytes())]
    maske = koni(once, f, 58).resize((G, Y), Image.BOX).tobytes()
    o, s, kalan = yerel(once), yerel(sonra), set()
    for by in range(0, Y, B):
        for bx in range(0, G, B):
            ic = [(x, y) for y in range(by, by + B) for x in range(bx, bx + B) if maske[y * G + x] > 250]
            aday = [(x, y) for x, y in ic if abs(s[y * G + x] - o[y * G + x]) > esik]
            if len(aday) < 4:
                continue
            # Bu bölgede bulut ne kadar kaymış? Çevresiyle birlikte bakılır, damla sonucu bozmasın.
            cev = [(x, y) for y in range(max(0, by - 12), min(Y, by + B + 12), 3) for x in range(max(0, bx - 12), min(G, bx + B + 12), 3) if maske[y * G + x] > 250]

            def fark(k):
                t = n = 0
                for x, y in cev:
                    x2, y2 = x - k[0], y - k[1]
                    if 0 <= x2 < G and 0 <= y2 < Y and maske[y2 * G + x2] > 250:
                        t += min(0.3, abs(s[y * G + x] - o[y2 * G + x2]))
                        n += 1
                return t / n if n > len(cev) * 0.4 else 9
            k = min(((a, b) for a in range(-ARA, ARA + 1, 2) for b in range(-ARA, ARA + 1, 2)), key=fark)
            k = min(((k[0] + a, k[1] + b) for a in (-1, 0, 1) for b in (-1, 0, 1)), key=fark)
            for x, y in aday:
                v, en = s[y * G + x], 9
                for a in (-1, 0, 1):
                    for b in (-1, 0, 1):
                        x2, y2 = x - k[0] + a, y - k[1] + b
                        if 0 <= x2 < G and 0 <= y2 < Y:
                            en = min(en, abs(v - o[y2 * G + x2]))
                if en > esik:
                    kalan.add(y * G + x)
    alan, sayi, topl = sum(m > 250 for m in maske), 0, len(kalan)
    while kalan:
        yigin, xs, ys = [kalan.pop()], [], []
        while yigin:
            i = yigin.pop()
            xs.append(i % G)
            ys.append(i // G)
            for j in (i - 1, i + 1, i - G, i + G, i - G - 1, i - G + 1, i + G - 1, i + G + 1):
                if j in kalan:
                    kalan.remove(j)
                    yigin.append(j)
        en, boy, n = max(xs) - min(xs) + 1, max(ys) - min(ys) + 1, len(xs)
        if min(xs) == 0 or min(ys) == 0 or max(xs) == G - 1 or max(ys) == Y - 1:
            continue                       # görüntüye kenardan giren bulut
        if max(en, boy) > 24:              # birleşmiş damlalar
            sayi += n // 60
        elif n >= 10 and max(en, boy) < 1.9 * min(en, boy):      # damla yuvarlağa yakındır, bulut kenarı uzun
            sayi += 1
    oran, kap = sayi / max(sure_sn, 0.5), topl / max(alan, 1)
    sinif = "kuvvetli" if sayi >= en_az and (oran >= 2.5 or kap > 0.15) else "hafif" if sayi >= en_az else "yok"
    return {"sinif": sinif, "damla": sayi, "saniyede": round(oran, 1), "kapli": round(100 * kap, 1)}


def gunes_yuksekligi(zaman, enlem, boylam):
    """Güneşin ufuktan yüksekliği (derece), yaklaşık ±0,5°"""
    u = zaman.astimezone(timezone.utc)
    n = u.timestamp() / 86400 - 10957.5                       # J2000'den beri gün
    g = math.radians((357.529 + 0.98560028 * n) % 360)
    l = math.radians((280.459 + 0.98564736 * n + 1.915 * math.sin(g) + 0.020 * math.sin(2 * g)) % 360)
    e = math.radians(23.439)
    ra, dek = math.atan2(math.cos(e) * math.sin(l), math.cos(l)), math.asin(math.sin(e) * math.sin(l))
    ha = math.radians((280.46062 + 360.98564737 * n + boylam) % 360) - ra
    f = math.radians(enlem)
    return math.degrees(math.asin(math.sin(f) * math.sin(dek) + math.cos(f) * math.cos(dek) * math.cos(ha)))
