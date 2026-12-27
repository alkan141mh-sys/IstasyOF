"""Testleri bilgisayarda derler ve çalıştırır. Kart gerekmez.
Kullanım: python calistir.py [kaynak klasörü]
Derleyici: g++, clang++ ya da "pip install ziglang" (C++17)."""
import importlib.util, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

sys.stdout.reconfigure(encoding="utf-8")
TEST = os.path.dirname(os.path.abspath(__file__))
KAYNAK = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(TEST, "..", "IstasyOF_Mini"))
ORTAK = ["istasyon.cpp", "ruzgar.cpp", "hesap.cpp", "bme280.cpp"]
TESTLER = {"test_hesap": ORTAK, "test_program": ORTAK + ["sayfalar.cpp", "cizim.cpp", "demo.cpp", "sensor.cpp", "saat.cpp"]}


def derleyici():
    for ad in ("g++", "clang++"):
        if shutil.which(ad):
            return [ad]
    if importlib.util.find_spec("ziglang"):
        return [sys.executable, "-m", "ziglang", "c++"]
    sys.exit('C++ derleyicisi yok. En kolayı: python -m pip install ziglang')


def calistir(ad, cxx, klasor):
    exe = os.path.join(klasor, ad + ".exe")
    komut = cxx + ["-std=gnu++17", "-O1", "-Wall", "-Wno-unused-function", "-I", os.path.join(TEST, "sahte"), "-I", TEST,
                   "-I", KAYNAK, os.path.join(TEST, ad + ".cpp"), *[os.path.join(KAYNAK, k) for k in TESTLER[ad]], "-o", exe]
    d = subprocess.run(komut, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if d.returncode:
        return False, f"{ad}: DERLENMEDİ\n{d.stderr}"
    c = subprocess.run([exe], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=120)
    return c.returncode == 0, d.stderr + c.stdout + ("" if c.returncode in (0, 1) else f"{ad}: çöktü ({c.returncode})\n")


cxx = derleyici()
with tempfile.TemporaryDirectory() as klasor, ThreadPoolExecutor() as havuz:
    sonuc = list(havuz.map(lambda ad: calistir(ad, cxx, klasor), TESTLER))
for _, metin in sonuc:
    print(metin, end="")
tamam = all(s for s, _ in sonuc)
print("TÜMÜ GEÇTİ" if tamam else "HATA VAR")
sys.exit(not tamam)
