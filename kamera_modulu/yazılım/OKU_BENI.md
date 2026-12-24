# İstasyOF Göz yazılımı

İki parçadan oluşur:

- **Kart (`IstasyOF_Goz/`)**: ESP32-S3 üzerinde çalışır. Pervanenin dönüşünü sürekli sayar, ok şeklindeki göstergeden rüzgârın yönünü okur, ısıtıcıyı kendi yönetir, istenince camı siler ve fotoğraf çeker. Wi-Fi ve Bluetooth hiç açılmaz.
- **Bilgisayar (`bilgisayar/`)**: Kabloyla kartı izler, tehlikeli rüzgârda uyarır; fotoğraflardan bulutu ve yağmuru çıkarır, dosyaya yazar.

35.000 TL'lik sürümün ve Mini'nin yazılımından bağımsızdır.

> **Durum:** Yalnız bilgisayarda, üretilmiş görüntüler ve sanal kartla denendi. Gerçek pervane, yön göstergesi, kamera, servo, ısıtıcı ve gökyüzü ile denenmedi. Rüzgâr seviyeleri hesaba dayanır; bulut ve yağmur eşikleri tahmindir.

## Rüzgâr uyarısı

Kepçeli pervanenin altındaki mıknatıslar, pervane kolunun içindeki algılayıcının üstünden geçer. Kart turları gece gündüz sayar ve son 3 saniyenin hızını bulur.

| Seviye | Hamle (km/sa, yaklaşık) | Bilgisayar ne yapar? |
|---|---|---|
| SAKİN | 39 altı | Yalnız kaydeder |
| DİKKAT | 39-61 | Ekrana ve `UYARILAR.csv` dosyasına yazar |
| TEHLİKE | 62-88 | Ayrıca dakikada bir ses verir |
| FIRTINA | 89 ve üstü | Ayrıca dakikada bir ses verir |
| BİLİNMİYOR | - | Kart yanıt vermiyor ya da algılayıcı saçmalıyor: bir kez ses verir |

- Seviye birkaç saniyede yükselir, hamle geçtikten sonra 5 dakika daha düşmez.
- Uyarı ancak bilgisayar açıkken ve `izle` çalışırken gelir.
- 24 saat hiç dönmezse "dönmedi" notu çıkar: buz, kir ya da kopuk kablo olabilir. Ağırlaşmış ama hâlâ dönen pervaneyi program anlayamaz.
- **Çanak antenin tek koruması olarak kullanma.**

## Rüzgârın yönü

Okun ucu rüzgârın geldiği yöne döner. Milindeki mıknatısın açısını AS5600 algılayıcısı okur, kart yaklaşık yarım dakikanın ortalamasını alıp 8 yönden birini yazar: "kuzeybatıdan" gibi.

- 1 dakikalık ortalama rüzgâr yaklaşık 16 km/sa altındaysa yön boş kalır: hafif rüzgârda ok dönmeyebilir, son baktığı yerde durur. Bu sınır hesaptır; ok daha erken dönüyorsa `ayarlar.h` içindeki `YON_EN_AZ_RUZGAR` değerini düşür.
- Rüzgâr sürekli dönüyorsa "yönü değişken" yazar.
- Kuzey ayarı yapılmadan yön yazılmaz.
- Yön uyarı seviyesini değiştirmez, yalnız yanına yazılır. Gösterge bozulsa da pervane uyarısı çalışır.

## Fotoğraflı ölçüm

1. Son ölçümde yağmur varsa cam silinir (yaklaşık 2 saniye).
2. Hemen ardından bulut için bir fotoğraf çekilir.
3. 10 saniye sonra bir fotoğraf daha çekilir (kuvvetli yağmurda 3 saniye). Arada düşen damlalar sayılır.
4. İki fotoğraf kablodan bilgisayara geçer ve sonuç yazılır.

