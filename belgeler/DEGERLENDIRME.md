# Değerlendirme Kriterleri ve Ölçüm Planı

> Bu belge projenin **neyle "başarılı" sayılacağını** tanımlar. Kod yazmadan önce yazıldı, çünkü
> neyi ölçeceğini bilmeden yazılan kod ölçülemez çıkar. Her faz bu belgedeki bir deneye veri üretir.

---

## 1. Bir değerlendirici bu projeye nasıl bakar?

Hata toleransı iddiası, kanıtı olmadan bir şey ifade etmez. "Sistemim TMR kullanıyor" demek yetmez,
asıl soru "TMR olmadan 100 hatadan kaçı sistemi bozuyordu, TMR ile kaçı bozuyor ve bunun bedeli ne?"
sorusudur. Ben değerlendirici olsam dört soru sorardım:

1. **Çalışıyor mu?** Proje tanımındaki her madde bir demo veya testle gösterilmiş mi?
2. **Ne kadar iyi çalışıyor?** Hata toleransı *sayılarla*, *korumasız bir referansla karşılaştırılarak* gösterilmiş mi?
3. **Bedeli ne?** Her mekanizmanın bellek, işlemci süresi ve enerji maliyeti ölçülmüş mü?
4. **Güvenebilir miyim?** Deneyler tekrarlanabilir mi (seed, commit, yapılandırma kayıtlı mı)? Sınırlamalar dürüstçe yazılmış mı?

Bu dört sorudan aşağıdaki puanlama tablosu çıkıyor. Hocanın resmî bir kuralı yok, bu tablo bizim
iç pusulamız: raporu yazarken "hangi bölüm zayıf kaldı?" sorusunu buna bakarak cevaplayacağız.

| # | Kriter | Ağırlık | Neye bakılır |
|---|--------|:------:|--------------|
| K1 | Gereksinim karşılama | 20 | §2'deki tablonun her satırında kanıt var mı |
| K2 | Hata toleransının **nicel** kanıtı | 30 | D1–D5 ve D9 deneyleri, korumasız/korumalı karşılaştırması |
| K3 | Ek yük (maliyet) analizi | 15 | D6: Flash/RAM, CPU çevrimi, CPU yükü, akım |
| K4 | Test ve tekrarlanabilirlik | 15 | Birim test kapsamı, faz testleri, her ölçümün seed + commit kaydı |
| K5 | Mühendislik kalitesi | 10 | KOD_STANDART'a uyum, mimari tutarlılık, belgeler |
| K6 | Eleştirel değerlendirme | 10 | Sınırlamalar, tehdit modeli dışı kalanlar, "gerçek uyduda ne değişirdi" |

**Mentör notu:** K2 tek başına %30. Raporun kalbi "korumasız vs korumalı" grafikleri olacak. Bu yüzden
her mekanizmayı **kapatılabilir** yazıyoruz (derleme bayrağı veya çalışma zamanı ayarı). Aynı kodu aynı
hata dizisiyle (aynı seed) bir kez korumalı, bir kez korumasız çalıştırınca adil bir karşılaştırma elde ederiz.

---

## 2. Gereksinim izlenebilirlik tablosu (K1)

Proje tanımındaki her cümle bir gereksinim. Her birinin kanıtı aşağıdaki deney veya testte.

| Kod | Gereksinim (proje tanımından) | Kanıt | Faz |
|-----|-------------------------------|-------|:---:|
| G-01 | FreeRTOS tabanlı yapı | Faz 2 testi: görevler, öncelikler, statik bellek; CPU yükü raporu | 2 |
| G-02 | Kritik görevlerin yedekli (TMR) çalıştırılması | D3 (veri TMR), D4 (görev TMR) | 1, 3 |
| G-03 | Hata düzeltme kodları (ECC) | D1 (doğruluk), D2 (scrubbing aralığı) | 1 |
| G-04 | Güç yönetimi birimi | D8: mod geçişleri, yük atma (load shedding) | 3 |
| G-05 | Haberleşme birimi | D7: paket başarı oranı, gecikme | 3 |
| G-06 | Faydalı yük kontrolü | Faz 3 testi: sensör verisi telemetride, komutla aç/kapa | 3 |
| G-07 | Watchdog mekanizmaları | D5: kurtarma süresi, kurtarma oranı | 2 |
| G-08 | Şifrelenmiş telemetri | D7: değiştirilmiş/tekrarlanmış paketlerin reddi, şifreleme süresi | 4 |
| G-09 | Yörünge koşullarını taklit eden test düzeneği | D8 + D9: yörünge senaryosu oynatıcı, hızlandırılmış SEU oranı | 5 |

