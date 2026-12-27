# İstasyOF Mini yazılımı

ESP32, dışarıdaki BME280 sensörünü okur, rüzgâr pervanesinin turlarını sayar, sonucu ekranda gösterir, SD karta kaydeder ve USB'den bilgisayara verir. Ek kütüphane kurmak gerekmez. Wi-Fi ve Bluetooth hiç açılmaz.

## Ne ölçer?

Sıcaklık, bağıl nem, basınç ve **yaklaşık** rüzgâr hızı. Bunlardan çiy noktasını, deniz seviyesi basıncını ve üç saatlik basınç değişimini hesaplar. **Rüzgâr yönü ve yağmur yoktur.** Rüzgâr hızı seçenektir: pervane takmadıysan `pervane yok` yaz.

| İş | Ne yapar? |
|---|---|
| Okuma | 5 saniyede bir. Bozuk ya da aralık dışı değeri atar. |
| Ekran | Dört sayfa: Özet, Rüzgâr, Son 24 saat, Durum. Saat hem yerel hem UTC görünür. |
| Düğme | Basınca sayfa değişir. 2 dakika basılmazsa Özet'e döner. |
| SD kart | Her gün için ayrı CSV dosyası, dakikada bir satır. Kart yoksa son 60 satır bellekte bekler. |
| USB | 10 saniyede bir JSON satırı (115200 hız) ve aşağıdaki komutlar |
| Rüzgâr | Pervaneyi sürekli sayar. Son 3 saniye, 1 dakikalık ortalama, son 5 dakikanın ve günün en büyük hamlesi. |

**Uyarılar:** rüzgâr (aşağıda), buzlanma olasılığı (1 °C ve altı, nem %85 ve üzeri), hızlı basınç düşüşü (3 saatte 3 hPa), sensör yanıt vermiyor, takılan sensör BMP280, SD kart yok, saat ayarsız. Sınırlar `ayarlar.h` içindedir.

## Rüzgâr uyarısı

| Hamle (km/sa, yaklaşık) | Ekranın altında |
|---|---|
| 39 altı | Uyarı yok |
| 39-61 | Sarı: Kuvvetli rüzgâr |
| 62-88 | Kırmızı: Tehlikeli rüzgâr |
| 89 ve üstü | Kırmızı: Fırtına |

- Hamle, 3 saniyelik ortalamadır. Uyarı birkaç saniyede gelir, hamle geçtikten sonra 5 dakika daha kalkmaz.
- **Ses yoktur.** Uyarı ekranda, USB satırında ve `olaylar.csv` dosyasında görünür. Çanak antenin tek koruması olarak kullanma.
- Hız gerçek rüzgârdan yaklaşık %20 sapabilir. Düzeltmek için sabit bir hızda `KEPCE_K` değerini **gerçek hız / okunan hız** ile çarp.
- "Pervane sinyali bozuk": saçma sıklıkta darbe geliyor. Rüzgâr yerine "–" yazar, sinyal düzelince yaklaşık 1 dakikada döner.
- "24 saattir dönmedi": buz, kir ya da kopuk kablo olabilir. **Kopuk kablo ilk 24 saat 0 km/sa gibi görünür.**

**Pervane yoksa** `pervane yok` yaz. Rüzgâr değerleri, Rüzgâr sayfası ve bütün rüzgâr uyarıları kalkar, CSV'de rüzgâr sütunları boş kalır. Ayar elektrik kesilince silinmez. Pervaneyi sonradan takınca **`pervane var` yazmayı unutma**, yoksa rüzgâr uyarısı gelmez. Yazılım ilk yüklendiğinde pervane var sayılır.

**Arıza olursa:** Sensör susarsa yaklaşık 20 saniye sonra değerlerin yerinde "–" görünür. Kablo yeniden takılınca kendiliğinden döner. Elektrik kesilirse günün en düşük ve en yüksek değerleri ile hamlesi geri gelir, son 10 dakika kaybolabilir. 24 saatlik grafik silinir, SD karttaki kayıt kalır.

## Bağlantılar

| ESP32 | Nereye? |
|---|---|
| GPIO 16, GPIO 17 | BME280 SDA, SCL. Her birinde konsol tarafında 100 Ω seri direnç ve 3V3'e 4,7 kΩ direnç |
| GPIO 33 | Pervanenin A3144 çıkışı. Ayrıca **3V3'e** 4,7 kΩ direnç |
| 5V (VIN) | Yalnız A3144'ün beslemesi |
| GPIO 21, GPIO 22 | DS3231 SDA, SCL |
| GPIO 18, GPIO 23 | Ekran ve SD kart SCK, MOSI |
| GPIO 19 | SD kart MISO. Ekranın MISO ucunu bağlama. |
| GPIO 5, 27, 26 | Ekran CS, DC, RST |
| GPIO 25 | SD kart CS |
| GPIO 32 | Düğme, diğer ucu GND |
| 3V3, GND | A3144'ün beslemesi dışında bütün modüller ve ekranın LED ucu. Arasına 100 µF, ESP32 ve SD modülünün yanına birer 100 nF kondansatör |

**A3144'ün direncini 5 V'a bağlama:** ESP32'nin pini zarar görebilir.

**Yıldırım:** Pervanenin kablosunda koruma yoktur. Fırtına yaklaşmadan sensör kablolarını, adaptörü ve bilgisayara giden USB'yi çek. Fırtına başladıysa kablolara dokunma.

