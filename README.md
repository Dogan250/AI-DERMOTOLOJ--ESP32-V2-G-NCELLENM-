<img width="1024" height="768" alt="WhatsApp Image 2026-12-11 at 19 03 34 (4)" src="https://github.com/user-attachments/assets/42ebc3b2-7db3-408b-8b2c-bc8fb952b6c8" />
<img width="946" height="2048" alt="WhatsApp Image 2026-12-11 at 19 03 34 (3)" src="https://github.com/user-attachments/assets/b25ca549-8d71-4c2d-9a0f-46c31752b69b" />
<img width="768" height="1024" alt="WhatsApp Image 2026-12-11 at 19 03 34 (2)" src="https://github.com/user-attachments/assets/bfeae337-31db-4bfa-a8a9-7db8fc6769ea" />
<img width="946" height="2048" alt="WhatsApp Image 2026-12-11 at 19 03 34 (1)" src="https://github.com/user-attachments/assets/09100ee1-2c0b-4152-b766-506f42dc8228" />
<img width="946" height="2048" alt="WhatsApp Image 2026-12-11 at 19 03 33" src="https://github.com/user-attachments/assets/7f8dbfe4-9009-4405-a884-e80f88eae857" />
<img width="946" height="2048" alt="WhatsApp Image 2026-12-11 at 19 03 33 (2)" src="https://github.com/user-attachments/assets/d28337e5-960b-40c0-92d6-dd4ea9d6cf0c" />
<img width="768" height="1024" alt="WhatsApp Image 2026-12-11 at 19 03 33 (1)" src="https://github.com/user-attachments/assets/b7dd7c74-45cc-4974-8b60-b82b837b1521" />
<img width="1024" height="768" alt="WhatsApp Image 2026-12-11 at 19 03 32" src="https://github.com/user-attachments/assets/75da2c53-2e81-462e-90f0-2c0b5dd02e31" />
<img width="768" height="1024" alt="WhatsApp Image 2026-12-11 at 19 03 34" src="https://github.com/user-attachments/assets/be6f5061-436d-441b-b256-7af99a853e91" />
# AI-DERMOTOLOJ--ESP32-V2-G-NCELLENM-
Eski projemi güncelledim telefondan veri yükleyebiliyoruz artık daha tutarlı çalışıyor 

# 🩺 AI Destekli Cilt Lezyonu Analiz ve Uyarı Sistemi (ESP32-S3, BLE & Google Colab)

Bilgisayar Mühendisliği 3. sınıf projesi kapsamında geliştirdiğim bu çalışmada; derin öğrenme tabanlı cilt lezyonu analizini, mobil arayüz ve **Bluetooth Low Energy (BLE)** üzerinden gömülü bir sisteme (**ESP32-S3 + OLED**) uçtan uca bağladım.

Projenin ilk aşamasında sistemi Wi-Fi ve MQTT (HiveMQ) üzerinden bilgisayardan manuel fotoğraf yükleyecek şekilde kurmuştum. Ders kapsamında aldığım geri bildirim doğrultusunda sistemi gerçek kullanım senaryosuna yaklaştırarak **doğrudan telefondan fotoğraf çekip yükleyebilen ve ESP32-S3 ile Bluetooth (BLE) üzerinden kablosuz haberleşen** yeni mimariye taşıdım.

> ⚠️ **Tıbbi Sorumluluk Reddi:** Bu sistem yalnızca akademik ve eğitim amaçlı geliştirilmiş bir mühendislik prototipidir. Kesinlikle tıbbi tanı, teşhis veya klinik karar aracı değildir; şüpheli lezyonlar için mutlaka bir dermatoloji uzmanına başvurulmalıdır.

---

## 🔄 Sistem Mimarisi ve Çalışma Akışı

```text
[ iPhone (Bluefy Tarayıcı) ]
        │
        │  1. Fotoğraf çek / seç (HTTPS - Serveo Tüneli)
        ▼
[ Google Colab (Flask + MobileNetV2 + 8x TTA + Kalite Kontrolü) ]
        │
        │  2. Karar + Risk Skoru JSON olarak telefona döner
        ▼
[ iPhone (Web Bluetooth API) ]
        │
        │  3. Kısa BLE paketi gönderilir (Örn: "S;82.4")
        ▼
[ ESP32-S3 (ESP-IDF v6.1 / NimBLE GATT Server) ]
        │
        │  4. Saf C Bit-Banging I2C Sürücüsü (GPIO 17/18)
        ▼
[ 0.96" OLED Ekran (Karar, Risk Yüzdesi, Grafiksel Risk Barı ve Uyarı) ]
```

