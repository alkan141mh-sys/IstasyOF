"""Bütün testler. Kart gerekmez.   Kullanım: python calistir.py
Gerekenler: Pillow ve bir C++ derleyicisi (g++, clang++ ya da python -m pip install ziglang)"""
import importlib.util, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

sys.stdout.reconfigure(encoding="utf-8")
TEST = os.path.dirname(os.path.abspath(__file__))
KAYNAK = os.path.join(TEST, "..", "IstasyOF_Goz")


def derleyici():
    for ad in ("g++", "clang++"):
        if shutil.which(ad):
            return [ad]
    if importlib.util.find_spec("ziglang"):
        return [sys.executable, "-m", "ziglang", "c++"]
    sys.exit("C++ derleyicisi yok. En kolayı: python -m pip install ziglang")


def calistir(komut):
    c = subprocess.run(komut, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300)
    return c.returncode, c.stdout + c.stderr


def derle(ad):
    exe = os.path.join(klasor, ad + ".exe")
    k, m = calistir(cxx + ["-std=gnu++17", "-O1", "-Wall", "-pthread", "-I", os.path.join(TEST, "sahte"), "-I", TEST, "-I", KAYNAK,
                           os.path.join(TEST, ad + ".cpp"), *[os.path.join(KAYNAK, f) for f in os.listdir(KAYNAK) if f.endswith(".cpp")], "-o", exe])
    return k, f"{ad}: DERLENMEDİ\n{m}" if k else m, exe


cxx = derleyici()
with tempfile.TemporaryDirectory() as klasor, ThreadPoolExecutor() as havuz:
    goz = [sys.executable, os.path.join(TEST, "test_goz.py")]
    isler = [havuz.submit(calistir, goz)]
    a, b = havuz.map(derle, ("test_kart", "sanal_kart"))
    if not a[0]:
        isler.append(havuz.submit(calistir, [a[2]]))
    if not b[0]:
        isler.append(havuz.submit(calistir, goz + [b[2]]))
    sonuc = [(a[0], a[1]), (b[0], b[1])] + [i.result() for i in isler]
for _, m in sonuc:
    print(m, end="")
tamam = not any(k for k, _ in sonuc)
print("TÜMÜ GEÇTİ" if tamam else "HATA VAR")
sys.exit(not tamam)