**BME280'e 5 V verme.** Sensörün üst sınırı 3,6 V'tur. Kartında CSB ve SDO uçları varsa CSB'yi 3V3'e, SDO'yu GND'ye bağla.

## Karta yükleme

1. Arduino IDE 2'yi kur. *Kart yöneticisi*nde `esp32` (Espressif Systems) paketini kur. Yazılım 3.0.7 sürümüyle derlendi.
2. `IstasyOF_Mini` klasöründeki `IstasyOF_Mini.ino` dosyasını aç.
3. Kart olarak **ESP32 Dev Module** seç, USB'yi tak, portu seç, **Yükle**'ye bas.
4. *Seri port ekranı*nı aç, hızı **115200**, satır sonunu **Yeni satır** yap. `yardim` yaz.

`IstasyOF_Mini_tek_dosya.bin` aynı programın derlenmiş hâlidir (rüzgâr dahil). Bir ESP32 yükleme aracıyla `0x0` adresine yazılabilir. **Dikkat:** Bu yöntem karttaki kayıtlı ayarları siler.

## İlk kurulum

1. `durum` yaz. Sensör satırında `BME280` görmelisin. `BMP280` yazıyorsa yanlış sensör gelmiştir: dıştan aynı görünür ama nem ölçmez.
2. `saat 2026-12-23 14:30:00` ile saati ayarla (Türkiye saati).
3. `rakim 35` ile sensörün denizden yüksekliğini gir. Girilmezse basınç deniz seviyesine çevrilmez.
4. Pervane takmadıysan `pervane yok` yaz ve bu adımı geç. Taktıysan `pervane` yaz, pervaneyi elinle bir tur çevir, yeniden yaz: darbe sayısı 2 artmalı. Artmıyorsa mıknatısın kutbu ya da algılayıcının yönü terstir (yazılı yüzü yukarı bakmalı).
5. Güvendiğin bir termometreyle karşılaştır. Fark varsa `ayarlar.h` içindeki `DUZELT_` satırlarına yaz.

## Komutlar

| Komut | İş |
|---|---|
| `durum` | Her şeyin özeti |
| `saat YYYY-AA-GG SS:DD:SS` | Saati ayarlar |
| `rakim 35` | Basınç düzeltmesi, kalıcıdır |
| `tara` | Sensör kablosundaki I2C adreslerini arar |
| `pervane` | Sayılan darbe ve son 3 saniyenin hızı |
| `pervane yok`, `pervane var` | Rüzgâr ölçümünü kapatır, açar; kalıcıdır |
| `yayin ac`, `yayin kapat` | JSON satırlarını açar, kapatır |
| `demo ac`, `demo kapat` | Sensörsüz gösterim. Kayda geçmez. |
| `sayfa` | Sonraki ekran sayfası |

## Sorun olursa

| Belirti | Bak |
|---|---|
| Sensör yanıt vermiyor | `tara` yaz. `0x76` ya da `0x77` çıkmıyorsa 3,3 V, GND, SDA ve SCL kabloları |
| Pervane dönüyor ama rüzgâr 0 | `PIN_PERVANE` kablosu, A3144'ün 5 V beslemesi, mıknatısların kutbu |
| Rüzgâr hiç görünmüyor | Durum sayfasında "Pervane: takılı değil" yazıyorsa `pervane var` yaz |
| Hatalı okuma sayısı artıyor | Kablo boyu ve ekranı; sonra `SENSOR_I2C_HZ` değerini 20000 yap |
| Nem günlerce %100 | Sensörün üstünde su damlası olabilir. Siperi aç, kurumasını bekle. |
| Sıcaklık öğlen fazla yüksek | Siper güneşte ya da duvara yakın. Gölgeye, duvardan uzağa al. |
| Ekran baş aşağı | `EKRAN_TERS` değerini 1 yap |
| Ekran bembeyaz | Kablolar; sonra `EKRAN_SPI_HZ` değerini 10000000 yap |
| Saat her açılışta kayboluyor | DS3231 pili ve kabloları |

## Testler

Bilgisayarda çalışır, kart gerekmez. Python ve bir C++ derleyicisi ister (g++, clang++ ya da `python -m pip install ziglang`):

```
python test/calistir.py
```

`test_hesap` sensör formüllerini Bosch'un yayımladığı örnekle ve tamsayı formülleriyle karşılaştırır. `test_program` programın kendisini sahte kart, sahte saat, sahte BME280 ve sahte pervane darbeleriyle dener.

## Ne denendi, ne denenmedi?

- **Denendi (26.12.2026):** Bilgisayardaki iki test geçti: 23.293 hesap ve 81 program kontrolü. Ekran görüntüleri gerçek çizim kodundan alındı.
- **ESP32 derlemesi (26.12.2026):** ESP32 için (3.0.7) uyarısız derlendi, `IstasyOF_Mini_tek_dosya.bin` yenilendi. Yeni dosya sanal ya da gerçek kartta henüz çalıştırılmadı.
- **Denenmedi:** Gerçek ya da sanal ESP32, gerçek BME280, gerçek pervane ve rüzgâr, ekran, SD kart ve saat modülü. 1,5 metrelik kabloda I2C'nin hatasız çalıştığı da ancak gerçek kabloyla görülür.

Yazı tipi: Barlow Semi Condensed, SIL Open Font License 1.1 (`YAZI_TIPI_LISANSI.txt`).