1. Kullanıcı, iPhone üzerinden **Bluefy** tarayıcısıyla Colab'da çalışan web arayüzünü açar.
2. Arayüzden **"ESP32-S3'e Bluetooth ile Bağlan"** butonuna basılarak `CiltAI-ESP32` cihazıyla BLE bağlantısı kurulur.
3. Kameradan veya galeriden lezyon fotoğrafı seçilip analiz başlatılır.
4. Colab üzerindeki **MobileNetV2** modeli görüntüyü kalite testlerinden geçirip 8 farklı açı/ayna kombinasyonuyla (**TTA**) değerlendirir.
5. Hesaplanan karar ve risk yüzdesi saniyeler içinde telefona, oradan da BLE üzerinden ESP32-S3'e aktarılarak OLED ekranda grafiksel risk barıyla gösterilir.

---

## 📸 Proje Görselleri

| Donanım Kurulumu (ESP32-S3 & OLED) | Telefon Arayüzü (iPhone Bluefy) | OLED Ekran Analiz Çıktısı |
| :---: | :---: | :---: |
| ![Donanım Kurulumu](images/donanim.jpg) | ![Telefon Arayüzü](images/telefon_arayuz.jpg) | ![OLED Çıktısı](images/oled_sonuc.jpg) |

---

## 🛠️ Kullanılan Donanım ve Teknolojiler

* **Mikrodenetleyici:** ESP32-S3 (Dahili BLE 5.0 desteği)
* **Ekran:** 0.96 inç 128x64 SSD1306 I2C OLED (`0x3C`)
* **Gömülü Geliştirme:** VS Code + ESP-IDF v6.1 (Saf C Dili, FreeRTOS, NimBLE)
* **Yapay Zeka & Görüntü İşleme:** Google Colab (T4 GPU), Python, TensorFlow/Keras (MobileNetV2), OpenCV, Scikit-learn
* **Mobil Köprü & Web Arayüzü:** Flask, Web Bluetooth API, Serveo HTTPS Tüneli, iPhone Bluefy Tarayıcı

---

## 🔌 Devre Bağlantı Şeması

| 0.96" I2C OLED Pin | ESP32-S3 Pin | Açıklama |
| :--- | :--- | :--- |
| **VCC** | `3V3` | 3.3V Besleme |
| **GND** | `GND` | Toprak |
| **SDA** | `GPIO 17` | Yazılımsal (Bit-Banging) I2C Veri Hattı |
| **SCL** | `GPIO 18` | Yazılımsal (Bit-Banging) I2C Saat Hattı |

---

## 🧠 Yapay Zeka Modeli ve Güvenlik Mekanizmaları

İlk denemelerimde hazır modellerin telefonla çekilen normal fotoğraflara sürekli yüksek kanser riski verdiğini görünce, modeli ve karar mantığını sıfırdan daha güvenilir hale getirdim:

* **Veri Sızıntısını (Data Leakage) Önleme:** Kaggle (`skin-cancer-malignant-vs-benign`) veri setindeki görselleri yüklerken `224x224` kare formata getirip her görselin **MD5 özetini (hash)** çıkardım. Test setinde bulunan görsellerin birebir kopyalarının eğitim setine karışmasını engelledim.
* **Transfer Öğrenme ve İnce Ayar (Fine-Tuning):** **MobileNetV2** tabanı üzerinde önce üst katmanları, ardından son 40 katmanı (BatchNormalization katmanları dondurularak) sınıf ağırlıkları (`class_weight`) ve model içi veri artırma (döndürme, çevirme, yakınlaştırma, parlaklık/kontrast) ile eğittim.
* **8x Test-Time Augmentation (TTA):** Tek bir tahmin yerine görüntüyü 4 farklı açı ve ayna yansımalarıyla 8 kez modele verip ortalama risk skorunu ve standart sapmasını hesapladım.
* **4 Aşamalı Karar ve Kalite Kontrolü:** Validation seti üzerinden ROC eğrisiyle `%95` duyarlılık ve özgüllük eşiklerini (`ALT`, `UST`) belirledim. Bunun yanında modele her gelen fotoğrafa körü körüne "temiz" dememesi için 4 güvenlik filtresi ekledim:
  1. **Eğitim Verisine Uzaklık (Out-of-Distribution):** Görüntünün özellik vektörünün eğitim setindeki en yakın 5 örneğe kosinüs uzaklığı eşiği aşarsa uyarı verir.
  2. **Bulanıklık Kontrolü:** Laplacian varyansı düşük (net olmayan) görüntüleri yakalar.
  3. **Işık Kontrolü:** Aşırı karanlık veya aşırı parlak çekimleri tespit eder.
  4. **Kararlılık Kontrolü:** Görüntü döndürüldüğünde modelin tahmini çok oynuyorsa (`std > 0.15`) sonucu güvenilmez işaretler.