---

## 3. Hata modeli: neyi taklit ediyoruz?

Gerçek radyasyonla test yapamayacağız (parçacık hızlandırıcı gerekir). Bunun yerine radyasyonun
**yazılıma görünen etkisini** taklit ediyoruz. Literatürde buna SWIFI (Software-Implemented Fault
Injection) denir ve bitirme/yüksek lisans düzeyinde kabul gören bir yöntemdir.

| Radyasyon etkisi | Yazılımdaki görünümü | Nasıl taklit ediyoruz | Kapsamda mı |
|------------------|----------------------|-----------------------|:-----------:|
| SEU (Single Event Upset) | RAM'de tek bit değişimi | Enjektör rastgele adreste 1 bit çevirir | Evet |
| MBU (Multiple Bit Upset) | Aynı kelimede 2+ bit değişimi | Enjektör aynı kelimede k bit çevirir | Evet |
| SEFI (Functional Interrupt) | Görev kilitlenir, sonsuz döngü, HardFault | Komutla görevi kilitle / geçersiz adrese eriş | Evet |
| Haberleşme hatası | Pakette bit hatası | Yer istasyonu tarafında BER ile bit çevirme | Evet |
| SEL (Latch-up) | Aşırı akım, güç kesmeden geçmez | INA3221 ile aşırı akım algılama (zaman kalırsa) | Kısmen |
| CPU register / pipeline hatası | Anlık yanlış hesap | Kapsam dışı (SWIFI ile güvenilir taklit edilemez) | Hayır |
| Kalıcı hasar (TID) | Zamanla bozulma | Kapsam dışı | Hayır |

### Hızlandırılmış hata oranı

Gerçek LEO'da ticari SRAM için SEU oranı **bit başına günde kabaca 10⁻⁸–10⁻⁶ mertebesindedir**
ve Güney Atlantik Anomalisi (SAA) geçişlerinde belirgin şekilde artar. Raporda bu aralığı yazarken
kullandığımız kaynağı mutlaka göstereceğiz (rapor yazımında kaynak tarayacağız). Bu oranla bir hata
görmek için aylarca beklemek gerekir. Bu yüzden oranı bir **hızlandırma katsayısı** (ör. 10⁶–10⁸) ile
çarpıyoruz ve bunu raporda açıkça belirtiyoruz. Önemli olan mutlak oran değil, korumalı ile korumasız
sistemin **aynı oran altında** karşılaştırılmasıdır.

---

## 4. Deneyler

Her deneyin kalıbı aynı: **soru → düzenek → değişkenler → çıktı → başarı ölçütü**.
Ortam sütunu: **PC** = masaüstü simülasyonu (kart gerekmez), **Kart** = NUCLEO üzerinde.

### D1. ECC doğruluğu (PC) — olmazsa olmaz

- **Soru:** Hamming SECDED kodlayıcımız iddia ettiği şeyi yapıyor mu?
- **Düzenek:** 32 bit veri + 7 bit kontrol = 39 bitlik kod kelimesi. Rastgele 10.000 veri kelimesi.
  Her kelime için: **tüm** tek bit hataları (39 konum), **tüm** çift bit hataları (741 çift), 3 bitlik
  hatalardan rastgele 1.000 örnek.
