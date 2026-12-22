# İstasyOF hava istasyonu yazılımı

ESP32 dört RS485 sensörünü okur, sonucu ekranda gösterir, SD karta kaydeder ve USB'den bilgisayara verir. Ek kütüphane kurmak gerekmez. Wi-Fi ve Bluetooth hiç açılmaz.

## Nasıl çalışır?

| İş | Ne yapar? |
|---|---|
| Okuma | Rüzgârı saniyede bir, diğerlerini 5 saniyede bir okur. Bozuk ya da mantıksız değeri atar. |
| Hesap | Rüzgârın 10 dakikalık ortalaması, hamlesi (3 saniyelik en yüksek değer) ve ortalama yönü; çiy noktası; deniz seviyesi basıncı ve 3 saatlik eğilimi; saatlik ve günlük yağış |
| Ekran | Beş sayfa: Özet, Rüzgâr, Yağmur, Son 24 saat, Durum. Saat hem yerel hem UTC görünür. |
| Düğme | Kısa basınca sayfa değişir. 1,5 saniye basınca fırtına sonrası uyarı kapanır. |
| SD kart | Her gün için ayrı CSV dosyası, dakikada bir satır. Kart yoksa son 60 satır bellekte bekler. |
| USB | 10 saniyede bir JSON satırı (115200 hız) ve aşağıdaki komutlar |

Rüzgâr sayfasındaki ok, rüzgârın **gittiği** yönü gösterir. Yanındaki yazı (KB 318° gibi) **geldiği** yöndür.

**Uyarılar:** kuvvetli rüzgâr, fırtına sonrası "çanağın yönünü kontrol et", şiddetli yağmur, buzlanma, hızlı basınç düşüşü, yanıt vermeyen sensör, SD kart yok, saat ayarsız. Sınırları `ayarlar.h` içindedir. Rüzgâr sınırını (62 km/sa) çanağın veri sayfasına göre değiştir.

**Arıza olursa:** Bir sensör susarsa diğerleri çalışmaya devam eder, eksik değerin yerinde "–" görünür. Elektrik kesilirse günün yağışı ve en yüksek değerleri geri gelir; son 2-10 dakika kaybolabilir. Fırtına sonrası uyarı, onaylanana kadar kesintiden sonra da kalır. Kesinti gece yarısını aştıysa arada sayılan yağış bugüne yazılır. Program takılırsa kendini yeniden başlatması için bekçi zamanlayıcısı vardır.

## Karta yükleme

1. Arduino IDE 2'yi kur. *Kart yöneticisi*nde `esp32` (Espressif Systems) paketini kur. Yazılım 3.0.7 sürümüyle derlendi.
2. `IstasyOF` klasöründeki `IstasyOF.ino` dosyasını aç.
3. Kart olarak **ESP32 Dev Module** seç, USB'yi tak, portu seç, **Yükle**'ye bas.
4. *Seri port ekranı*nı aç, hızı **115200**, satır sonunu **Yeni satır** yap. `yardim` yaz.

`IstasyOF_tek_dosya.bin`, aynı programın derlenmiş hâlidir. Bir ESP32 yükleme aracıyla `0x0` adresine yazılabilir. **Dikkat:** Bu yöntem karttaki kayıtlı ayarları (kuzey, rakım, günün değerleri) siler; Arduino IDE ile yüklemek silmez.

## Sensörsüz deneme

Yalnız ESP32 ve ekran varken `demo ac` yaz. Uydurma değerlerle 6 dakikada bir fırtına geçer. Ekranda DEMO yazar, SD karta kayıt yapılmaz. Gerçek ölçümler arkada sürer, demo kapanınca geri gelir. Kapatmak için `demo kapat`.

## İlk kurulum

1. **Sensörleri tanıt.** Adresler: rüzgâr hızı 1, rüzgâr yönü 2, yağmur 3, sıcaklık-nem-basınç 4. Dördünün hızı da aynı olsun. `ayarlar.h` içindeki tabloyu her sensörün kılavuzuyla karşılaştır ve düzelt.
   - Rüzgâr hızı ve yönü satırları Renke RS-FSJT-N01 ve RS-FXJT-N01 belgelerine göredir.
   - Yağmur, sıcaklık, nem ve basınç satırları tahmindir, büyük ihtimalle değişecek.