`izle` bunu gündüz dakikada bir yapar, pervaneye ise 5 saniyede bir bakar. Kuru cam silinmez. Camın yalnız kirlendiğini program anlamaz, gerekirse `python goz.py komut "sil"` yaz.

## Karta yükleme

1. Arduino IDE 2'yi ve `esp32` (Espressif Systems) paketini kur. Yazılım 3.0.7 sürümüyle derlendi.
2. `IstasyOF_Goz/IstasyOF_Goz.ino` dosyasını aç. Kart: **ESP32S3 Dev Module**, PSRAM: **OPI PSRAM**, Flash Size: **16MB**, Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)**.
3. `ayarlar.h` içindeki kamera pinlerini kendi kartının belgesiyle karşılaştır, sonra yükle.

`IstasyOF_Goz_tek_dosya.bin` aynı programın derlenmiş hâlidir, yalnız N16R8 kart içindir, `0x0` adresine yazılır. Karttaki silecek ve kuzey ayarını siler.

## İlk kurulum

Python kurulu bilgisayarda:

```
python -m pip install pyserial pillow
```

`bilgisayar/ayar.json` içindeki `"port"` satırına USB-RS485 çeviricinin portunu yaz (örnek: `"COM5"`). Sonra `bilgisayar` klasöründe sırayla:

1. `python goz.py durum`: `kamera True` ve makul bir cam sıcaklığı görmelisin.
2. `python goz.py silecek`: sileceğin park ve son konumunu öğretir. **Önce kol takılı değilken yap.** Bu yapılmadan silecek hiç çalışmaz.
3. `python goz.py foto`: `foto.jpg` dosyasına bak. Gökyüzü net görünmeli.
4. `python goz.py ruzgar`: pervaneyi elinle yavaşça çevir, sayı değişmeli. Değişmiyorsa mıknatısın kutbu ya da algılayıcının yönü ters olabilir (yazılı yüzü yukarı bakmalı).
5. **Kuzey ayarı** (cihaz direğe takıldıktan sonra, iki kişiyle): biri okun ucunu kuzeye çevirip tutar, öbürü `python goz.py kuzey` yazar. Pusulayı direğe yaklaştırma, demir onu şaşırtır. Haritadan yönünü bildiğin bir tepe ya da bina daha iyidir: okun ucunu oraya çevir, `python goz.py kuzey 135` gibi derecesini yaz.
6. Okun ucunu elle doğuya çevir, `python goz.py ruzgar` ekranında "ok ucu" 90 dolayını göstermeli. 270 gösterirse `ayarlar.h` içindeki `YON_TERS` değerini değiştir, yeniden yükle, kuzey ayarını yinele.
7. `python goz.py izle`: sürekli çalışır. Ctrl+C ile durur.

## Pervaneyi arabayla ayarlama

Seviyeler şimdilik hesaba dayanıyor, gerçek rüzgârdan yaklaşık %20 sapabilir. Sakin bir günde, boş bir yolda düzeltilir. **Sürücü yalnız arabayı kullanır, ölçümü yolcu yapar.**

1. Pervaneyi koluyla birlikte direkten sök, kolu iki kelepçeyle sağlam bir çıtaya bağla. Algılayıcının kablosunu uzat. Kart arabanın içinde kalır, dizüstüne USB ile bağlanır.
2. Pervane dik dursun, arabanın gövdesinden en az yarım metre uzakta olsun (gövdenin dibinde hava daha hızlı akar). Çıtayı ayrıca iple arabaya bağla. Dışarı çıkardığında yanında araç ya da insan olmasın.
3. GPS sabit 60 km/sa gösterirken `python goz.py ruzgar` ekranındaki 1 dakikalık ortalamayı yaz. Aynı yolu ters yönde de git, iki sayının ortalamasını al.
4. `ayarlar.h` içindeki `KEPCE_K` değerini **60 / okunan sayı** ile çarp, yeniden yükle.

Örnek: 50 okuduysan 3,0 × 60 / 50 = 3,6.

## Kayıtlar

