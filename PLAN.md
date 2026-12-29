# PLAN — Küp Uydu için Hata Toleranslı Gömülü Yazılım

> Projenin yol haritasıdır. Kararların gerekçeleri `belgeler/KARARLAR.md`, ölçüm planı `belgeler/DEGERLENDIRME.md`
> dosyasındadır. Tamamlanan adımlar `[x]` ile işaretlenir; "Durum" satırı, kartı bekleyen adımların hangi aşamada olduğunu gösterir.

**Hedef kart:** NUCLEO-F446RE (STM32F4, Cortex-M4F) · **Dil:** C++17 (gömülü alt küme) · **RTOS** (gerçek zamanlı işletim sistemi): FreeRTOS

**Öncelik:** Faz 0–6 zorunludur ("olmazsa olmaz"), sonraki fazlar isteğe bağlıdır ("zaman kalırsa").

**Adım biçimi:** Her adımda *yapılacak iş* ve beklenen *çıktı* belirtilir. Ayrıntılı gerekçe ilgili belgededir.

**Risk yönetimi:** Bir faz gecikirse önce isteğe bağlı fazlardan vazgeçilir, zorunlu maddeler korunur. En kapsamlı faz Faz 3'tür;
gecikme bununla giderilemezse G8 grafiğinin ayrıntıları azaltılır.

**Kart gereksinimi:** Faz 0, 1, 9, 10 ve 12 kart olmadan tamamlanabilir. Diğer fazların ölçümleri kart gerektirir; Faz 11 ek malzeme de ister.

**Faz sonu kontrolü:** Faz testi geçer (`belgeler/TEST.md`), bu dosyadaki kutular güncellenir, yeni kararlar KARARLAR.md'ye yazılır,
fazın yöntem notu ve grafikleri rapor için ayrılır, ardından merge, etiket ve push yapılır.

---

## Klasör yapısı

```
cubesat-hata-toleransli-isletim-sistemi/
├── PLAN.md                  ← bu dosya
├── readme.txt               ← projeye giriş, hızlı başlangıç
├── CMakeLists.txt           ← kök derleme dosyası
├── CMakePresets.json        ← PC, kart ve ölçüm ön ayarları
├── .vscode/                 ← önerilen eklentiler ve ayarlar
├── belgeler/                ← KOD_STANDART, KARARLAR, MIMARI, TEST, DEGERLENDIRME, KURULUM
├── kaynak/                  ← tüm uçuş yazılımı
│   ├── ortak/               ← Sonuc türü, ortak tipler, yardımcılar (donanımdan bağımsız)
│   ├── hata_tolerans/       ← TMR, ECC (Hamming), BellekTarayici (scrubbing), Oylayici
│   ├── enjeksiyon/          ← komutla hata üreten deney kodu (uçuş derlemesinde kapalı)
│   ├── rtos/                ← FreeRTOS'u saran ince C++ sınıfları (Task, Kuyruk, Mutex)
│   ├── driver/              ← soyut donanım arayüzleri (IUart, II2c, IGpio) ve sensör driver'ları
│   ├── alt_sistemler/
│   │   ├── guc/             ← GucYonetimi: INA3221 okuma, modlar, yük atma
│   │   ├── haberlesme/      ← paket çerçeveleme, komut işleme
│   │   └── faydali_yuk/     ← sensör (BMP180) kontrolü
│   ├── guvenlik/            ← AES-128-GCM sarmalayıcı, nonce ve replay koruması
│   ├── telemetri/           ← telemetri paket formatı
│   └── platform/
│       ├── stm32f4/         ← CubeMX çıktısı, main, FreeRTOSConfig.h, HAL sarmalayıcıları
│       └── masaustu/        ← PC testleri için sahte (mock) donanım
├── ucuncu_parti/            ← FreeRTOS-Kernel, mbedTLS (git submodule)
├── testler/
│   ├── birim/               ← GoogleTest, PC'de çalışır
│   ├── rtos/                ← FreeRTOS senaryoları, PC'de çalışır (Windows)
│   ├── yer_istasyonu/       ← Python yer istasyonunun testleri, PC'de çalışır
│   └── entegrasyon/         ← kart + PC birlikte (Python betikleri)
├── araclar/
│   ├── yer_istasyonu/       ← Python yer istasyonu
│   │   ├── cekirdek/        ← seri port, paket ayrıştırma, şifre çözme (arayüzden bağımsız)
│   │   └── gorunum/         ← PySide6 arayüzü (Faz 7, zaman kalırsa)
│   ├── hata_enjeksiyonu/    ← Python: enjeksiyon kampanyalarını yönet
│   ├── senaryo/             ← yörünge ve saldırı senaryoları
│   └── analiz/              ← ham veriden grafik üreten betikler
├── olcumler/{ham,grafikler} ← deney çıktıları (CSV) ve üretilen grafikler
└── rapor/                   ← bitirme raporu ve şekiller
```