- **Çıktı:** Her hata sayısı için sınıflandırma: *düzeltildi / algılandı / yanlış düzeltildi / fark edilmedi*.
- **Grafik G1:** Yığılmış sütun grafiği (x: çevrilen bit sayısı 1, 2, 3; y: yüzde).
- **Başarı:** 1 bit → %100 düzeltme. 2 bit → %100 algılama. 3 bit → yanlış düzeltme oranını **dürüstçe raporla**
  (SECDED bunu garanti etmez, bu bir sınırlama ve scrubbing'in neden gerektiğini açıklar).

### D2. Scrubbing aralığının etkisi (PC, Monte Carlo) — olmazsa olmaz

- **Soru:** ECC'li belleği ne sıklıkla taramalıyız?
- **Neden önemli:** ECC tek hatayı düzeltir ama hatayı belleğe geri yazmazsan aynı kelimeye ikinci bir
  hata düştüğünde düzeltilemez olur. Scrubbing (periyodik tarama + düzeltip geri yazma) bunu önler.
- **Düzenek:** M kelimelik bellek, λ hata/bit/s oranı, T tarama aralığı. Her (λ, T) için 1.000 koşu.
- **Çıktı:** Birim sürede düzeltilemeyen hata olasılığı.
- **Grafik G2:** Log-log çizgi grafiği (x: tarama aralığı T, y: düzeltilemeyen hata oranı), 3 farklı λ için
  3 çizgi. Üzerine analitik yaklaşım eğrisi bindirilir (simülasyon teoriyle örtüşüyor mu?).
- **Başarı:** Simülasyon ile analitik eğri aynı eğilimi gösterir. Kartta kullanacağımız T değeri bu grafikten seçilir
  ve KARARLAR.md'ye gerekçesiyle yazılır.

### D3. Veri TMR etkinliği (PC + Kart) — olmazsa olmaz

- **Soru:** Kritik değişkenleri üç kopyada tutmak, sessiz veri bozulmasını (SDC) ne kadar azaltır?
- **Düzenek:** Aynı kritik değişken kümesi (ör. güç modu, batarya eşikleri, görev durum bayrakları) üç yapılandırmada:
  (a) korumasız, (b) TMR, (c) TMR + periyodik onarım (azınlık kopyayı çoğunlukla düzeltme).
  Aynı seed ile N hata enjekte edilir.
- **Çıktı:** SDC oranı = yanlış değer okunan okumalar / toplam okuma.
- **Grafik G3:** Çizgi grafiği (x: enjeksiyon oranı, y: SDC oranı, log ölçek), 3 çizgi.
- **Başarı:** (b) ve (c), (a)'ya göre en az bir mertebe (10×) daha az SDC. (c), yüksek oranlarda (b)'den belirgin iyi
  (çünkü onarımsız TMR'de iki kopya zamanla bozulabilir).

### D4. Görev seviyesi TMR (Kart) — olmazsa olmaz

- **Soru:** Kritik bir hesabı üç ayrı FreeRTOS görevinde yapıp oylamak, bir görevin bozulmasını maskeler mi?
- **Düzenek:** Güç modu kararı üç kopya görevde hesaplanır, Oylayici sonucu seçer. Enjektör kopyalardan birinin
  girdisini veya durumunu bozar ya da kopyayı kilitler.
- **Çıktı:** Maskelenen hata oranı, uyuşmazlık sayısı, hatalı kopyanın yeniden başlatılma süresi, ek CPU süresi.
- **Grafik G4:** Tablo + zaman çizelgesi (üç kopyanın çıktısı ve oylanan sonuç, hata anı işaretli).
- **Başarı:** Tek kopya hatalarının %100'ü maskelenir. Hatalı kopya algılanıp yeniden başlatılır.

### D5. Watchdog kurtarma (Kart) — olmazsa olmaz

- **Soru:** Bir görev kilitlendiğinde sistem ne kadar sürede fark edip normale döner?
- **Düzenek:** Her hata türü için en az 30 deneme: (1) görev sonsuz döngü, (2) görev bloklanır (deadlock), (3) HardFault.
  İki seviyeli koruma karşılaştırılır: **yazılım watchdog** (TaskDenetleyici yalnızca o görevi yeniden başlatır) ve
  **donanım watchdog** (IWDG tüm sistemi resetler).
- **Çıktı:** Algılama süresi (ms), hizmete dönüş süresi (ms), kurtarma başarı oranı, reset nedeni ve boot sayacı.
- **Grafik G5:** Kutu grafiği (x: hata türü, y: kurtarma süresi), her hata türü için yazılım/donanım yan yana.
- **Başarı:** %100 kurtarma. Algılama süresi ≤ ayarlanan zaman aşımı + 1 kalp atışı periyodu.
  Beklenen içgörü: görev düzeyinde kurtarma tam resetten çok daha hızlı ve diğer görevleri etkilemiyor.

### D6. Ek yük analizi (Kart) — olmazsa olmaz

- **Soru:** Her koruma mekanizmasının bedeli ne?
- **Düzenek ve çıktılar:**
  - **Bellek:** Her modülün Flash/RAM kullanımı (`arm-none-eabi-size` ve `.map` dosyasından). → **Grafik G6a** (yatay sütun)
  - **Süre:** DWT çevrim sayacı ile işlem başına çevrim: TMR okuma/yazma, ECC kodlama/çözme, tüm bölgeyi tarama,
    64 baytlık paketi AES-GCM ile şifreleme. Her biri 1.000 tekrar, ortalama ± std. → **Tablo T1**
  - **CPU yükü:** FreeRTOS run-time stats ile mekanizmalar kapalı ve açıkken görev başına CPU yüzdesi. → **Grafik G6b** (yığılmış sütun)
  - **Akım:** INA3221 ile mekanizmalar kapalı/açık ortalama akım. Sensörün adımı 0,1 Ω şöntle yaklaşık 0,4 mA'dir;
    fark bundan küçükse "ölçüm sınırının altında" diye yazarız.
- **Başarı:** Toplam koruma ek yükü CPU'nun %20'sinin altında ve RAM'in %30'unun altında. Aşarsa nedenini tartışırız.

### D7. Haberleşme ve şifreleme (Kart + PC) — olmazsa olmaz

- **Soru:** Telemetri gizli mi, değiştirilemez mi, tekrar oynatılamaz mı? Kanal hatalarına karşı ne kadar dayanıklı?
- **Düzenek:** Yer istasyonu en az 1.000 paket alır. Ayrıca sahte saldırılar: şifreli metinde/etikette/başlıkta bit
  değiştirme, eski paketi tekrar gönderme (replay), yanlış anahtar. Kanal hatası için BER = 10⁻⁶ … 10⁻² aralığında bit çevirme.
- **Çıktı:** Reddetme oranları, paket kayıp oranı, şifreleme/çözme süresi, uçtan uca gecikme.
- **Grafik G7:** Çizgi grafiği (x: BER, y: paket başarı oranı), üzerine teorik `(1 − BER)^bit_sayısı` eğrisi.
- **Tablo T2:** Saldırı türü / denenen / reddedilen.
- **Başarı:** Değiştirilmiş, tekrarlanmış ve yanlış anahtarlı paketlerin %100'ü reddedilir. Ölçülen eğri teoriyle örtüşür.

### D8. Güç yönetimi ve yörünge senaryosu (Kart) — olmazsa olmaz (sade hâli)

- **Soru:** Güç birimi güneş/gölge döngüsünde doğru mod geçişlerini yapıyor mu?
- **Düzenek:** Senaryo oynatıcı 90 dakikalık yörüngeyi 90 saniyeye sıkıştırır: ~60 dk güneş, ~30 dk gölge,
  bir SAA geçişi, bir yer istasyonu görüş penceresi. Batarya şarj durumu (SoC) **simüle edilir**
  (gerçek batarya yok): INA3221 ile ölçülen gerçek tüketim düşülür, güneşte simüle edilmiş panel gücü eklenir.
  Alt sistem yükleri LED'lerle temsil edilir ve güç birimi bunları GPIO ile açıp kapatır (yük atma).
- **Çıktı:** Zaman serisi: SoC, mod (NORMAL / DUSUK_GUC / GUVENLI), ölçülen akım, açık yükler.
- **Grafik G8:** Ortak zaman eksenli 3 katmanlı grafik (SoC, akım, mod), güneş/gölge ve SAA bölgeleri gölgeli.
- **Başarı:** Eşik geçişlerinde doğru mod değişimi, histerezis sayesinde mod titremesi yok.

### D9. Bütünleşik kampanya: "Yörüngede bir gün" (Kart) — olmazsa olmaz, raporun ana sonucu

- **Soru:** Tüm mekanizmalar birlikte, yörünge senaryosu altında sistemi ayakta tutuyor mu?
- **Düzenek:** Yörünge senaryosu tekrar tekrar oynatılırken hızlandırılmış SEU enjeksiyonu yapılır (SAA'da oran artar),
  aralara SEFI eklenir. Aynı seed ile **iki koşu**: korumasız yapı ve korumalı yapı. Her koşu en az 1 saat.
- **Çıktı (Tablo T3):** Toplam enjeksiyon, ECC ile düzeltilen, TMR ile maskelenen, watchdog kurtarması, reset sayısı,
  SDC, kullanılabilirlik (%), telemetri paket başarısı.
- **Grafik G9:** Kümülatif "sistem hatası" sayısı – zaman, iki çizgi (korumasız / korumalı). Raporun kapak grafiği bu.
- **Başarı:** Korumalı yapıda SDC = 0 veya korumasıza göre en az 10× az. Kullanılabilirlik ≥ %99.

---

## 5. Ölçüm disiplini (K4)

- **Her ham veri dosyası** `olcumler/ham/` altında CSV olarak tutulur. İlk satırlar `#` ile başlayan meta veridir:
  deney kodu, tarih, git commit kısa hash'i, seed, yapılandırma (hangi mekanizmalar açık).
- **Grafikler elle çizilmez.** `araclar/analiz/` altındaki betikler ham veriden `olcumler/grafikler/` klasörüne üretir.
  Böylece deney tekrarlanınca grafik de tek komutla yenilenir.
- **İstatistik:** Süreler için ortalama ± standart sapma ve medyan. Oranlar için %95 güven aralığı (Wilson aralığı).
  "%100" yazarken deneme sayısını da yazarız (ör. "741/741").
- **Adil karşılaştırma:** Korumalı ve korumasız koşular aynı seed, aynı süre, aynı senaryoyla yapılır.

## 6. Grafik ve tablo listesi (rapora girecekler)

| Kod | İçerik | Deney | Öncelik |
|-----|--------|:-----:|:-------:|
| G1 | ECC sonuç sınıfları | D1 | Olmazsa olmaz |
| G2 | Scrubbing aralığı – düzeltilemeyen hata | D2 | Olmazsa olmaz |
| G3 | TMR yapılandırmaları – SDC oranı | D3 | Olmazsa olmaz |
| G4 | Görev TMR zaman çizelgesi | D4 | Olmazsa olmaz |
| G5 | Watchdog kurtarma süreleri | D5 | Olmazsa olmaz |
| G6a/b | Bellek ve CPU ek yükü | D6 | Olmazsa olmaz |
| G7 | BER – paket başarısı | D7 | Olmazsa olmaz |
| G8 | Yörünge senaryosu güç profili | D8 | Olmazsa olmaz |
| G9 | Korumasız vs korumalı kümülatif hata | D9 | Olmazsa olmaz |
| T1 | İşlem başına çevrim sayıları | D6 | Olmazsa olmaz |
| T2 | Saldırı türü – reddetme | D7 | Olmazsa olmaz |
| T3 | Kampanya özeti | D9 | Olmazsa olmaz |

## 7. Raporun "Sınırlamalar" bölümüne şimdiden not (K6)

- Hatalar yazılımla enjekte edildi, gerçek radyasyon kullanılmadı. Enjektörün kendisi de sistemi biraz etkiler.
- CPU register ve önbellek hataları kapsam dışı.
- Hata oranı hızlandırıldı. Gerçek yörüngede SEU'lar çok daha seyrek, ama SAA ve güneş patlamaları burst etkisi yapar.
- Telsiz kanalı yazılımla taklit edildi ve bitler birbirinden bağımsız bozuldu. Gerçek telsizde hatalar çoğu zaman öbek öbek gelir;
  aynı BER'de kaybolan paket sayısı farklı olur. Yalnızca yere inen yön ölçüldü.
- Batarya ve güneş paneli simüle edildi. Güç ölçümü gerçek, enerji bütçesi model.
- Gerçek bir uyduda ne değişirdi: radyasyona dayanıklı (rad-tolerant) bileşen seçimi, donanım ECC'li bellek,
  çift işlemcili (lockstep) mimari, latch-up için akım sınırlayıcılı güç anahtarları.