Sonuçlar `bilgisayar/kayit/` içindedir: her gün için bir CSV, en son fotoğraf (`son.jpg`) ve 10 dakikada bir saklanan fotoğraflar (günde yaklaşık 7 MB). Eski dosyalar silinmez.

## Isıtıcı ve silecek korumaları

| Durum | Kart ne yapar? |
|---|---|
| Cam kenarı 30 °C'nin altında | Isıtır, 22 °C ve altında tam güç |
| Sıcaklık algılayıcı kopuk ya da kısa devre | Isıtmaz, silmez |
| Cam kenarı 60 °C | Kapatır, 50 °C'ye inince açar. 72 °C sigortası ayrıca durur. |
| 5 dakika tam güçte 3 °C ısınmadı | Yarım saat kapatır, sonra yeniden dener |
| Cam 2 °C'nin altında | Silmez, ölçüme silmeden devam eder |
| Program takılırsa | 20 saniyede yeniden başlar |

Kart sileceğin gerçekten döndüğünü ya da sıkıştığını anlayamaz.

## Ölçümün sınırları

- **Rüzgâr:** Yalnız seviye. Yazılan km/sa değerleri yaklaşıktır, rüzgârölçer yerine geçmez.
- **Yön:** 8 yön. Direk, kutu ve pervane rüzgârı biraz saptırabilir.
- **Bulut:** Yalnız gündüz. Alçak güneş ve pus sonucu bozabilir.
- **Yağmur:** Yok, hafif, kuvvetli. Gece ölçülmez. Hızlı kayan parçalı bulut arada yanlış alarm verebilir.
- **Gece:** Yalnız rüzgâr ölçülür.

## Komutlar

`python goz.py komut "..."` ile ya da kartın USB portundan (115200) düz yazıyla:

`durum`, `sil`, `sil zorla` (sıcaklık denetimini atlar), `servo 1500`, `silecek_ayar PARK SON`, `isitici oto`, `isitici kapali`, `hedef 30`, `kuzey 0`, `yeniden`

## Sorun olursa

| Belirti | Bak |
|---|---|
| Kart yanıt vermiyor | A ve B uçlarını yer değiştir; adaptör; port adı |
| `kamera False` | Kamera şeridi, `ayarlar.h` içindeki pinler, PSRAM ayarı |
| Pervane dönüyor ama sayı 0 | Algılayıcının yüzü mıknatısa bakmalı; mıknatısların kutbu; `PIN_PERVANE` kablosu |
| Seviye BİLİNMİYOR, not "saçma sayı" | Algılayıcı kablosu kopuk olabilir ya da telsiz paraziti alıyordur |
| "yön göstergesi yanıt vermiyor" | AS5600 kablosu: SDA 38, SCL 39, 3V3, GND. Karttaki SD kart yuvası boş olmalı |
| "mıknatısı görünmüyor" | Mıknatıs algılayıcının tam ortasında ve yakınında olmalı |
| Ok dönüyor ama açı 180 derece içinde gidip geliyor ya da hiç değişmiyor | Mıknatıs yanlış tür: AS5600 yandan kutuplu (diametrik) mıknatıs ister |
| Yağmurda "yok" diyor | `damla_esigi` değerini 0.04 yap |
| Yağmur yokken "hafif" diyor | `damla_esigi` 0.08 ya da `en_az_damla` 5 |
| Mavi gökte "kapalı" diyor | `bulut_esigi` değerini 0.85 yap |

## Testler

```
python test/calistir.py
```

Pillow ve bir C++ derleyicisi ister (g++, clang++ ya da `python -m pip install ziglang`). Üç bölümdür: kart yazılımı sahte donanımla, ölçümler üretilmiş görüntülerle, ikisi birlikte sanal kart üzerinden (gürültülü hat dahil).

24.12.2026 sonucu: 200 kontrol geçti. Gerçek rüzgâr, yağmur ve bulutla denenmedi.