---

## Faz 0 — Kurulum ve iskelet

Branch: doğrudan `main` (ilk commit)

- [x] **0.1 Araçların kurulumu.** Git, VS Code, MSYS2 (gcc, CMake, Ninja, gdb), Python.
  Çıktı: `gcc`, `cmake`, `ninja`, `python` komutları sürüm yazıyor. (`belgeler/KURULUM.md`)
- [x] **0.2 Malzemelerin siparişi.** Kart, INA3221, BMP180, breadboard, kablo, LED, direnç, lojik analizör.
  Çıktı: sipariş verildi, parça listesi yazıldı. (`belgeler/KURULUM.md`)
- [x] **0.3 Reponun oluşturulması.** GitHub'da boş repo açılır, proje iskeleti yerleştirilir, ilk commit ve push yapılır.
  Çıktı: GitHub'da `main` branch'i ve tüm belgeler görünüyor.
- [x] **0.4 VS Code'un hazırlanması.** Önerilen eklentiler yüklenir, CMake ön ayarı olarak `masaustu-test` seçilir.
  Çıktı: `sonuc.hpp` açıldığında IntelliSense hata göstermiyor.
- [x] **0.5 Faz testi.** `cmake --preset masaustu-test`, `cmake --build ...`, `ctest ...`
  Geçme ölçütü: `100% tests passed` (4 test). Etiket: `faz-0-tamam`.

## Faz 1 — Hata tolerans çekirdeği (yalnızca PC)

**TMR** (Triple Modular Redundancy) = bir değerin üç kopyada tutulup çoğunluğun doğru kabul edilmesi. **ECC** (Error Correcting Code) =
veriye eklenen kontrol bitleriyle hataların algılanması ve düzeltilmesi. **Scrubbing** = belleğin düzenli taranıp hataların birikmeden onarılması.

Branch: `faz-1-cekirdek` · Deneyler: D1, D2, D3

- [x] **1.1 Ortak tipler.** `Sonuc` türüne ek olarak `KUPUYDU_DOGRULA` makrosu ve sabit boyutlu yardımcılar.
  Çıktı: `kaynak/ortak/` + testleri.
- [x] **1.2 `TmrDegisken<T>`.** Değeri üç kopyada tutan şablon sınıf: `yaz()`, `oku()` (oylama + azınlık onarımı), `onar()`.
  Çıktı: tek kopya bozulunca doğru değer okunuyor, üçü farklıysa `DUZELTILEMEDI` dönüyor (testlerle).
- [x] **1.3 `Oylayici`.** Üç bağımsız sonucu karşılaştırıp çoğunluğu seçen sınıf (Faz 3'te görev TMR'ı kullanacak).
  Çıktı: 2'ye 1, 3'e 0 ve üçü farklı durumlarının testleri.
- [x] **1.4 `HammingSecded` (39,32).** 32 bit veriyi 7 kontrol bitiyle kodlayan ve çözen sınıf.
  Çıktı: 39 tek bit hatasının tamamı düzeltiliyor, 741 çift bit hatasının tamamı algılanıyor (testlerle).
- [x] **1.5 `Crc16`.** Paket bütünlüğü için CRC-16/CCITT.
  Çıktı: bilinen test vektörüyle (`"123456789"` → `0x29B1`) doğrulandı.
- [x] **1.6 `BellekTarayici`.** ECC'li bir bellek bölgesini parça parça tarayıp tek bit hatalarını geri yazan sınıf.
  Çıktı: bozulan kelimeler tarama sonrası düzelmiş, düzeltme/hata sayaçları doğru.
- [x] **1.7 Masaüstü simülatörü.** `kaynak/platform/masaustu/` altında D1, D2, D3 deneylerini çalıştıran program; CSV üretir.
  Çıktı: `olcumler/ham/d1_*.csv`, `d2_*.csv`, `d3_*.csv` (meta veri başlığıyla).
- [x] **1.8 Analiz betikleri.** `araclar/analiz/` altında CSV'den grafik üreten Python betikleri.
  Çıktı: `olcumler/grafikler/G1.png`, `G2.png`, `G3.png`.