Bu filtrelere göre sistem 4 sonuç üretir: **`İŞARETLENMEDİ`** (`N`), **`KARARSIZ`** (`K`), **`ŞÜPHELİ`** (`S`) ve **`DEĞERLENDİRİLEMEDİ`** (`R`). Sorunlu veya bulanık hiçbir fotoğrafa kesinlikle "işaretlenmedi / temiz" etiketi verilmez.

---

## ⚙️ Gömülü Sistem Tasarımı (ESP32-S3 - Saf C)

* **Harici Kütüphanesiz Bit-Banging I2C OLED Sürücüsü:** ESP-IDF v6.1'de eski `driver/i2c.h` API'sinin değişmesi ve harici bileşenlerin derleme hatası vermesi üzerine; doğrudan `driver/gpio.h` ve mikrosaniye gecikmelerle (`esp_rom_delay_us`) çalışan kendi **bit-banging I2C sürücümü**, 128x64 ekran tamponumu (`oled_buf`), 5x5 bitmap yazı tipimi ve dinamik risk çubuğu çizim fonksiyonumu saf C ile yazdım.
* **NimBLE GATT Sunucusu:** ESP32-S3 çipinde Klasik Bluetooth (SPP) donanımı bulunmadığı için hafif ve stabil olan **NimBLE (BLE-only)** yığınını kullandım.
  * **Cihaz Adı:** `CiltAI-ESP32`
  * **Servis UUID:** `0xFFE0` (`0000ffe0-0000-1000-8000-00805f9b34fb`)
  * **Karakteristik UUID (Write):** `0xFFE1` (`0000ffe1-0000-1000-8000-00805f9b34fb`)
* **Hafif Paket Protokolü:** Telefon ile ESP32 arasındaki BLE aktarımını hızlı ve hatasız tutmak için veriyi `KOD;YUZDE` formatında gönderiyorum (örneğin `S;82.4` geldiğinde ekran otomatik olarak `SUPHELI!`, `RISK: %82.4`, dolu risk barı ve `DOKTORA GOSTER` uyarısını çiziyor).

---

## 🐛 Geliştirme Sürecinde Karşılaştığım Sorunlar ve Çözümlerim

Projeyi sıfırdan ayağa kaldırırken yaşadığım başlıca teknik problemler ve bunları nasıl çözdüğüm:

1. **ESP32-S3'te Klasik Bluetooth Olmaması:** İlk planlamada klasik seri Bluetooth (SPP) düşünmüştüm ancak ESP32-S3 yalnızca **BLE** destekliyor. Mimariyi tamamen **NimBLE GATT Server** üzerine kurarak çözdüm.
2. **ESP-IDF v6.1 `MINIMAL_BUILD` ve CMake Sorunları:** Yeni proje şablonunda varsayılan olarak açık gelen `MINIMAL_BUILD ON` ayarı yüzünden `menuconfig` ekranında Bluetooth bileşenleri hiç görünmüyordu. Kök `CMakeLists.txt` dosyasını sadeleştirip ayarları doğrudan `sdkconfig.defaults` dosyasıyla (`CONFIG_BT_NIMBLE_ENABLED=y`) tanımlayarak temiz derleme aldım.
3. **iPhone Tarafında Web Bluetooth Kısıtı ve `BLE Hatası: 2`:** iOS üzerindeki Safari ve Chrome Web Bluetooth API'sini desteklemediği için bağlantıyı **Bluefy** tarayıcısı üzerinden kurdum. İlk denemede kısa UUID (`0xFFE0`) ve `namePrefix` filtresi Bluefy'da hata kodu `2` verdi; JavaScript tarafını tam 128-bit UUID ve `acceptAllDevices: true` yapısına çevirince bağlantı anında stabil hale geldi.
4. **Domain Gap (Telefon Fotoğrafı vs. Dermatoskop):** Eğitim verileri profesyonel dermatoskop cihazlarıyla çekildiği için telefonla uzaktan ve yapay ışıkta çekilen fotoğraflarda model yanılıyordu. Fotoğrafları flaşsız gün ışığında yakın çekim/kare kırpma ile verip, koda bulanıklık, ışık ve kosinüs uzaklığı kontrolleri ekleyerek yanlış alarmları ciddi oranda azalttım.
5. **Colab Dış Bağlantı (Tünel) Engeli:** Colab'daki Flask sunucusunu telefona açmak için önce Cloudflare Tunnel kullandım ancak ortak Colab IP'si nedeniyle `429` hız sınırı hatası verdi. Alternatif olarak SSH üzerinden **Serveo** HTTPS tüneline geçerek mobil tarayıcının ihtiyaç duyduğu güvenli (`https://`) bağlantıyı sorunsuz sağladım.

