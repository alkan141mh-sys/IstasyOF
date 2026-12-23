"""Test görüntüsü üretir: balıkgözü mercekten gökyüzü, bulut ve cam üstünde damla."""
import io, math, random
from PIL import Image, ImageFilter


def goruntu(f=0.4475, bulut=0.0, damla=0, tohum=1, gok=(70, 120, 200), isik=1.0, gurultu=3, w=400, h=300, kaydir=0):
    s = random.Random(tohum)
    b = random.Random(1)                   # bulutlar iki fotoğrafta aynı, yalnız kayar
    lekeler = [(b.uniform(-1.2, 1.2), b.uniform(-1.2, 1.2), b.uniform(0.15, 0.4)) for _ in range(40)][:int(40 * bulut)]
    im = Image.new("RGB", (w, h))
    p = im.load()
    for j in range(h):
        for i in range(w):
            x, y = (i + 0.5 - w / 2) / (f * w), (j + 0.5 - h / 2) / (f * w)      # radyan
            c = (175, 180, 188) if bulut >= 1 or any(math.hypot(x - lx - kaydir, y - ly) < lr for lx, ly, lr in lekeler) else gok
            p[i, j] = tuple(max(0, min(255, int(q * isik + s.gauss(0, gurultu)))) for q in c)
    for _ in range(damla):                # cam üstündeki damla: bulanık, kenarı koyu ortası açık leke
        r, a, k = s.uniform(20, 0.85 * h / 2), s.uniform(0, 2 * math.pi), s.uniform(5, 9)
        cx, cy = w / 2 + r * math.cos(a), h / 2 + r * math.sin(a)
        for j in range(max(0, int(cy - k)), min(h, int(cy + k) + 1)):
            for i in range(max(0, int(cx - k)), min(w, int(cx + k) + 1)):
                q = math.hypot(i - cx, j - cy) / k
                if q < 1:
                    m = 1.3 if q < 0.55 else 0.7
                    p[i, j] = tuple(min(255, int(c * m)) for c in p[i, j])
    return im.filter(ImageFilter.GaussianBlur(0.8))


def jpeg(im):
    b = io.BytesIO()
    im.resize((800, 600), Image.BILINEAR).save(b, "JPEG", quality=88)
    return b.getvalue()