2. **Hattı dene.** `tara` hangi adreslerin yanıt verdiğini yazar. `oku 1 3 0 2` bir sensörün ham değerini gösterir.
3. **Saati ayarla.** `saat 2026-12-22 14:30:00` (Türkiye saati)
4. **Kuzeyi gir.** Yön sensörünün kuzey işareti hangi yöne bakıyorsa o açıyı yaz: `kuzey 12`. Pusula manyetik kuzeyi gösterir; gerçek kuzey için bölgenin manyetik sapmasını ekle.
5. **Rakımı gir.** `rakim 35`. Girilmezse basınç, deniz seviyesine çevrilmeden gösterilir.

## Komutlar

| Komut | İş |
|---|---|
| `durum` | Her şeyin özeti |
| `saat YYYY-AA-GG SS:DD:SS` | Saati ayarlar |
| `kuzey 12`, `rakim 35` | Yön ve basınç düzeltmesi, kalıcıdır |
| `tara` | 1-20 arası sensör adreslerini arar |
| `oku adres işlev register adet` | Ham değer okur, register `0x01F4` gibi de yazılabilir |
| `yayin ac`, `yayin kapat` | JSON satırlarını açar, kapatır |
| `demo ac`, `demo kapat` | Sensörsüz gösterim |
| `onayla` | Fırtına sonrası uyarıyı kapatır |
| `yagmur sifirla` | Bugünün yağışını sıfırlar |
| `sayfa` | Sonraki ekran sayfası |

## Sorun olursa

| Belirti | Bak |
|---|---|
| Hiçbir sensör yanıt vermiyor | 12 V geliyor mu, A ile B ters mi, `RS485_HIZ` doğru mu |
| Tek sensör yanıt vermiyor | Adresi, `ayarlar.h` satırındaki register ve işlev |
| Değer 10 kat yanlış | O satırdaki `carpan` |
| Ekran baş aşağı | `EKRAN_TERS` değerini 1 yap |
| Ekran bembeyaz ya da görüntü bozuk | Kablolar; sonra `EKRAN_SPI_HZ` değerini 10000000 yap |
| Saat her açılışta kayboluyor | DS3231 pili ve kabloları |

## Testler

`test` klasöründeki testler bilgisayarda çalışır, kart gerekmez. Python ve bir C++ derleyicisi ister (g++, clang++ ya da `python -m pip install ziglang`):

```
python test/calistir.py
```

`test_hesap` hesapları, `test_program` ise `IstasyOF.ino` dosyasını sahte donanımla dener. Kodu değiştirince çalıştır.

## Ne denendi, ne denenmedi?

- **22.12.2026 düzeltmeleri:** Bilgisayardaki testlerden geçti. ESP32 için (3.0.7) uyarısız derlendi, `IstasyOF_tek_dosya.bin` yenilendi. Yeni dosya sanal ya da gerçek kartta henüz çalıştırılmadı. Aşağıdaki sonuçlar düzeltmelerden önceki sürüme aittir.

- **Denendi:** Program ESP32 için uyarısız derlendi. Derlenmiş dosya sanal ESP32'de, sanal sensörlerle çalıştı: normal okuma, susan sensör, bozuk veri, yeniden açılış ve 8 dakikalık rastgele arıza denemesi. Hesaplar 606 kontrolden geçti. Ekran, saat ve SD kart sürücüleri bilgisayarda taklit parçalarla denendi.
- **Denenmedi:** Gerçek ESP32, gerçek ekran, gerçek SD kart, gerçek saat modülü ve gerçek sensörler. Ekranın yenilenme hızı ve düğmenin hissi de ancak gerçek kartta görülür.

Yazı tipi: Barlow Semi Condensed, SIL Open Font License 1.1 (`YAZI_TIPI_LISANSI.txt`).