---

## 🚀 Sistemi Nasıl Çalıştırırsınız?

### 1. ESP32-S3 Tarafı (VS Code + ESP-IDF v6.1)
1. Bu depoyu klonlayın ve VS Code'da ESP-IDF eklentisi ile açın.
2. Hedef çipi `esp32s3` ve bağlı olduğunuz seri portu (`COM`) seçin.
3. `sdkconfig.defaults` dosyası NimBLE ayarlarını otomatik olarak aktifleştirir. **Build, Flash and Monitor** ile kodu karta yükleyin.
4. OLED ekranda **`CILT AI - BLE / IPHONE BEKLENIYOR`** yazısını görün.

### 2. Yapay Zeka ve Web Sunucusu Tarafı (Google Colab)
1. `colab/` klasöründeki `.ipynb` dosyasını Google Colab'a yükleyin ve çalışma zamanını **T4 GPU** olarak seçin.
2. Eğitim ve test hücrelerini çalıştırın (1–7. bölümler).
3. En alttaki **Flask + Serveo** hücresini çalıştırın ve çıktıda verilen `https://...serveousercontent.com` adresini kopyalayın.

### 3. Mobil Kullanım (iPhone / Android)
1. **iPhone** kullanıyorsanız App Store'dan **Bluefy** uygulamasını açıp linki adres çubuğuna yapıştırın *(Android'de doğrudan Google Chrome yeterlidir)*.
2. **"1. ESP32-S3'e Bluetooth ile Bağlan"** butonuna basıp **`CiltAI-ESP32`** cihazını seçin *(OLED ekranda `IPHONE BAGLANDI` yazacaktır)*.
3. Fotoğraf çekin veya seçin ve **"3. Analiz Et ve ESP32'ye Gönder"** butonuna basın. Sonuç saniyeler içinde OLED ekranda belirecektir.

---

## 📁 Proje Klasör Yapısı

```text
dermotoloji/
├── CMakeLists.txt           # Kök ESP-IDF proje yapılandırması
├── sdkconfig.defaults       # NimBLE (BLE) varsayılan yapılandırma ayarları
├── main/
│   ├── CMakeLists.txt       # Main bileşen kaydı
│   └── hello_world_main.c   # ESP32-S3 NimBLE + Bit-Banging OLED saf C kodu
├── colab/
│   └── cilt_lezyonu_ai.ipynb # MobileNetV2 eğitimi, TTA, Flask API ve Web BLE arayüzü
├── images/                  # Donanım, arayüz ve OLED çıktı fotoğrafları
└── README.md
```

---

## 🔮 Gelecek Geliştirmeler

* Eğitilmiş `.keras` modelini ve embedding dosyasını Google Drive'dan tek seferde yükleyerek her açılışta yeniden eğitim beklemeden sistemi birkaç saniyede ayağa kaldırmak.
* BLE haberleşmesinde eşleştirme ve şifreleme (Bonding / MITM koruması) eklemek.
* Modeli **TensorFlow Lite (INT8 Quantization)** formatına dönüştürerek bulut bağımlılığını azaltmak veya doğrudan mobil cihaz üzerinde çalıştırmak.