- [x] **1.9 Faz testi.** Tüm birim testleri yeşil, D1 başarı ölçütleri sağlandı, G1–G3 üretildi.
  Ek: D2 sonucuna göre scrubbing aralığı seçildi ve KARARLAR.md'ye yazıldı. Merge + `faz-1-tamam`.

## Faz 2 — Kartta FreeRTOS ve Watchdog

**Watchdog** = belirli süre içinde yenilenmezse sistemi kurtaran veya resetleyen zamanlayıcı. **IWDG** (Independent Watchdog), STM32'nin
kendi saatiyle çalışan donanım watchdog'udur. **Kalp atışı**, görevin çalıştığını bildirdiği düzenli işarettir.

Branch: `faz-2-rtos-watchdog` · Deney: D5

- [ ] **2.1 Kart araçlarının kurulumu.** Derleyici, yükleyici ve hata ayıklayıcı (K-003), STM32CubeMX, ST-LINK driver, STM32 ve Cortex-Debug eklentileri.
  Çıktı: kart takılınca Windows'ta "STLink Virtual COM Port" görünüyor.
- [x] **2.2 CubeMX projesi.** Saat, UART2 (sanal COM), LED, IWDG, RTC (yedek register'lar için) ayarlanır; CMake projesi üretilir.
  Çıktı: `kaynak/platform/stm32f4/` altında üretilen kod, `stm32` ön ayarı CMakePresets.json'da.
- [ ] **2.3 İlk çalıştırma.** LED yakılıp söndürülür, UART'tan "merhaba" yazdırılır, program VS Code'dan breakpoint ile durdurulur.
  Çıktı: derle, yükle, hata ayıkla zinciri çalışıyor.
  Durum: kod ve ayarlar hazır, kartta denenecek.
- [ ] **2.4 FreeRTOS (statik bellek).** `configSUPPORT_DYNAMIC_ALLOCATION = 0`, iki deneme görevi.
  Çıktı: iki görev farklı periyotla log basıyor; run-time stats açık.
  Durum: kod kart için derleniyor, kartta denenecek.
- [ ] **2.5 `Task` temel sınıfı.** FreeRTOS görevini saran C++ sınıfı (`baslat()`, sanal `calis()`, statik yığın).
  Çıktı: deneme görevleri bu sınıftan türetildi.
  Durum: yazıldı, FreeRTOS'un PC uyarlamasında çalıştı ve kart için derleniyor; deneme görevleri kartta denenecek.
- [ ] **2.6 `TaskDenetleyici` (yazılım watchdog).** Görevlerden kalp atışı toplar, susan görevi yeniden başlatır.
  Çıktı: bir görev kilitlenince log'da "görev yeniden başlatıldı" ve süre görünüyor.
  Durum: FreeRTOS'a bağlandı, kilitlenen görevin kurtarıldığı PC'de gerçek FreeRTOS çekirdeğiyle test edildi. Kartta doğrulanacak.
- [ ] **2.7 IWDG (donanım watchdog).** Yalnızca tüm görevler sağlıklıysa beslenir.
  Çıktı: `TaskDenetleyici` durdurulunca kart resetleniyor.
  Durum: IWDG açılışta başlıyor; denetleyici durunca beslemenin kesildiği PC'de test edildi. Reset, 2.9'daki komutla kartta doğrulanacak.
- [ ] **2.8 Reset kaydı.** Reset nedeni ve boot sayacı RTC yedek register'larında; N hızlı reset sonrası güvenli mod.
  Çıktı: her açılışta log'da reset nedeni ve sayaç.
  Durum: RTC register'larına bağlandı, açılışta log'a yazılıyor; mantığı PC'de test edildi. Kartta doğrulanacak.
- [ ] **2.9 İlk hata enjektörü.** UART komutuyla görev sonsuz döngüye sokulur, bloke edilir veya HardFault üretilir.
  Ek: denetleyiciyi durduran komut (2.7'nin kart doğrulaması).
  Ek: hızlı reset sayacını sıfırlayan komut. Yoksa 2.10'daki 30 donanım reseti kartı üçüncüsünde güvenli moda sokar.
  Çıktı: üç hata türü komutla tetiklenebiliyor.
  Durum: yazıldı; HardFault dışındaki komutlar PC'de gerçek FreeRTOS ile test edildi. Kartta doğrulanacak.
- [ ] **2.10 Faz testi.** `testler/entegrasyon/faz2_watchdog.py`: her hata türü için 30 deneme, süreler CSV'ye.
  Durum: betik ve G5 yazıldı, sahte kartla test edildi. Kart gelince ölçüm alınacak.
  Geçme ölçütü: tüm denemelerde kurtarma; G5 üretildi. Merge + `faz-2-tamam`.

## Faz 3 — Alt sistemler ve görev TMR

Branch: `faz-3-alt-sistemler` · Deneyler: D4, D8

- [ ] **3.1 Driver arayüzleri.** `II2c`, `IGpio`, `IUart` ve STM32 HAL ile gerçeklemeleri; PC için sahte sürümleri.
  Çıktı: aynı arayüz kartta ve PC testinde kullanılıyor.
  Durum: yazıldı, PC'de test edildi ve kart için derleniyor; I2C hattı kartta denenecek.
- [ ] **3.2 INA3221 ve BMP180 driver'ları.** Kablolama + okuma. (bkz. KARARLAR K-015)
  Çıktı: log'da akım (mA), gerilim (mV), sıcaklık, basınç değerleri.
  Durum: driver'lar yazıldı, sahte I2C ile test edildi. Kablolama ve gerçek okuma kart gelince yapılacak (tarif: KURULUM.md).
- [ ] **3.3 `GucYonetimi`.** NORMAL / DUSUK_GUC / GUVENLI modları, histerezisli eşikler, LED yükleriyle yük atma.
  Çıktı: mod geçiş mantığı PC'de birim testli, kartta LED'ler moda göre açılıp kapanıyor.
  Durum: mantık yazıldı ve PC'de bir yörünge boyunca test edildi, kart için derleniyor; LED'ler kartta denenecek.
- [ ] **3.4 Görev TMR.** Güç modu kararı üç `GucTask` kopyasında; `GucOylayiciTask` oylar ve uygular.
  Çıktı: kopyalardan biri bozulunca oylanan karar değişmiyor, uyuşmazlık log'lanıyor.
  Durum: yazıldı, PC'de gerçek FreeRTOS ile bozuk ve kilitli kopya denendi, kart için derleniyor; kartta denenecek.
- [ ] **3.5 `FaydaliYuk`.** Periyodik sensör ölçümü, komutla aç/kapa, güvenli modda otomatik kapanma.
  Çıktı: ölçümler telemetri kuyruğuna giriyor.
  Durum: yazıldı, PC'de sahte sensörle denendi, kart için derleniyor; aç/kapa komutu yerden 3.6 ile gelecek, sensör kartta denenecek.
- [ ] **3.6 `Haberlesme`.** COBS çerçeveleme + CRC16, komut ayrıştırıcı (mod değiştir, enjeksiyon başlat, durum iste).
  Çıktı: bozuk çerçeve reddediliyor (birim testli).
  Durum: yazıldı, bozuk çerçeve testleri geçti, görev PC'de gerçek FreeRTOS ile denendi, kart için derleniyor; seri port kartta denenecek.
- [ ] **3.7 Yer istasyonu çekirdeği v1 (Python).** `cekirdek/` altında: seri port okuyucu, COBS + CRC çözücü,
  paket ayrıştırıcı, komut gönderici. Arayüz kodu içermez; komut satırından çalışan ince bir betik onu kullanır.
  Çıktı: `python -m araclar.yer_istasyonu.konsol` canlı telemetriyi terminale basıyor. (bkz. KARARLAR K-014)
  Durum: yazıldı, sahte seri portla denendi; canlı telemetri kart gelince görülecek.
- [ ] **3.8 Faz testi.** `testler/entegrasyon/faz3_alt_sistemler.py`: D4 (görev TMR maskeleme) + D8 sade senaryo.
  Geçme ölçütü: tek kopya hatalarının tamamı maskelendi, mod geçişleri doğru; G4, G8 üretildi. Merge + `faz-3-tamam`.
  Durum: betikler ve grafikler yazıldı, sahte kartla denendi; ölçümler, G4, G8 ve merge kartı bekliyor.

## Faz 4 — Şifreli telemetri

**AES-GCM** = veriyi hem şifreleyen hem de değiştirilip değiştirilmediğini doğrulayan yöntem. **Nonce** = her pakette yalnızca bir kez
kullanılan sayı. **Replay** = kaydedilmiş geçerli bir paketin yeniden gönderilmesiyle yapılan saldırı.

Branch: `faz-4-guvenlik` · Deney: D7

- [x] **4.1 mbedTLS'in eklenmesi.** `ucuncu_parti/` altına submodule; yalnızca AES ve GCM açık bir yapılandırma dosyası.
  Çıktı: Flash artışı ölçüldü ve not edildi (D6 için). (bkz. KARARLAR K-034)
- [x] **4.2 `GuvenliKanal`.** Şifrele/çöz; nonce = cihaz kimliği + sayaç; başlık AAD olarak doğrulanır.
  Çıktı: NIST GCM test vektörleriyle PC'de birim testli. (bkz. KARARLAR K-035)
- [ ] **4.3 Nonce sayacının korunması.** Sayaç TMR ile tutulur ve reset sonrası geri gitmez.
  Çıktı: reset sonrası ilk paketin sayacı öncekinden büyük. (bkz. KARARLAR K-036)
  Durum: yazıldı, PC'de sahte Flash ile 64 reset ve tek bit hataları denendi, kart için derleniyor; gerçek reset ve güç kesintisi kartta
  denenecek, paketlere 4.4'te bağlandı.
- [ ] **4.4 Yer istasyonu çekirdeği v2.** `cekirdek/` içine şifre çözme, etiket doğrulama, replay penceresi.
  Çıktı: telemetri şifreli geliyor, ekranda çözülmüş görünüyor. (bkz. KARARLAR K-037)
  Durum: uydu ve yer istasyonu yazıldı, PC testleri geçti, kart için derleniyor; kartta canlı telemetriyle denenecek.
- [ ] **4.5 Faz testi.** `testler/entegrasyon/faz4_guvenlik.py`: değiştirilmiş, tekrarlanmış, yanlış anahtarlı paketler.
  Geçme ölçütü: tamamı reddedildi; T2 tablosu dolu. Merge + `faz-4-tamam`. (bkz. KARARLAR K-038)
  Durum: betik ve T2 tablosu yazıldı, sahte uyduyla denendi; gerçek ölçüm, T2'nin sayıları ve merge kartı bekliyor.

## Faz 5 — Hata enjeksiyonu kampanyası ve ölçümler

**SEU** ve **MBU** = tek bir parçacığın bellekte sırasıyla bir ve birden çok biti değiştirmesi. **SAA** (Güney Atlantik Anomalisi) =
radyasyonun yoğun olduğu bölge. **Seed** = rastgele dizinin başlangıç değeri; aynı seed aynı hataları üretir.

Branch: `faz-5-olcumler` · Deneyler: D6, D9

- [ ] **5.1 Enjektörün tamamlanması.** SEU/MBU bit çevirme; hedef bölge, oran ve seed komutla verilir; her enjeksiyon log'lanır.
  Çıktı: aynı seed ile iki koşu aynı enjeksiyon dizisini üretiyor.
  Durum: enjektörün hedefi olacak ECC'li bölge, tarama görevi ve bit çeviren enjektör yazıldı (K-039, K-040). Çıktı PC'de gerçek FreeRTOS ile sağlandı, kart bekliyor.
- [ ] **5.2 Koruma anahtarları.** TMR, ECC/scrubbing ve yazılım watchdog'u derleme bayrağıyla kapatılabilir.
  Çıktı: "korumasız" ve "korumalı" iki derleme.
  Durum: iki derleme de hatasız bitiyor, farkları PC'de denendi (K-041). Kartta çalıştırılması bekleniyor.
- [ ] **5.3 Yörünge senaryosu oynatıcı.** 90 dk'lık yörüngeyi 90 s'ye sıkıştırır: güneş/gölge, SAA, görüş penceresi.
  Çıktı: `araclar/senaryo/` betiği karta senaryo komutlarını zamanında gönderiyor.
  Durum: oynatıcı yazıldı ve sahte uyduyla denendi (K-042). Gerçek karttaki gecikme bekleniyor.
- [ ] **5.4 D6 ek yük ölçümleri.** `arm-none-eabi-size` + `.map` analizi, DWT çevrim sayımı, run-time stats, INA3221 akımı.
  Çıktı: G6a, G6b, T1.
  Durum: ölçüm derlemeleri, betik ve üç grafik hazır (K-043). G6a, Faz 8'in korumalarıyla birlikte ölçüldü; G6b, T1 ve akım kart bekliyor.
- [ ] **5.5 D9 kampanyası.** Aynı seed ile korumasız ve korumalı, en az 1'er saat.
  Çıktı: G9, T3.
  Durum: kampanya betiği, karttaki hakem görevi, G9 ve T3 hazır, sahte uyduyla denendi (K-044). İki koşu kart bekliyor.
- [ ] **5.6 Tüm grafiklerin yeniden üretilmesi.** Tek komutla `olcumler/grafikler/` baştan oluşturuluyor.
  Çıktı: DEGERLENDIRME §6 tablosundaki tüm kalemler mevcut.
- [ ] **5.7 Faz testi.** Her CSV'de meta veri (commit, seed, yapılandırma) var, başarı ölçütleri kontrol edildi.
  Merge + `faz-5-tamam`.

## Faz 6 — Rapor ve sunum

Branch: `faz-6-rapor`

- [ ] **6.1 Rapor iskeleti.** Giriş, literatür (radyasyon etkileri, TMR, ECC), mimari, yöntem, sonuçlar, sınırlamalar.
- [ ] **6.2 Sonuçlar bölümü.** Her grafik için: ne gösteriyor, beklentiyle örtüşüyor mu, neden.
- [ ] **6.3 Sınırlamalar.** DEGERLENDIRME §7'deki notlar genişletilir.
- [ ] **6.4 Sunum ve canlı demo.** Kartta hata enjekte edilir, kurtarma yer istasyonunda canlı gösterilir.
- [ ] **6.5 Teslim.** Son merge, `v1.0` etiketi, readme.txt güncel.

## Faz 7 — Yer istasyonu arayüzü (PySide6) — zaman kalırsa

Branch: `faz-7-arayuz` · Ne zaman: Faz 5'ten sonra · Amaç: sunumda canlı demo

Bu faz yeni bir veri işi içermez: Faz 3–4'te yazılan `cekirdek/` olduğu gibi kullanılır, üzerine yalnızca pencere katmanı eklenir.

- [x] **7.1 Arka plan okuyucu.** Seri portu tek bir arka plan iş parçacığı (thread) okur, paketleri Qt'nin olay kuyruğuna koyar.
  Pencere yalnızca kuyruktan alır. Çıktı: pencere meşgulken de bağlantı kopmuyor, paket kaybolmuyor. (bkz. KARARLAR K-014)
- [x] **7.2 Canlı telemetri paneli.** Akım, gerilim, simüle batarya, sıcaklık grafikleri; güç modu göstergesi.
  Çıktı: grafikler saniyede bir güncelleniyor.
  Durum: sahte uyduyla denendi (K-045). Gerçek kartla görülmesi bekleniyor.
- [x] **7.3 Hata tolerans paneli.** ECC düzeltme sayacı, TMR uyuşmazlık sayacı, watchdog kurtarma ve reset sayısı.
  Çıktı: sayaçlar telemetriyle birlikte artıyor.
  Durum: sahte uyduyla denendi (K-046). Gerçek kartla görülmesi bekleniyor.
- [x] **7.4 Komut ve enjeksiyon kontrolleri.** Mod değiştirme, hata enjeksiyonu (tür, bit sayısı, seed), senaryo başlatma.
  Çıktı: butona basınca kart komutu alıyor, sayaç artışı grafikte görünüyor.
  Durum: sahte uyduyla denendi (K-047). Gerçek kartla görülmesi bekleniyor.
- [x] **7.5 Güvenlik durumu.** Son paketin doğrulama sonucu, reddedilen paket sayısı, son nonce sayacı.
  Çıktı: "değiştirilmiş paket gönder" testi arayüzde "reddedildi" olarak görünüyor.
  Durum: sahte uyduyla iki yönde de denendi (K-048). Gerçek kartla görülmesi bekleniyor.
- [ ] **7.6 Faz testi ve demo provası.** Sunum senaryosu baştan sona arayüzden oynatılır (bağlan, telemetri, enjeksiyon, kurtarma).
  Geçme ölçütü: `testler/entegrasyon/faz7_arayuz.py` kartta GEÇTİ yazıyor. Merge + `faz-7-tamam`.
  Durum: betik yazıldı, prova sahte uyduyla baştan sona geçti; kartla prova ve merge kartı bekliyor.

## Faz 8 — Ek koruma mekanizmaları — zaman kalırsa

Branch: `faz-8-ek-koruma` · Süre: 1 gün · Ne zaman: Faz 5'ten sonra · Ek malzeme gerekmez

- [ ] **8.1 Yığın taşması koruması.** FreeRTOS `configCHECK_FOR_STACK_OVERFLOW = 2` ve taşma kancası (hook); her görevin
  kalan yığını (`uxTaskGetStackHighWaterMark`) telemetriye eklenir.
  Çıktı: bilerek taşırılan görev algılanıyor ve yeniden başlatılıyor. (bkz. KARARLAR K-051)
  Durum: yazıldı, taşan görevin kurtarıldığı PC'de gerçek FreeRTOS çekirdeğiyle test edildi, kart için derleniyor. Kartı bekliyor:
  `hata tasma` komutuyla gerçek taşma ve görevlerin gerçek kalan yığını.
- [ ] **8.2 MPU bölgeleri.** **MPU** (Memory Protection Unit) = işlemcinin belirli bellek bölgelerine yazmayı yasaklayan donanımı.
  Kritik veriler ve kod salt okunur bölgeye alınır.
  Çıktı: yasak bölgeye yazma denemesi MemManage hatası üretiyor ve kurtarılıyor. (bkz. KARARLAR K-052)
  Durum: yazıldı, yasak yazmanın durdurulduğu ve görevin kurtarıldığı PC'de Windows'un sayfa korumasıyla test edildi, kart için derleniyor.
  Kartı bekliyor: `hata yaz kod` ve `hata yaz kritik` komutlarıyla gerçek MPU ve MemManage hatası.
- [ ] **8.3 Latch-up taklidi.** **Latch-up** (SEL) = parçacık çarpan devrenin, gücü kesilene kadar aşırı akım çekmesi.
  INA3221'in ilgili kanalındaki akım eşiği aşınca güç birimi ilgili yükü (LED) kapatır, bekler, tekrar açar.
  Çıktı: "aşırı akım" komutuyla tetiklenen olayda yük kapanıp açılıyor, olay telemetride görünüyor. (bkz. KARARLAR K-053)
  Durum: yazıldı, yükün kesilip yeniden açıldığı ve olayın telemetriyle geldiği PC'de test edildi, kart için derleniyor. Kartı bekliyor:
  `hata akim 2` komutuyla LED'in sönüp yanması ve yüklerin INA3221 ile ölçülen gerçek akımı.
- [x] **8.4 Arayüzde "Ek Koruma" kartı.** Hata Toleransı sayfasında görevlerin kalan yığını, yakalanan yığın taşması ve yasak yazma sayısı,
  aşırı akım yüzünden kapatılan yük ve yeniden açıldığı an. (bkz. KARARLAR K-054)
  Çıktı: Komutlar sayfasından verilen her hata kartta görünüyor.
  Durum: sahte uyduyla denendi. Gerçek kartla görülmesi bekleniyor.
- [ ] **8.5 Faz testi.** Üç mekanizma için 10'ar deneme, sonuçlar `olcumler/ham/` altına; DEGERLENDIRME §3 tablosunda
  SEL satırı "Kısmen" yerine "Evet" olur. Merge + `faz-8-tamam`.

## Faz 9 — Kanal hatası analizi (G7) — zaman kalırsa

Branch: `faz-9-kanal` · Süre: yarım gün · Ne zaman: Faz 4'ten sonra (LoRa gerekmez)

**BER** (Bit Error Rate) = kanalda bitlerin ne oranda bozulduğu. Telsiz hattındaki gürültünün etkisini gösterir.

- [x] **9.1 Kanal hatası taklitçisi.** Yer istasyonu çekirdeğine, gelen baytlarda verilen BER oranıyla bit çeviren bir ara katman.
  Çıktı: BER ve seed parametreyle veriliyor, aynı seed aynı hatayı üretiyor. (bkz. KARARLAR K-049)
- [x] **9.2 D7 BER taraması.** BER = 10⁻⁶ … 10⁻² arasında 5 değer, her biri için 1.000 paket.
  Çıktı: `olcumler/ham/d7_ber_*.csv`. (bkz. KARARLAR K-050)
- [x] **9.3 G7 grafiği.** Ölçülen paket başarı oranı ile teorik `(1 − BER)^bit_sayısı` eğrisi aynı grafikte.
  Çıktı: `olcumler/grafikler/G7.png`; DEGERLENDIRME §6'da G7 "olmazsa olmaz" tablosuna alınabilir.
- [ ] **9.4 Faz testi.** Ölçüm ile teori aynı eğilimi gösteriyor; sapma varsa raporda nedeni yazılı. Merge + `faz-9-tamam`.
  Durum: faz testi ve bütün PC testleri geçti, ölçüm teoriyle uyuşuyor. Merge, alttaki fazlar `main`'e girince yapılacak; onlar kartı bekliyor.
- [x] **9.5 Belge düzenleme.** Plan tarihleri ve yalnızca geliştirme sürecine ait belgeler çıkarılır; kalan belgeler resmî, akademik ve
  lisans düzeyinde anlaşılır bir dille gözden geçirilir.
  Çıktı: belgeler güncel durumu anlatıyor, terimler ilk geçtiği yerde açıklanıyor, sayılar ve kararlar değişmedi.
  Durum: tamamlandı. Dosyalar üst üste açılmış branch'lerde ayrışmasın diye `faz-8-ek-koruma` branch'inde yapıldı.

## Faz 10 — Otomatik test ve kod kalitesi — zaman kalırsa

Branch: `faz-10-ci` · Süre: yarım gün · Ne zaman: Faz 1 bittikten sonra herhangi bir boşlukta (kart gerekmez)

**CI (Continuous Integration)** = her push'ta testlerin GitHub tarafından otomatik çalıştırılması. Raporda kod kalitesinin kanıtı olarak kullanılır.

- [ ] **10.1 GitHub Actions iş akışı.** `.github/workflows/birim_testler.yml`: Ubuntu üzerinde `masaustu-test` ön ayarı derlenir ve `ctest` çalıştırılır.
  Çıktı: GitHub'da her commit'in yanında yeşil tik veya kırmızı çarpı görünüyor.
- [ ] **10.2 clang-tidy.** `.clang-tidy` dosyası (KOD_STANDART kurallarına uygun kontroller) ve CI'da çalıştırma.
  Çıktı: yasaklı yapılar (`new`, `malloc`, düz `enum` vb.) otomatik yakalanıyor.
- [ ] **10.3 Rozet.** README'ye test durumu rozeti.
  Çıktı: README açılınca testlerin son durumu görünüyor.
- [ ] **10.4 Faz testi.** Bilerek bozulan bir testle push yapılır, CI'ın kırmızıya döndüğü görülür, test düzeltilir.
  Merge + `faz-10-tamam`.

## Faz 11 — Kablosuz haberleşme (LoRa) — zaman kalırsa

Branch: `faz-11-lora` · Süre: 1,5 gün · Ne zaman: Faz 5'ten sonra · **Ek malzeme gerekir:** iki SX1278 (Ra-02, 433 MHz) modülü ve anteni, bir CP2102 dönüştürücü

**LoRa** = uzun mesafe, düşük hızlı ve düşük güçlü bir telsiz teknolojisi. Gerçek küp uydularda da kullanılıyor.

- [ ] **11.1 Kablolama ve SPI driver.** SX1278 modülü karta SPI ile bağlanır; `ISpi` arayüzü ve HAL gerçeklemesi.
  Çıktı: modülün sürüm register'ı okunabiliyor.
- [ ] **11.2 `ILoraRadyo` arayüzü ve SX1278 driver'ı.** Gönderme, alma, frekans ve güç ayarı.
  Çıktı: iki modül arasında ham paket gidip geliyor.
- [ ] **11.3 Haberleşme katmanının bağlanması.** `Haberlesme` sınıfı `IUart` yerine `ILoraRadyo` ile de çalışır; paket formatı ve şifreleme değişmez.
  Çıktı: aynı telemetri kablosuz geliyor ve yer istasyonunda çözülüyor.
- [ ] **11.4 Yer istasyonu tarafı.** İkinci LoRa modülü CP2102 ile PC'ye bağlanır; `cekirdek/` yalnızca port adını değiştirir.
  Çıktı: PySide6 arayüzü (Faz 7 yapıldıysa) kablosuz veriyi gösteriyor.
- [ ] **11.5 Faz testi.** 1.000 paketlik kablosuz deneme: paket kayıp oranı ve gecikme.
  Merge + `faz-11-tamam`.

## Faz 12 — Kartsız entegrasyon testi (QEMU) — zaman kalırsa

Branch: `faz-12-qemu` · Süre: 1–2 gün · Ne zaman: en son, diğer her şey bittiyse

**QEMU** = bilgisayarda bir işlemciyi taklit eden program. Gömülü kodun kart olmadan çalıştırılmasını sağlar. Kullanılan kartı
birebir taklit etmediği için ayrı bir platform uyarlaması (port) gerekir; bu nedenle son sıraya alınmıştır (bkz. KARARLAR K-005).

- [ ] **12.1 QEMU kurulumu ve hedef seçimi.** QEMU'nun desteklediği bir Cortex-M kartı seçilir (FreeRTOS demosu `mps2-an385` için var; kullanılan işlemciye yakın Cortex-M4 için `mps2-an386`).
  Çıktı: FreeRTOS'un resmî QEMU demosu çalışıyor.
- [ ] **12.2 `platform/qemu/` portu.** UART ve zamanlayıcı için ince bir platform katmanı; çekirdek ve alt sistemler değişmez.
  Çıktı: uygulama QEMU'da açılıp telemetri basıyor (sensörler sahte).
- [ ] **12.3 CI'a eklenmesi.** Faz 10 yapıldıysa, QEMU testi GitHub Actions'ta da çalışır.
  Çıktı: her push'ta kartsız entegrasyon testi.
- [ ] **12.4 Faz testi.** Watchdog ve TMR senaryolarından biri QEMU'da da geçiyor. Merge + `faz-12-tamam`.
