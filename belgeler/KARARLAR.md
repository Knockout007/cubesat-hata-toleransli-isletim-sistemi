# Kararlar

> Her önemli teknik kararın kaydı. Biçim: **karar → neden → vazgeçilen seçenekler → sonuç**.
> Değişen karar silinmez, "Geçersiz, bkz. K-0xx" biçiminde işaretlenir; böylece raporda her kararın gerekçesine ulaşılabilir.
> Sık geçen kısaltmalar: **TMR** üç kopya ve çoğunluk oyu, **ECC** hata düzeltme kodu, **scrubbing** belleğin düzenli taranıp onarılması,
> **SEU/MBU** parçacığın bir/birden çok biti çevirmesi, **SAA** radyasyonun yoğun olduğu Güney Atlantik bölgesi, **IWDG** donanım
> watchdog'u, **nonce** her pakette bir kez kullanılan sayı, **seed** rastgele dizinin başlangıç değeri, **BER** bit hata oranı.

---

### K-001 · Dil: C++17, gömülü alt küme
- **Karar:** C++17; exceptions, RTTI ve başlangıç sonrası dinamik bellek kapalı.
- **Neden:** Nesne yönelimli tasarım hedeflenmektedir ve C++, önceden kullanılan C#'a yakındır. Sınıf, arayüz, `namespace`, `enum class` ve şablon sunar.
  Yasaklanan özellikler gömülüde öngörülemezlik yaratır (bkz. KOD_STANDART §1).
- **Vazgeçilen:** Saf C (OOP elle taklit edilmek zorunda kalır), Rust (öğrenme süresi proje süresine sığmaz).

### K-002 · Ana kart: NUCLEO-F446RE (yedek: NUCLEO-F411RE)
- **Karar:** STM32F446RE (Cortex-M4F, 180 MHz, 512 KB Flash, 128 KB RAM). Stokta yoksa F411RE (100 MHz, 512 KB / 128 KB).
- **Neden:** Kartın üzerinde ST-LINK hata ayıklayıcı ve USB sanal seri port var: ek programlayıcı gerekmez.
  128 KB RAM, FreeRTOS + mbedTLS + ölçüm buffer'ları için rahat. İki kart da aynı STM32F4 ailesinde, kod neredeyse aynı.
  Ayrıca tek sipariş kanalında (direnc.net) bulunuyor.
- **Vazgeçilen:** NUCLEO-L476RG (Flash'ta donanım ECC'si olması artıydı ama aynı mağazada yok; ECC zaten yazılımla sağlanıyor).
  Black Pill F411 (ucuz ama ayrı ST-LINK gerekir, kablolama artar).

### K-003 · Derleme: CMake + Ninja, iki derleyici
- **Karar:** Kart için `arm-none-eabi-gcc` (GCC 14.3, VS Code'daki ST eklentisinin `cube` aracıyla kurulur), PC testleri için MinGW-w64 `gcc` (MSYS2).
- **Neden:** Aynı iş mantığı iki ortamda derlenir. PC'de test saniyeler sürer, karta yükleyip beklemek dakikalar.
  CMake, VS Code ile doğrudan çalışır ve STM32CubeMX artık CMake projesi üretebiliyor.
- **Neden CubeCLT değil:** ST, CubeCLT'nin yerini `cube` aracının alacağını duyurdu. Bu yol ST hesabı da istemiyor.
- **Vazgeçilen:** STM32CubeIDE (Eclipse tabanlı, VS Code tercihiyle çelişir; hata ayıklamada sorun çıkarsa yedek seçenektir).

### K-004 · Test stratejisi: üç katman
- **Karar:** (1) PC'de GoogleTest birim testleri, (2) PC'de Monte Carlo simülasyonları, (3) kart + Python entegrasyon testleri.
- **Neden:** Hata tolerans algoritmalarının doğruluğu (ECC, TMR) donanımsız kanıtlanabilir ve milyonlarca deneme
  ancak PC'de hızlı olur. Watchdog, zamanlama ve güç ise ancak kartta ölçülür.

### K-005 · Hata enjeksiyonu: kart üzerinde yazılımla (SWIFI), QEMU zaman kalırsa
- **Karar:** Kartta çalışan bir `HataEnjektoru` görevi, yer istasyonundan gelen komutla bit çevirir veya görev kilitler.
- **Neden:** QEMU, Nucleo kartlarının işlemcisini birebir taklit etmez ve ayrı bir port gerektirir. Bu ek yük proje süresinde
  karşılanamaz. Çekirdek algoritmalar zaten PC'de test ediliyor. Kart üstü enjeksiyon gerçek zamanlamayı da gösterir.
- **Vazgeçilen:** GDB ile enjeksiyon (sisteme dokunmaz ama çok yavaş: binlerce deneme için uygun değil).

### K-006 · Şifreleme: AES-128-GCM (mbedTLS)
- **Karar:** Telemetri AES-128-GCM ile şifrelenir. Nonce = 4 bayt cihaz kimliği + 8 bayt artan sayaç. 16 baytlık doğrulama etiketi.
- **Neden:** GCM tek adımda hem gizlilik hem bütünlük/kimlik doğrulama sağlar (paketin kaynağı ve değiştirilip değiştirilmediği).
  Sayaç tabanlı nonce aynı nonce'un iki kez kullanılmasını önler (GCM'de bu ölümcül bir hatadır) ve replay korumasını da verir.
  mbedTLS yalnızca AES+GCM ile derlenince küçük kalır. Python tarafında `cryptography` kütüphanesi doğrudan çözer.
- **Vazgeçilen:** AES-CBC + HMAC (iki ayrı işlem, hata yapma ihtimali yüksek), ChaCha20-Poly1305 (iyi bir seçenek, ama AES
  uydu standartlarında, ör. CCSDS SDLS, daha yaygın ve raporda gerekçelendirmesi daha kolay).
- **Not:** Anahtar derleme zamanında gömülür (K-037). Gerçek uyduda anahtar yönetimi ayrı bir konudur, raporda sınırlama olarak belirtilir.

### K-007 · Haberleşme: önce USB sanal seri port, LoRa zaman kalırsa
- **Karar:** Yer istasyonu = PC. Bağlantı Nucleo'nun ST-LINK sanal COM portu üzerinden UART.
- **Neden:** Ek donanım ve driver gerektirmez. Paket formatı, şifreleme ve hata davranışı kanal bağımsız tasarlanır;
  LoRa eklenince yalnızca alt katman değişir (`IUart` yerine `ILoraRadyo`).

### K-008 · ECC: yazılımsal Hamming SECDED (39,32)
- **Karar:** Kritik RAM bölgesindeki her 32 bitlik kelime için 7 bit kontrol, periyodik scrubbing.
- **Neden:** STM32F4'ün RAM'inde donanım ECC yok. SECDED tek hatayı düzeltir, çift hatayı algılar. 32 bitlik kelime işlemcinin
  doğal kelime boyutu, kodlama hızlı. Scrubbing aralığı D2 deneyinin sonucuna göre seçildi (K-017).
- **Vazgeçilen:** Reed-Solomon (çoklu hata düzeltir ama karmaşık ve yavaş; bitirme kapsamı için fazla).

### K-009 · TMR iki seviyede
- **Karar:** (1) **Veri TMR:** `TmrDegisken<T>` kritik değişkenleri üç kopyada tutar. (2) **Görev TMR:** güç modu kararı üç
  ayrı FreeRTOS görevinde hesaplanır ve oylanır.
- **Neden:** Proje tanımı "kritik görevlerin yedekli çalıştırılması" diyor. Tek işlemcide gerçek uzamsal yedeklilik yok,
  bu yüzden görev TMR'ı "zamansal + mantıksal" yedekliliktir. Bu fark raporda açıkça yazılır.

### K-010 · Bellek: tamamen statik
- **Karar:** `configSUPPORT_DYNAMIC_ALLOCATION = 0`. Tüm görevler, kuyruklar ve buffer'lar derleme zamanında ayrılır.
- **Neden:** Bellek parçalanması olmaz, RAM kullanımı derleme sonunda kesin bilinir (D6'da raporlanır).

### K-011 · İsimlendirme: Türkçe, ASCII
- **Karar:** Klasör, dosya, sınıf ve değişken isimleri Türkçe; Türkçe karakterler ASCII karşılıklarıyla. Yerleşik terimler İngilizce.
- **Neden:** Projenin dili Türkçedir. ASCII, araç zincirinde (linker, debugger) sorun çıkmasını önler.

### K-012 · Git: main + faz branch'leri
- **Karar:** `main` korunur. Her faz `faz-N-isim` branch'inde. Faz testi geçince merge + `faz-N-tamam` etiketi.
- **Neden:** `main`'de her zaman çalışan bir sürüm bulunur; sunumda bu sürüm kullanılabilir. Faz etiketleri raporda "hangi sonuç hangi
  koddan çıktı" sorusunu cevaplar.

### K-013 · Sipariş: tek kanal (direnc.net)
- **Karar:** Malzemelerin tamamı mümkünse tek bir yerli mağazadan. Kritik parça yoksa ve muadili işi zorlaştırıyorsa ikinci mağaza.
- **Neden:** Kargo süresi ve maliyeti tek kalemde kalır. Yurt dışı sipariş proje süresine yetişmez.

### K-014 · Yer istasyonu: çekirdek + görünüm ayrımı, arayüz PySide6
- **Karar:** Python yer istasyonu iki katman: `cekirdek/` (seri port, çerçeve çözme, paket ayrıştırma, şifre çözme) ve
  `gorunum/` (PySide6 masaüstü arayüzü). Çekirdek arayüzü hiç bilmez. Arayüz Faz 7'de, zaman kalırsa yapılır.
- **Neden ayrım:** Veri işi (çekirdek) Faz 3–5'te testler ve ölçümler için zaten gerekli. Arayüz onun üzerinde ayrı
  bir katman olduğundan, arayüze süre kalmasa da çekirdek kullanılmaya devam eder.
- **Değişiklik (27 Aralık 2026):** İlk karar Streamlit'ti, PySide6'dan öğrenme süresi yüzünden vazgeçilmişti. PySide6 daha önce
  derste kullanıldığı için bu gerekçe kalktı.
- **Neden PySide6:** Program sürekli açık duran tek bir süreçtir, seri port ile bağlantı da onunla birlikte yaşar. Streamlit her
  tıklamada betiği baştan çalıştırdığı için portu ayrıca korumak gerekirdi. Pencere, düğme ve sinyal yapısı WinForms/WPF gibi masaüstü çatılarına yakındır.
- **Bilinen eksisi ve çözümü:** Pencereyi çizen thread uzun bir iş yaparsa pencere donar. Port okumak da beklemeli bir iştir. Bu yüzden:
  1. Portun tek sahibi bir **arka plan thread'idir** (`Okuyucu`, `QThread`). Sürekli okur, çözülmüş paketleri sinyalle gönderir.
  2. Sinyal, pencerenin thread'indeki olay **kuyruğuna** girer. Ayrı bir `queue.Queue` ve kilit gerekmez.
  3. Pencere öğelerine yalnızca pencerenin thread'i dokunur; Qt başka thread'den dokunulmasına izin vermez.
  Pencere bir süre meşgul kalsa da okuma sürer, paketler kuyrukta sırasını bekler.
- **Paket:** `PySide6-Essentials`. Tam `PySide6` paketinin tarayıcı ve 3B gibi ek parçaları kullanılmıyor.
- **Ölçümlere etkisi yok:** Ölçümler arayüzden değil deney betiklerinin yazdığı CSV'lerden alınır.
- **Vazgeçilen:** Streamlit (tarayıcıda açılır, kurulumu ve ilk ekranı daha hızlıdır; yukarıdaki yeniden çalıştırma sorunu vardır).

### K-015 · Sensörler: INA3221 ve BMP180 (INA226 ve BME280 yerine)
- **Karar:** Akım ölçümü INA3221 ile, faydalı yük ölçümü BMP180 ile yapılır. Her birinden bir yedek alındı.
- **Neden INA3221:** Üç kanalı var, yani üç LED yükünün akımı ayrı ayrı ölçülebilir. INA226 yalnızca toplamı görürdü.
  Her kanalın kendi aşırı akım eşiği olması Faz 8'deki latch-up taklidini de kolaylaştırır.
- **Neden BMP180:** Faydalı yükün görevi periyodik ölçüm üretmek; sıcaklık ve basınç buna yeter. BME280'den çok daha ucuz.
- **Bedeli:** INA3221 daha kaba ölçer: şönt gerilimi adımı 40 µV, yani 0,1 Ω şöntle yaklaşık 0,4 mA. Gücü kendisi
  hesaplamaz, yazılım akım ile gerilimi çarpar. BMP180 nem ölçmez ve ham değerleri, sensörün içindeki kalibrasyon
  katsayılarıyla yazılımda düzeltilir.
- **Kart gelince doğrulanacak:** Modüldeki şönt direncinin değeri ve INA3221'in I2C adresi.

### K-016 · `TmrDegisken` nasıl oylar ve saklar
- **Karar:** Kopyalar bütün değer olarak oylanır; üçü de farklıysa `DUZELTILEMEDI` döner. Her kopya kendi 32 bitlik kelimesinde
  ham bayt olarak durur. Oylamadan önce derleyiciye belleğin değişmiş olabileceği bildirilir (compiler barrier).
- **Neden bütün değer:** Bit bit oylama daha çok hatayı düzeltir, ama üç kopya da bozukken hiçbirinde olmayan bir değer
  üretebilir. Kritik bir değişkende değerin bilinmediğini bildirmek, yanlış bir değeri doğru gibi vermekten güvenlidir.
- **Neden ayrı kelime:** Tek baytlık üç kopya aynı kelimeye sığar ve tek bir çoklu bit hatası (MBU) ikisini birden bozabilir.
  Bedeli, küçük türlerde değişken başına en fazla 9 bayt RAM.
- **Neden barrier:** Derleyici radyasyonu bilmez; üç kopyanın hep aynı olduğunu kanıtlayıp oylamayı silebilir. PC'de `-O2`
  ile denendi: barrier olmadan üç kopya okunmadan sabit değer dönüyor, barrier ile oylama kodda kalıyor.
- **Vazgeçilen:** Kopyaları `volatile` yapmak (aynı korumayı sağlar, ama `memcpy` ve `memcmp` ile kullanılamaz).
- **Paylaşım:** Sınıf kilitleme yapmaz. Görevler arasında paylaşılan değişkenler `PaylasilanTmr` ile korunur (K-018).

### K-017 · Scrubbing aralığı: 10 saniye
- **Karar:** ECC'li bölgenin tamamı 10 saniyede bir taranır. Tarama tek seferde değil, küçük adımlarla yapılır.
- **Neden (D2, G2):** Kayıp oranı aralıkla neredeyse doğru orantılı artıyor: aralık 10 kat kısalınca kayıp da yaklaşık 10 kat
  azalıyor. 10 saniye, ölçülen aralıkların en kısası ve en iyi sonucu veren. Hızlandırılmış 10⁻⁵ hata/bit/s oranında 1024 kelimelik
  bölgede ortalama 22 dakikada bir kelime kaybediliyor; aralık 100 saniye olsaydı bu süre yaklaşık 2 dakikaya inerdi.
- **Gerçek yörünge için hesap:** Bit başına günde 10⁻⁶ hata (DEGERLENDIRME §3'teki aralığın üst sınırı) varsayılırsa, aynı
  bölgede bir yılda en az bir kelime kaybetme olasılığı taramasız yaklaşık %10, 10 saniyelik taramayla yaklaşık 3×10⁻⁸ olur.
  Gerçek oranda çok daha seyrek tarama da yeterdi; 10 saniye, hızlandırılmış kart deneyleri ve pay bırakmak için seçildi.
- **Vazgeçilen:** 30 saniye ve üzeri (kayıp aynı ölçüde artar). 10 saniyenin altı (D2'de ölçülmedi, işlemci yükü de artar).
- **Sınırı:** D2 her hatanın tek bit bozduğunu varsayar. Tek parçacık aynı kelimede iki bit bozarsa (MBU) tarama ne kadar sık olursa
  olsun kelime kurtarılamaz, yalnızca algılanır.
- **Kartta doğrulanacak:** Taramanın işlemci yükü. Yük fazla çıkarsa aralık uzatılır.

### K-018 · Paylaşılan veri: kısa kritik bölge
- **Karar:** Görevler arasında paylaşılan kritik değişkenler `PaylasilanTmr` ile, ECC'li bölge `BellekTarayici`'ye verilen
  kilitle korunur. İkisi de `IKilit` arayüzünü kullanır. Kartta bu arayüz FreeRTOS kritik bölgesiyle gerçeklenir.
- **Neden gerekli:** Üç kopyanın yazımı yarıdayken başka bir görev okursa yeni değer azınlık sayılıp silinebilir. PC'de iki iş
  parçacığıyla, durmadan yazıp okuyarak denendi: kilit yokken okumaların yaklaşık %4-6'sında hata olmadığı halde uyuşmazlık
  görüldü, kilitle hiç görülmedi. Bu bir zorlama testidir, kartta beklenen oran değildir.
- **Neden mutex değil:** Watchdog bir görevi mutex'i tutarken silerse mutex kilitli kalır ve diğer görevler de takılır. Kritik
  bölgede görev değişimi olmadığı için görev orada silinemez.
- **Bedeli:** Kritik bölge boyunca kesmeler bekler. Bu yüzden tarayıcı kilidi adım başına değil, kelime başına alır.
- **Sınırı:** ECC'li bölgeye yazan her görev aynı kilidi kullanmak zorundadır; bunu derleyici denetlemez.
- **Kartta doğrulanacak:** Kritik bölgenin süresi.

### K-019 · Kurtarma basamakları: görev, kart, güvenli mod
- **Karar:** Susan görev yeniden başlatılır. Üst üste 3 başlatma işe yaramazsa IWDG beslenmez ve kart resetlenir. Kararlı çalışmaya
  ulaşamadan 3 hata reseti gelirse kart güvenli modda açılır.
- **Neden:** Her basamak bir öncekinden pahalıdır, ama onun çözemediği hatayı çözer. Sınır olmasaydı sistem aynı hatayla sonsuza
  dek uğraşırdı.
- **Hak ne zaman geri gelir:** Görev, zaman aşımının 10 katı boyunca sorunsuz çalışınca. İlk kalp atışında gelseydi, her
  açılışta bir kez atıp kilitlenen görev hiçbir zaman üst basamağa geçmezdi.
- **Besleme kuralı:** Bir görevin sustuğu denetimde IWDG beslenmez, görev başlatıldıysa sonraki denetimde beslenir. Bu nedenle IWDG
  süresi denetim periyodundan (100 ms) belirgin uzun seçilmelidir.
- **Reset sayacı:** Güç açılışı ve reset düğmesi insan müdahalesi sayılır, sayacı sıfırlar.
- **Vazgeçilen:** Her hatada doğrudan kart reseti (basit ama sağlıklı görevlerin işini de keser; farkı D5 ölçecek).
- **Sınırı:** Kalp atışı görevin döndüğünü gösterir, doğru hesap yaptığını göstermez. 3 ve 10 değerleri ilk tahmindir.

### K-020 · Kartın temel ayarları (CubeMX)
- **Saat 180 MHz:** Kartın en yüksek hızı; ST-LINK'in verdiği 8 MHz'lik saatten üretilir. Bedeli daha çok akım çekmesidir. Gerçek
  uyduda düşük hız daha uygun olabilir; ölçümler tek hızda yapıldığı için korumalı/korumasız karşılaştırmayı etkilemez.
- **IWDG yaklaşık 2 s:** 100 ms'lik denetim periyodundan belirgin uzun (K-019). IWDG'yi besleyen iç osilatör (LSI) hassas değildir:
  veri sayfasındaki 17-47 kHz aralığında süre yaklaşık 1,4 ile 3,8 s arasında değişir. D5'te gerçek değer ölçülecek.
- **IWDG görevlerden önce başlar:** Açılış sırasındaki takılmaları da yakalar. Başladıktan sonra reset'e kadar durdurulamaz.
- **Breakpoint'te IWDG de durur:** Yoksa hata ayıklarken kart resetlenirdi. Hata ayıklayıcı bağlı değilken etkisi yoktur.
- **Doğrulama hatası kesmeleri kapatır:** Standart `abort()` yalnızca hatalı görevi döngüye sokar, denetleyici IWDG'yi beslemeyi
  sürdürür ve kart hiç resetlenmezdi. Projenin kendi `abort()` fonksiyonu her şeyi durdurur, IWDG de kartı resetler.
- **HAL saati TIM6'da:** SysTick'i FreeRTOS kullanır, ikisi aynı sayacı paylaşmamalıdır.
- **RTC saati LSI:** Yalnızca reset'e dayanan yedek register'lar gerekiyor, saatin doğru işlemesi önemli değil.
- **FreeRTOS CubeMX'ten alınmaz:** `ucuncu_parti/` altında submodule olarak eklenir; sürümü ve ayarları proje tarafından belirlenir.

### K-021 · FreeRTOS kurulumu ve log
- **Sürüm:** FreeRTOS-Kernel V11.3.3, git submodule olarak. Sürüm repoda sabittir, kendiliğinden değişmez.
- **Dinamik bellek:** Çekirdeğin bellek yöneticisi derlemeye hiç katılmaz (K-010). Kart programında `malloc` bulunmadığı doğrulandı.
- **Denetimler:** Yığın taşması denetimi ve `configASSERT` açık. İkisi de `DogrulamaKaydi`'na düşer ve programı durdurur
  (taşma için geçersiz, bkz. K-051).
- **Süre ölçümü:** TIM5 mikrosaniye sayar. 71 dakikada bir başa döner; bu yüzden hep iki okumanın farkı kullanılır.
- **Log:** Görevler satırı kuyruğa bırakır, seri porta tek görev (`LogTask`) yazar. Seri port kilitlenmez, yavaş yazma diğer
  görevleri bekletmez. Bedeli yaklaşık 2,8 KB RAM. Kuyruk dolarsa satır atılır ve sayılır.

### K-022 · Görevlerin izlenmesi: öncelik, zaman aşımı, yeniden başlatma
- **Denetleyici en yüksek önceliktedir:** Sonsuz döngüye giren görev, önceliği kendinden düşük herkesi durdurur. Testte denetleyicinin
  önceliği düşürülünce kilitlenen görev hiç kurtarılamadı.
- **Yüksek öncelikli göreve kısa, düşük öncelikliye uzun zaman aşımı:** Kilitlenen görev altındaki görevleri de susturur. Alttakinin
  süresi, üsttekinin süresinden en az bir denetim periyodu (100 ms) uzun olmalıdır; yoksa suçsuz görev de yeniden başlatılır. Testte
  süre 1000 ms'den 120 ms'ye indirilince bu yanlış alarm görüldü.
- **Yeniden başlatma:** Görev silinir ve aynı statik bellekle baştan kurulur. Nesnenin üyeleri eski değerini korur; `calis()` durumunu
  kendisi sıfırlamalıdır.
- **Mutex kullanılmaz:** Silinen görevin tuttuğu mutex sonsuza dek kilitli kalırdı. Paylaşılan veri kritik bölgeyle korunur (K-018).
- **`LogTask` izlenmez:** Log yalnızca teşhis içindir, susması kartı resetlemeyi gerektirmez.
- **PC testi:** Aynı kod, FreeRTOS'un Windows uyarlamasıyla PC'de çalıştırılır. Üç hata denenir: sonsuz döngü, sonsuz bekleme, görevden
  dönme. Üçünde de algılama süresi, zaman aşımı + denetim periyodu sınırını aşmadı.
- **Sınırı:** Windows gerçek zamanlı değildir ve kartın kesmeleri yoktur. Süreler D5'te kartta ayrıca ölçülecek.

### K-023 · Reset nedeni ve kararlı çalışma
- **Bayrak sırası:** Çip, içeriden gelen her reset'te düğme bayrağını da yakar. Önce watchdog'a, en son düğmeye bakılır; yoksa her
  reset insan müdahalesi sayılır ve güvenli mod hiç devreye girmezdi.
- **Kararlı çalışma 60 s:** Hiçbir görev susmadan 60 s geçerse hızlı reset sayacı sıfırlanır. Süre son sorundan sayılır, açılıştan
  değil. 60 değeri ilk tahmindir; en uzun görev zaman aşımından (6 s) belirgin uzun seçildi.
- **Yazılım reseti hata sayılır:** Karta program yükleyen araç da varsayılan olarak böyle resetler. Bu yüzden `yukle` hedefi reset
  hattını kullanır (kartta doğrulanacak). Kart geliştirme sırasında güvenli moda girerse siyah reset düğmesi sayacı sıfırlar.
- **Güvenli moddan çıkış:** Mod, bir sonraki reset'e kadar sürer. Kararlı çalışma sayacı sıfırladığı için sonraki açılış normaldir.
- **Sınırı:** Yedek register'lar güç kesilince silinir. Boot sayacı, son güç açılışından beri olan açılışları sayar.

### K-024 · Hata enjektörü
- **Komutlar düz metin:** `hata dongu`, `hata bloke`, `hata hardfault`, `hata denetleyici`, `sayac sifirla`. Seri terminalden elle de
  yazılabilir (115200 baud, satır sonu Enter). Hedef, deneme görevi `Led`'dir.
- **Hata görevin içinde oluşur:** Sonsuz döngü ve deadlock, görevin döngüsündeki `HataNoktasi`'nda başlar. Dışarıdan askıya almak
  işlemciyi meşgul eden gerçek bir sonsuz döngüyü taklit etmezdi.
- **Uçuş derlemesinde kapalı:** `KUPUYDU_HATA_ENJEKSIYONU=OFF` ile enjektör görevi ve komut alma programa girmez (derlenip doğrulandı).
- **Zaman kartta ölçülür:** Hatanın başlangıcı, kurtarma ve görevin yeniden başlaması kendi zamanlarıyla log'a yazılır. Seri portun
  gecikmesi sonucu bozmaz. Kart resetlenince saat sıfırlandığı için reset süreleri bilgisayarda ölçülür.
- **Alma kesmeyle:** Baytlar 87 us arayla gelir, bir görev yetişemez. Kesme baytı FreeRTOS kuyruğuna koyar (K-031).
- **Sınırı:** Enjektör de işlemci ve bellek kullanır (yaklaşık 3,5 KB Flash, 1,1 KB RAM); D6 ölçümleri enjektör kapalıyken yapılmalıdır.

### K-025 · D5 ölçüm yöntemi
- **Sıra:** Her turda sonsuz döngü, HardFault, deadlock, denetleyicinin durması. Yazılım ve donanım kurtarması sırayla denendiği için
  aradaki kart reseti görevin yeniden başlatma hakkını (K-019) tazeler; görev denemeleri arasında 15 s beklemek gerekmez.
- **Hangi saat:** Görev kurtarma kartın saatiyle, kart reseti bilgisayarın saatiyle ölçülür. Reset'te kartın saati sıfırlanır.
- **Donanım ölçümünün payı:** Enjektör, satırı yazdıktan 50 ms sonra hatayı başlatır; betik bunu süreden çıkarır. Seri port ve
  işletim sistemi birkaç ms belirsizlik ekler, saniyelik sürelerde önemsizdir.
- **Güven aralığı:** 30/30 kurtarma "%100" demek değildir; %95 güvenle en az %89 demektir (Wilson). Raporda ikisi birlikte yazılır.
- **Sınırı:** Görev hatası hep kalp atışından hemen sonra başlar. Bu, algılama için en uzun sürenin ölçülmesi demektir; süreler
  birbirine çok yakın çıkacaktır.

### K-026 · I2C hattının paylaşılması
- **Karar:** INA3221 ve BMP180 aynı I2C hattındadır (I2C1: PB8 = SCL, PB9 = SDA, 100 kHz). Görevler hatta `PaylasilanI2c` üzerinden
  erişir: hattın sahibi olan görev kaydedilir, diğerleri uyuyarak en çok 50 ms sıra bekler.
- **Neden mutex değil:** Watchdog bir görevi aktarımın ortasında silerse mutex kilitli kalırdı (K-018). Burada yeniden başlayan görev
  kendini hâlâ sahip görür, hattı kurtarır ve sürdürür. PC'de gerçek FreeRTOS ile test edildi.
- **Neden kritik bölge değil:** Aktarım birkaç milisaniye sürer; kesmeler o kadar uzun kapatılamaz.
- **Hattın kurtarılması:** Yarım kalan okumada sensör veri hattını 0'da tutabilir ve kart reseti bunu düzeltmez. Hatta en çok 9 saat
  darbesi ve STOP işareti verilir, I2C birimi baştan kurulur. Her açılışta ve her zaman aşımından sonra yapılır.
- **100 kHz:** İki sensör de 400 kHz'i destekler, ama breadboard ve uzun kablolarda düşük hız daha güvenlidir.
- **Sınırı:** Silinen görev hiç geri gelmezse hat sahipli kalır. O durumda görev zaten kurtarılamamıştır ve kart resetlenir (K-019).
- **Kartta doğrulanacak:** Aktarım süresi ve kurtarmanın takılı bir hattı gerçekten açtığı.

### K-027 · Sensör okuma ve yüklerin bağlanması
- **LED'ler 3,3 V'tan beslenir, pin toprağa çeker:** Sıra 3,3 V, INA3221 IN+, IN-, direnç, LED, pin. Pin 0 olunca LED yanar.
- **Neden böyle:** Bazı INA3221 modüllerinde üç kanalın IN+ uçları kart üzerinde birbirine bağlıdır. LED'ler doğrudan pinden beslenseydi üç
  pin birbirine kısa devre olurdu. Bu sıra iki modül türünde de güvenlidir.
- **Ek kazanç:** Gerilim IN- ucunda ölçüldüğü için yük kapalıyken de besleme gerilimi okunur.
- **Ortalama:** INA3221 her değeri 16 ölçümün ortalamasıyla verir, BMP180 basıncı 8 örnekle ölçer. Tek gürültülü ölçüm mod kararını
  kolayca değiştiremez. Bedeli, güç değerlerinin yaklaşık 106 ms'de bir yenilenmesidir.
- **Kendiliğinden geri dönüş:** Bir okuma başarısız olursa sensör sonraki okumada yeniden tanınır ve ayarlanır. Kablosu çıkıp takılan
  sensör için kartı resetlemek gerekmez.
- **Hatalı veri:** Kimliği yanlış, kalibrasyonu geçersiz veya ölçüm aralığı dışında kalan BMP180 sonucu hata sayılır, kullanılmaz.
- **Kartta doğrulanacak:** INA3221 modülünün şönt değeri (R100 = 0,1 ohm varsayıldı), adresi (0x40 varsayıldı) ve IN+ uçları.

### K-028 · Güç modları ve batarya modeli
- **Yük atma sırası:** NORMAL'de üç yük açıktır. DUSUK_GUC'te ısıtıcı kapanır. GUVENLI'de faydalı yük de kapanır, yalnızca radyo kalır.
  Radyo hiç kapanmaz; kapansaydı uyduya bir daha komut gönderilemezdi.
- **Eşikler (batarya doluluğu):** %40'ın altında DUSUK_GUC, %20'nin altında GUVENLI. Çıkış eşikleri 10 puan yukarıdadır (%50 ve %30);
  bu fark (histerezis) modun eşik çevresinde titremesini önler. Değerler ilk tahmindir.
- **Batarya simüledir (D8):** Tüketim INA3221'den gerçek ölçümdür. Kapasite 1,8 J ve panel gücü 100 mW, 90 saniyelik yörüngede üç mod da
  görülsün diye seçildi. PC'de üç yörünge oynatıldı: her yörüngede dört geçiş var, titreme yok.
- **Karar saf fonksiyon:** Kopyaların kendi hafızası yoktur, hepsi ortak ve TMR ile korunan moddan başlar. Bozulan bir kopya sonraki turda
  kendiliğinden düzelir.
- **Komut yalnızca kısıtlar:** Yer istasyonu ve güvenli açılış, modun en az ne kadar kısıtlı olacağını belirler. Batarya boşken yük açtırmak
  mümkün değildir.
- **Belirsizlikte güvenli yön:** Akım ölçülemezse bütün yükler açık sayılır. Batarya kaydı kurtarılamazsa batarya boş, mod kaydı
  kurtarılamazsa mod GUVENLI sayılır.
- **Sınırı:** Kart resetlenince batarya dolu başlar, çünkü model RAM'dedir. Gerçek uyduda doluluk yeniden ölçülürdü.
- **Kartta doğrulanacak:** LED'lerin gerçek akımı. Yaklaşık 6 mA varsayıldı; farklı çıkarsa kapasite ve panel gücü ona göre değişir.

### K-029 · Görev TMR: üç güç görevi ve oylayıcı
- **Akış:** Oylayıcı 500 ms'de bir gücü bir kez ölçer ve aynı girdiyi üç kopyaya dağıtır. Kopyalar ayrı ayrı karar verip oyunu
  gönderir, çoğunluğun kararı uygulanır. Kopyalar ayrı ölçseydi, araya giren küçük farklar hata yokken uyuşmazlık üretirdi.
- **Oylar kuyrukla gelir ve tur numarası taşır.** Geç kalan oy yanlış tura sayılmaz. Kilitlenen kopya 100 ms beklenir, sonra karar
  kalan iki oyla verilir. Çoğunluk yoksa mod GUVENLI olur.
- **Bozuk kopyanın kurtarılması:** Kilitlenen kopyanın kalp atışı kesilir. Üst üste üç turda yanlış oy veren kopya da kalp atışını
  keser. İkisini de denetleyici yeniden başlatır; yeniden başlatma yetkisi tek yerde kalır.
- **Öncelikler:** Kopyalar 3, oylayıcı 4. Sonsuz döngüye giren kopya oylamayı durduramaz; diğer iki kopya onunla işlemciyi paylaşır.
  Zaman aşımları: oylayıcı 1200 ms, kopyalar 1500 ms (K-022).
- **Deney komutları (D4):** `hata girdi N` bir turluk girdiyi, `hata durum N` kopyanın durumunu bozar, `hata kopya N` kopyayı döngüye
  sokar. N: 1, 2 veya 3. Bozulan kopya bataryayı boş sanıp GUVENLI oyu verir. Bu yüzden deney NORMAL modda yapılır: mod zaten
  GUVENLI ise yanlış oy doğru oyla aynı olur ve hata görünmez.
- **PC sonucu:** Tek kopya hatalarının hiçbiri modu değiştirmedi, iki bozuk kopya da bir kez yeniden başlatıldı.
- **Sınırları:** Ölçüm ve oylayıcı tektir, onlardaki hata maskelenmez. İki kopya aynı yanlışı yaparsa yanlış karar çoğunluk olur;
  log yine "maskelendi" der, çünkü oylayıcı hangi tarafın doğru olduğunu bilemez. PC senaryosunda bu durum da gösterildi.

### K-030 · Faydalı yük ve telemetri kuyruğu
- **Yük iki koşulla açılır:** Yer komutu istemeli ve güç modu izin vermeli. GUVENLI modda komutla da açılamaz. İki koşula tek yerde,
  `GucYonetimi` içinde bakılır; LED ile ölçüm görevi bu yüzden ayrı düşmez.
- **Komut hatırlanır:** Güvenli mod bitince yük, komutla kapatılmadıysa kendiliğinden yeniden açılır. İstek TMR ile korunur, kaydı
  kurtarılamazsa yük kapalı sayılır.
- **Yük kapalıyken** sensöre dokunulmaz ve kayıt üretilmez. Görev kalp atışı vermeyi sürdürür; susması arıza sayılmasın.
- **Kuyruk dolarsa en eski kayıt atılır** (16 kayıt, yaklaşık 16 saniye) ve atılan sayılır. Bağlantı dönünce en güncel durum gider.
- **Sensör hatası da kayıttır:** Yer istasyonu "veri yok" ile "sensör arızalı" durumlarını ayırabilsin.
- **Sınırı:** BMP180 doğrudan 3,3 V'a bağlıdır. "Kapalı" yük, sensörün okunmaması ve yük LED'inin sönmesidir; sensörün kendi beslemesi
  kesilmez.

### K-031 · Haberleşme: paket biçimi ve seri portun paylaşılması
- **Çerçeve:** COBS ile kodlanmış paket, iki ucunda sıfır baytı. Alıcı yayının ortasında dinlemeye başlasa da ilk sıfırda hizalanır.
  Bütünlüğü CRC-16 denetler. Tek bit hatalarının ve eksik baytların hepsinin reddedildiği testle gösterildi.
- **Log ve telemetri aynı seri porttan gider,** çünkü kartta tek USB seri port var. Metinde sıfır baytı olmadığı için yer istasyonu
  ikisini ayırabilir. Elle yazılan enjektör komutları (K-024) da bu yüzden çalışmayı sürdürür.
- **Portu tek görev okur:** `HaberlesmeTask`. Paket dışındaki metni enjektöre aktarır.
- **Portun paylaşılması:** I2C'deki sahiplik kaydı (K-026) ortak bir sınıfa alındı, seri port da onu kullanır. Bir görev gönderimin
  ortasında silinirse HAL portu sonsuza dek meşgul sayardı; yeniden başlayan görev portu önce kurtarır.
- **Alma, stream buffer yerine kuyrukla:** Stream buffer, okurken silinen görevi hâlâ okuyor sayar ve yeniden başlayan görevin ilk
  okuması assert ile kartı resetlerdi. Bu görev watchdog altında olduğu için sorun gerçekti.
- **Komutlar uygulanmadan önce baştan sona denetlenir** ve her birine cevap paketi döner. Bozuk çerçeveye cevap verilmez, sayılır.
- **Kaybolan paket yeniden gönderilmez:** Yer istasyonu kaybı sıra numarasındaki boşluktan görür. Komut cevapsız kalırsa yer
  yeniden gönderebilir; bütün güç komutları iki kez uygulansa da sonuç aynıdır.
- **Sınırı:** Bu sürümde şifre ve kimlik doğrulama yoktu, komutu herkes gönderebilirdi. K-037 bunu kapattı.
- **Kartta doğrulanacak:** Gerçek hızda bayt kaybı olmadığı ve log ile telemetrinin birlikte porta sığdığı.

### K-032 · Yer istasyonunun çekirdeği
- **Paketleri ve log'u ayıran kod tektir:** Deney betikleri de (`kart.py`) onu kullanır. Log satırları olduğu gibi kaldığı için D5
  betiği telemetriden etkilenmez.
- **Cevap gelmezse komut en çok üç kez gönderilir.** Hata enjeksiyonu bunun dışındadır: cevap yolda kaybolduysa ikinci gönderim ikinci
  bir hata üretir ve deneyi bozardı.
- **Kayıp paket sayaçtaki boşluktan sayılır.** Kart reseti kayıp sayılmaz; sayacın üst yarısındaki dönemden anlaşılır (K-037).
  Sınırlama: numara başa dönmek üzereyken (son 1000 paket) gelen bir reset kayıp gibi görünür; reset anında kaybolan paketler ise sayılmaz.
- **Kart gönderimin ortasında resetlenirse** yarım paket, hat 50 ms susunca bırakılır; açılış satırları gecikmeden okunur.

### K-033 · D4 ve D8 ölçüm yöntemi
- **D4'te maskelendi demek:** Hatadan sonraki her turda karar NORMAL kaldı ve en az bir uyuşmazlık görüldü. Uyuşmazlık hiç çıkmazsa
  hata oluşmamış sayılır ve deneme başarısız olur.
- **Eksik tur başarısızlıktır:** Log'da bir tur bile kaybolursa kararın hep doğru kaldığı söylenemez.
- **Denemeler arası bekleme:** Aynı kopya 16 saniyeden önce yeniden bozulmaz. Yoksa üst üste yeniden başlatma hakkı biter ve kart
  resetlenirdi (K-019).
- **D8'in başarı ölçütü:** Her yörüngede tam dört geçiş olur: DUSUK_GUC, GUVENLI, DUSUK_GUC, NORMAL. Fazlası titreme, azı denenmemiş
  eşik demektir. Geçişler saniyede bir gelen paketten değil, 500 ms'lik her turun log'undan sayılır.
- **Yük atma ölçülen akımla doğrulanır:** 1 mA'in üstü açık sayılır.
- **LED akımına duyarlı:** 6 mA varsayımıyla GUVENLI moda gölgenin son saniyelerinde girilir. LED'ler daha az çekerse GUVENLI hiç
  görülmez, test kalır ve kapasite ile panel gücü ayarlanır (K-028).
- **D4'ün ek işlemci süresi D6'da ölçülür,** çünkü çevrim sayacı orada kurulacak. SAA ve yer istasyonu penceresi K-042'dedir.

### K-034 · mbedTLS'in sürümü ve ayarları
- **Sürüm:** mbedTLS 3.6.8 (LTS), git submodule olarak. Yalnızca gereken beş kaynak dosyası derlenir; TLS ve sertifika bölümleri projeye girmez.
- **Neden 4.x değil:** 4.x'te AES ve GCM'e yalnızca PSA arayüzünden erişilir; bu arayüz anahtar deposu ve rastgele sayı üreteci de ister.
  3.6'daki doğrudan GCM fonksiyonları tek anahtarlı bir uydu için yeterlidir.
- **Ayarlar** (`guvenlik/mbedtls_ayarlari.h`): AES-128 ve GCM açık, gerisi kapalı. GCM çözerken de AES'in şifreleme yönünü kullandığı için
  ters yön derlenmez.
- **AES tabloları Flash'tadır:** Kapalı bırakılsaydı ilk kullanımda RAM'de hesaplanırlardı. RAM'deki tabloda tek bir bit hatası, sonraki
  bütün paketleri bozardı.
- **Dinamik bellek yok:** Şifreleme fonksiyonları bağlanmış kart programında `malloc` ve `calloc` bulunmadığı doğrulandı (K-010).
- **Flash artışı (D6 için):** Hata ayıklama derlemesinde (`-O0`) 10.288 bayt (72.524'ten 82.812'ye), boyut için derlemede (`-Os`) 4.880 bayt
  (35.380'den 40.260'a). 512 KB'lık Flash'ın sırasıyla yaklaşık %2'si ve %1'i. RAM'de sabit yer tutmaz; her şifreleme nesnesi 520 bayttır.
- **Nasıl ölçüldü:** Aynı kart programı iki kez bağlandı; ikincisinde GCM'in kurma, şifreleme ve çözme fonksiyonları zorla eklendi. Henüz
  hiçbir görev şifreleme kullanmadığı için bugünkü kart programının boyutu değişmedi.
- **Sınırları:** AES tablolarına erişim süresi veriye bağlıdır; süre ölçerek anahtar bulmaya çalışan bir saldırı tehdit modelinin dışındadır.
  3.6 dalının desteği Mart 2027'ye kadar sözlüdür; proje sürdürülürse 4.1 LTS'e geçilmelidir.

### K-035 · `GuvenliKanal`: nonce ve anahtarın kullanımı
- **Nonce'taki cihaz kimliği gönderenindir:** Uydu ve yer istasyonu aynı anahtarı kullanır. Nonce'ta yalnızca sayaç olsaydı, iki tarafın
  sayacı aynı değere geldiğinde aynı nonce iki kez kullanılır ve GCM'in koruması çökerdi (K-006).
- **Anahtar tabloları RAM'de tutulmaz:** AES ve GCM tabloları (520 bayt) her pakette Flash'taki anahtardan yeniden hesaplanır, iş bitince
  silinir. Kalıcı dursalardı tek bir SEU, sonraki bütün paketleri yer istasyonunun çözemeyeceği hale getirirdi. Şimdi en çok o anki paket kaybolur.
- **Bedeli:** Her pakette ek hesap süresi (D6'da ölçülecek) ve çağıran görevin yığınında yaklaşık 600 bayt. Alt fonksiyonlarla birlikte
  `-O0` derlemede 1,3 KB'a yaklaşır; şifrelemeyi kullanacak görevin yığını buna göre ayarlanmalıdır.
- **Doğrulanmayan veri dışarı çıkmaz:** Etiket tutmazsa çıktı sıfırlanır. Dönüş kodu CRC hatasıyla aynıdır (`DUZELTILEMEDI`).
- **CRC'den farkı:** CRC'yi herkes yeniden hesaplayabilir, etiketi yalnızca anahtarı bilen üretebilir.
- **Doğrulama:** NIST'in resmi vektörlerinden projenin boylarına (128 bit anahtar, 96 bit nonce, 128 bit etiket) uyanların tamamı: 375
  şifreleme ve 375 çözme. Çözmede 196 vektörün etiketi bilerek yanlıştır, hepsi reddedildi. Vektörler `testler/birim/veri` altındadır. Ayrıca
  örnek bir paketin başlığında, şifreli yükünde, etiketinde ve anahtarında her bit tek tek çevrildi; 368 denemenin hepsi reddedildi.
- **Flash bedeli (D6 için):** Kütüphaneyle birlikte 11.404 bayt (`-O0`), 5.236 bayt (`-Os`).
- **Sınırı:** Sınıf, nonce'un tekrarlanıp tekrarlanmadığını denetlemez. Sayacın korunması K-036'da, eski paketin
  yeniden gönderilmesinin reddi ve anahtarın repoya girmeden saklanması K-037'de çözülmüştür.

### K-036 · Paket sayacı reset'ten sonra nasıl geri gitmez
- **Karar:** 64 bitlik sayacın üst yarısı dönem, alt yarısı o dönemdeki paket numarasıdır. Her açılış, Flash'ta bir kelime işaretleyerek yeni
  bir dönem açar. Çalışırken sayaç RAM'de TMR ile korunur.
- **Neden son sayaç kaydedilmiyor:** Her pakette kalıcı belleğe yazmak Flash'ı yıpratırdı. Dönem değişince sayaç zaten eskisinden büyük olur.
- **Neden RTC yedek register'ları değil:** Reset'e dayanırlar ama güç kesilince silinirler. Sayaç baştan başlar, aynı anahtarla eski
  nonce'lar yeniden kullanılır ve GCM'in koruması çökerdi (K-006).
- **Dönem sayı olarak yazılmaz:** Numara, işaretli son kelimenin sırasıdır. Bir kelime, bitlerinin çoğu 0 ise işaretli sayılır; Flash'taki tek
  bir bit hatası bu yüzden dönemi değiştiremez. PC'de 64 kelimelik defterin 2048 bitinin her biri ayrı ayrı çevrilerek denendi.
- **Sayaç RAM'de kurtarılamazsa** eski değer tahmin edilmez, yeni döneme geçilir. Sayaç ileri atlar, tekrarlanmaz.
- **Flash hiç silinmez:** Tek kelime yazmak mikrosaniyeler sürer. 128 KB'lık sektörü silmek ise 1-2 saniye alabilir, bu sırada işlemci durur
  ve IWDG kartı resetleyebilirdi (K-020).
- **Yeri:** Flash'ın son sektörü (7, 128 KB) linker betiğinde programdan ayrıldı; programa 384 KB kalır, bugün 75 KB kullanılıyor.
- **Sınırları:** 32.768 açılış sonra defter dolar ve şifreli paket gönderilemez (günde 10 reset ile yaklaşık 9 yıl). Çipin tamamı silinirse
  dönem 1'e döner, anahtar da değiştirilmelidir.
- **Bedeli (`-O0`):** 2.452 bayt Flash, 64 bayt RAM ve ayrılan sektör.
- **Kartta doğrulanacak:** Reset'te, güç kesilip gelince ve yeniden program yüklenince dönemin arttığı; sektör 7'nin kart geldiğinde boş olduğu.

### K-037 · Şifreli paketler, eski komutların reddi ve anahtarın saklanması
- **Paket biçimi (sürüm 2):** Başlıkta gönderenin kimliği ve 64 bitlik sayaç, sonda 16 baytlık etiket var (MIMARI §5). Şifreleme paket başına
  26 bayt ekler. Şifresiz sürüm 1 artık kabul edilmez; sayaç veya şifreleme çalışmazsa paket gönderilmez, açık yayına dönülmez.
- **CRC neden kaldı:** Etiket gürültüyü de yakalardı, ama o zaman bozuk hat ile saldırı ayırt edilemezdi. CRC'si yanlış paket "bozuk", CRC'si
  doğru ama etiketi yanlış paket "reddedilen" sayılır. Bedeli 2 bayttır.
- **Eski komutlar (replay):** Şifre, kaydedilip yeniden gönderilen geçerli bir komutu durdurmaz. Uydu, sayacı son kabul edilenden büyük
  olmayan komutu reddeder. Son sayaç TMR ile RAM'de durur ve reset'te kaybolur; bu yüzden her komut uydunun o anki dönemini (K-036) de
  taşır. Reset'ten önce kaydedilen komut yeni dönemde geçersizdir.
- **Yer istasyonu dönemi telemetriden öğrenir,** ilk telemetri gelmeden komut göndermez. Komut sayacı takvim saatidir (mikrosaniye);
  program yeniden açılınca da büyür, dosyada saklamak gerekmez.
- **Telemetrinin tekrarı:** Yer istasyonu her sayacı bir kez kabul eder. Sırası karışan paketler için 64 paketlik pencere vardır.
- **Reddedilen komuta cevap verilmez,** yalnızca sayılır ve sayı DURUM paketiyle yere bildirilir.
- **Anahtar repoda değildir:** Repo herkese açık. Anahtar proje kökündeki `uydu.key` dosyasındadır, `.gitignore` onu dışarıda bırakır.
  `anahtar_uret` komutu rastgele üretir. Yer istasyonu dosyayı okur; kart programına CMake, derleme klasöründe ürettiği bir başlıkla koyar.
  Dosya yoksa kart derlemesi durur: koda gömülü bir deneme anahtarı olsaydı fark edilmeden karta yüklenebilirdi. PC testleri anahtar istemez.
- **Anahtar kartta Flash'tadır,** RAM'e kopyalanmaz. `.elf` dosyası da anahtarı içerir, paylaşılmamalıdır.
- **Doğrulama:** C++ ve Python, projenin kodu kullanılmadan hesaplanan aynı iki pakete karşı denenir. Bir paketin türünde, kimliğinde,
  sayacında, yükünde ve etiketinde her bit çevrildi; 264 denemenin hepsi iki dilde de reddedildi. Tekrar, eski dönem, yanlış anahtar ve
  değiştirilmiş komut gerçek FreeRTOS üzerinde de denendi.
- **Alma belleği:** Şifreli paket en çok 99 bayttır, seri portun 80 baytlık alma kuyruğu buna yetmiyordu. Görev telemetri gönderirken gelen
  komutun sonu kaybolabilirdi. Kuyruk 200 bayta çıktı (en uzun iki çerçeve); paket yine uzarsa derleme durur.
- **Bedeli (`-O0`):** 15.408 bayt Flash (kütüphane dahil) ve 2.216 bayt RAM. RAM'in 2.048 baytı haberleşme görevinin 2 KB'tan 4 KB'a çıkan
  yığını, 120 baytı alma kuyruğudur. En derin çağrı zinciri yaklaşık 2,4 KB hesaplandı, eski yığın taşardı.
- **Sınırları:**
  - Enjektörün elle yazılan düz metin komutları (K-024) şifresizdir. Yalnızca deney derlemesinde vardır, uçuş derlemesinde yoktur.
  - PC'nin saati geri alınırsa uydu, kart resetlenene kadar komutları reddeder.
  - Yer istasyonu gördüğü sayaçları program kapanınca unutur; yeni açılan programa gerçek telemetriden önce eski kayıtlar gösterilebilir.
  - Kartı eline geçiren biri anahtarı Flash'tan okuyabilir. Yörüngedeki uydu için tehdit modelinin dışındadır.
- **Kartta doğrulanacak:** Gerçek hatta şifreli telemetri ve komutlar, haberleşme görevinin gerçek yığın kullanımı, paket başına süre (D6).

### K-038 · D7 ölçüm yöntemi: saldırı paketleri
- **Uyduya giden yön gerçek kartta denenir.** Her saldırı, uyduyu gölgeye almaya çalışan bir komuttur; başarılı olsaydı telemetride görünürdü.
- **Reddedildi demek:** Kartın "reddedilen" sayacı tam bir arttı, "bozuk" sayacı artmadı, cevap gelmedi ve uydu güneşte kaldı. Karta hiç
  ulaşmayan paket reddedilmiş sayılmaz, deneme başarısız olur.
- **Bütün saldırı paketlerinin CRC'si doğrudur.** Yanlış olsaydı şifreleme değil, hattaki gürültü denetimi sınanırdı.
- **Tek bit değiştirilir,** yeri rastgele seçilir (seed sabit). Sürüm baytına dokunulmaz: o paket başka biçim sayılır, etikete bakılmaz.
- **Kontrol paketi:** Aynı yoldan dokunulmamış komut da gönderilir ve kabul edilmesi beklenir. Bu olmasa "hepsi reddedildi" sonucu bozuk
  bir kablodan da çıkabilirdi.
- **Reset denemesi:** Kart gerçekten resetlenir, önceden kabul edilmiş komutlar yeni bir komuttan **önce** gönderilir. Sonra gönderilseydi
  onları dönem değil sayaç reddederdi ve dönem denetimi hiç sınanmamış olurdu. Sahte uyduyla yapılan denemede bu hata bulundu.
- **Yere inen yön:** Karttan gelen gerçek paketler bilgisayarda bozulup yer istasyonunun çekirdeğine verilir. Saldırıdan önce ve sonra gelen
  gerçek paketlerin kabul edildiği de denetlenir.
- **Betiğin kendisi de denendi:** Etiketi, sayacı veya dönemi denetlemeyen üç zayıf sahte uydunun üçünde de tam beklenen saldırılar yakalandı.
- **Sınırları:** Kanal gürültüsü (BER, G7) bu deneyde ölçülmez, ayrı deneydedir (K-050). Şifreleme süresi D6'dadır. Cevap süresine bilgisayarın ve USB'nin
  gecikmesi dahildir.

### K-039 · Karttaki ECC'li bellek ve tarama görevi
- **Karar:** Kartta 1024 kelimelik ECC'li bir bölge var. `BellekTaramaTask` 100 ms'de bir 11 kelimeye bakar, bölge yaklaşık 9,4 saniyede bir
  baştan sona taranır (K-017'deki sınır 10 saniye).
- **Neden sabit desen:** Uydunun gerçek verisi bu kadar yer tutmaz. Bölge, uydunun büyük veri belleğini temsil eder ve D2'nin ölçtüğü boydadır.
  İçeriği sıra numarasından hesaplanır; böylece deneyde hangi kelimenin yanlış olduğu kesin bilinir.
- **Kurtarılamayan kelime:** İki biti bozulan kelimeyi ECC düzeltemez. Görev kelimeyi verinin kaynağından yeniden yazar ve "kayıp" sayar.
  Yazılmasaydı kelime sonsuza dek bozuk kalırdı. Gerçek uyduda kaynak Flash'taki kopya veya yer istasyonu olurdu.
- **Tarama en düşük önceliktedir:** Birkaç yüz milisaniye gecikmesi zararsızdır. Zaman aşımı 7 saniyedir, üstündeki görevlerinkinden uzundur (K-022).
- **Denetleyicinin sınırı 8'den 12 göreve çıktı:** Tarama göreviyle izlenen görev sayısı 9 oldu. Sınır aşılsaydı kart açılışta dururdu.
- **Doğrulama:** Gerçek FreeRTOS üzerinde bir görev belleğe durmadan yazarken 4 tek bit ve 2 çift bit hatası üretildi. Dördü düzeltildi, ikisi kayıp
  sayılıp yeniden yazıldı, yazan görevin verisi bozulmadı.
- **Bedeli:** 9.520 bayt RAM (8.192 baytı bölgenin kendisi) ve 2.812 bayt Flash (`-O0`).
- **Sınırı:** 32 bitlik kelime 7 kontrol bitiyle 39 bittir ama hizalama yüzünden 64 bit yer kaplar.
- **Kartta doğrulanacak:** Taramanın işlemci yükü ve kritik bölgenin süresi (D6).

### K-040 · Bellek hatası enjeksiyonu (SEU ve MBU)
- **Komut:** `seu|mbu ecc|tmr ORAN [SEED]`. Oran dakikadaki ortalama hatadır, en çok 1200. Örnek: `seu ecc 60 42`. Seed yazılırsa dizi baştan
  başlar, yazılmazsa süren dizinin yalnızca hızı değişir. `seu ecc 0` durdurur.
- **Türler:** SEU tek bit, MBU aynı kelimede komşu iki bit çevirir. Her tür ve bölge için ayrı bir dizi vardır, dördü aynı anda sürebilir.
- **Bölgeler:** `ecc`, 1024 kelimenin veri ve kontrol bitleridir (39.936 bit). `tmr`, güç biriminin dört değişkeninin üçer kopyasıdır: mod, mod
  sınırı, yük isteği ve batarya enerjisi (168 bit). Bölgelerin oranı ayrı verilir; ortak oranda `tmr` bölgesine hata neredeyse hiç düşmezdi.
- **Aynı seed, aynı hatalar:** Zaman ve yer iki ayrı rastgele diziden gelir. SAA'da oran artınca hataların sırası ve yeri değişmez. Yalnızca tamsayı
  kullanılır, çünkü logaritma kartta ve PC'de farklı yuvarlanabilirdi. Dizinin başı Python'da ayrıca hesaplandı, aynı çıktı.
- **Log:** Her hata sıra numarası, yeri ve zamanıyla yazılır. Numara atlıyorsa log satırı kaybolmuştur.
- **Koruma sınıflarına kapı eklenmedi:** Bit doğrudan belleğe yazılır. Değişkenlerin yeri `friend` bildirimiyle öğrenilir; uçuş derlemesine tek bayt
  eklemez (derlenip doğrulandı).
- **Doğrulama:** Gerçek FreeRTOS üzerinde aynı seed ile iki koşu aynı hataları üretti ve log'daki her hata bellekte bulundu. 168 bitin her birine
  düşen SEU ve MBU, tek kopyada kaldığı için maskelendi.
- **Bedeli (`-O0`):** 5.520 bayt Flash ve 304 bayt RAM, yalnızca deney derlemesinde.
- **Sınırları:**
  - Hatanın zamanı 20 ms'lik adımlara yuvarlanır ve kartın yüküne göre biraz kayabilir. Sırası ve yeri kaymaz.
  - Kart resetlenirse dizi durur, bilgisayarın yeniden başlatması gerekir.
  - Görev yığınlarına, FreeRTOS'un kendi verisine ve paket sayacına hata verilmez. Sayaç geri gitseydi gerçek anahtarla aynı nonce yinelenebilirdi.

### K-041 · Korumalı ve korumasız derleme
- **Karar:** Üç CMake anahtarı var: `KUPUYDU_KORUMA_TMR`, `_ECC` ve `_WATCHDOG`. `stm32-korumali` ön ayarında üçü açık, `stm32-korumasiz`
  ön ayarında üçü kapalıdır. Tek bir mekanizmanın etkisi istenirse yalnızca onun anahtarı kapatılır.
- **Kapalıyken ne olur:** TMR'da yalnızca ilk kopya yazılıp okunur, güç kararını tek görev verir. ECC'de veri denetlenmeden okunur, tarama
  yapılmaz. Yazılım watchdog'unda susan görev yeniden başlatılmaz, donanım watchdog'u (IWDG) bütün kartı resetler.
- **Bellek yerleşimi aynı kalır:** Kullanılmayan kopyalar ve kontrol bitleri yerini korur. Aynı seed ile hatalar iki derlemede aynı baytlara düşer.
  Boş kopyaya düşen hata zararsızdır; korumasız sistem böylece yalnızca kendi kullandığı baytların payına düşen hatayı görür.
- **IWDG iki derlemede de açıktır:** Kapatılsaydı ilk kilitlenmede kart elle resetlenene kadar ölü kalır, bir saatlik koşu orada biterdi. Yani
  karşılaştırılan sistem bütünüyle korumasız değildir, sonuç korumalar aleyhine temkinlidir. Bu durum raporda belirtilecektir.
- **Ölçümler `Release` (`-Os`) ile yapılır:** `-O0` korumaların bedelini olduğundan yüksek gösterirdi. İki ön ayar da `Release`'dir, yalnızca
  anahtarları farklıdır. Günlük geliştirme `stm32` ile sürer.
- **Kart hangi derleme olduğunu söyler:** Açılışta `[acilis] koruma tmr 1, ecc 1, watchdog 1` yazar. Betik bunu okur; yanlış program
  yüklenmişse fark edilir.
- **Doğrulama:** Aynı test dosyası iki kez, korumalı ve korumasız derlenir. Aynı seed ile 2.000 tek bit hatasında korumalı bellek hiç yanlış değer
  vermedi, korumasızda veri bitine düşen her hata yanlış okundu. Gerçek FreeRTOS'ta girdisi bozulan güç görevi korumasız sistemi bir turluğuna
  yanlışlıkla güvenli moda soktu, korumalıda mod değişmedi.
- **Flash farkı:** Korumalar açıkken 47.668, kapalıyken 45.180 bayt (`-Os`).
- **Sınırı:** İki derlemenin RAM'i aynı görünür. Korumaların RAM bedeli derlemeleri karşılaştırarak değil, kopya ve kontrol bitlerinin boyundan
  bulunur (D6).
- **Kartta doğrulanacak:** `Release` derlemesi kartta henüz çalıştırılmadı.

### K-042 · Yörünge senaryosu
- **Çizelge:** 90 saniyelik yörüngede 0-30 gölge, 30-90 güneş, 48-60 SAA geçişi, 70-78 yer istasyonu penceresi. 1 saniye 1 dakikadır.
- **SAA ve pencerenin yeri temsilidir:** Gerçekte her turda değişir, bazı turlarda hiç yaşanmazlar. Pencere süresi 500 km dolayındaki yörüngeler
  için verilen yaklaşık 4-12 dakikanın içindedir. SAA'nın süresi ve oranı 10 kat artırması varsayımdır; raporda böyle belirtilecek veya kaynak gösterilecektir.
- **Hata oranları (SAA dışında, dakikada):** `seu ecc` 24, `mbu ecc` 1, `seu tmr` 12, `mbu tmr` 1. 24 hata, 39.936 bitte saniyede bit başına 10⁻⁵
  eder; D2'nin kullandığı oranlardan biridir. `tmr` bölgesi bit başına yaklaşık 120 kat daha çok hata alır, yoksa bir saatte neredeyse hiç
  vurulmazdı.
- **Dizi her yörüngede baştan kurulur:** Kart resetlenince enjektör durur ve o yörüngenin kalanı başka hatalar alır. Sonraki yörüngede korumalı ve
  korumasız kart yine aynı hataları alır. Her yörüngenin seed'i farklıdır.
- **Resetlenen kart güneşi ve radyasyonu unutur:** Oynatıcı bunu paketlerdeki dönem numarasından anlar ve durumu geri verir. D8'de ise reset
  deneyi durdurur.
- **Görüş penceresi yalnızca bilgisayardadır:** Kart telemetriyi hep gönderir. Pencere açılınca durum istenir; pencere dışındaki paketler, gerçek
  uydudan alınamayacakları bilinerek kaydedilir.
- **D8'de bellek hatası yoktur,** SAA ve pencere yalnızca kayda ve G8'e işlenir. Güç ölçümü hatalardan etkilenmemelidir.
- **Zamanında demek:** Komut, planlanan andan en çok 500 ms sonra yola çıktı. Senaryonun başından hesaplandığı için gecikmeler birikmez.
- **Kartta doğrulanacak:** Gerçek hatta komutların gecikmesi.

### K-043 · Ek yük ölçümü (D6)
- **Ayrı derleme:** `stm32-olcum-korumali` ve `stm32-olcum-korumasiz`. Hata enjektörü kapalı, ölçüm görevi açıktır; ölçüm görevinin kendisi
  bellek tablosuna katılmaz, işlemci yükünde "log ve deneme" grubundadır.
- **Süre:** Her işlem 1.000 kez, kesmeler kapalıyken, işlemcinin çevrim sayacıyla (DWT) ölçülür. Boş ölçümün çevrimi çıkarılır.
  AES-GCM ölçümü gerçek anahtarı kullanmaz: aynı nonce ile yeniden şifrelemek onun güvenliğini bozardı.
- **İşlemci yükü:** 30 saniyelik pencerelerde görev başına süre. Kesmelerin süresi, böldükleri göreve yazılır. Log satırları 115200 baud'da
  beklenerek gönderildiği için Log görevinin payı büyüktür; iki derlemede de olduğundan farkı bozmaz.
- **Bellek:** Flash kaynak dosyaya, RAM nesneye göre paylaştırılır. Ek yük, koruma olmasaydı gerekmeyecek kısımdır: güç biriminin üç
  kopyasının ikisi, ECC'li kelimenin 8 baytının 4'ü, oylayıcının tamamı. İki derlemenin RAM'i aynı olduğundan (K-041) aradaki farktan
  bulunamaz. TMR'lı küçük değişkenlerin fazladan birkaç on baytı sayılmaz.
- **Ek koruma ayrı modüldür:** Faz 8'in korumaları (K-051, K-052, K-053) grafikte "Ek koruma" adıyla durur ve hata toleransının toplamına
  katılır. RAM'i yığınların altındaki 128 baytlık bölgeler, güç biriminin MPU için hizalanması, aşırı akım kayıtları ve yığın izleyicidir.
  Denetleyici ve FreeRTOS gibi ortak dosyalara eklenen birkaç yüz baytlık kod o dosyaların modülünde kalır; Flash payı bu yüzden biraz az görünür.
- **RAM sınırı iki türlü okunur:** Karttaki RAM'e ve programın kalanına oran ayrı verilir. DEGERLENDIRME'deki %30, karttaki RAM içindir;
  ikinci oran bundan yüksektir ve raporda gizlenmez.
- **Akım:** Normal bağlantıda INA3221 yalnızca LED'lerin akımını görür, mikrodenetleyicininkini görmez. Bunun için karttaki JP6 (IDD)
  ölçüm noktasına, faydalı yük LED'inin yerine bağlanır.
- **Akımda büyük fark beklenmez:** İşi biten işlemci uyutulmuyor, boşta görevinde dönmeyi sürdürüyor. Akım bu yüzden işlemci yüküyle az
  değişir. Uykuya almak (WFI) gerçek uyduda ilk iyileştirme olurdu.
- **Commit kimliği:** `.vscode` değişiklikleri artık ölçümü `-dirty` yapmaz; editör ayarı ölçülen kodu etkilemez.
- **Kartta doğrulanacak:** Ölçüm derlemesinin çalışması ve INA3221'in JP6'dan okuduğu akım.

### K-044 · Bütünleşik kampanya (D9)
- **Hakem görevi:** Sessiz hatayı sistemin kendisi göremez; görseydi sessiz olmazdı. Doğru değerleri bilen ayrı bir görev saniyede bir ECC'li
  bölgeyi okur ve sessizce yanlış okunan kelimeyi sayar. Yalnızca hata enjeksiyonlu derlemede vardır.
- **Hakem korumaya yardım etmez:** Tek bit hatasını görür ama onarmaz, onarım taramanın işidir. Yalnızca sessiz yanlış kelimeyi sayıp yeniden
  yazar; yoksa korumasız bellek dolar ve sonraki hatalar aynı kelimede görünmezdi.
- **TMR'lı değişkenler hata anında sayılır:** Doğru değerleri sürekli değiştiği için sonradan denetlenemezler. Bit çevrilmeden önceki ve
  sonraki okuma karşılaştırılır: değer değiştiyse sessiz hata, çoğunluk kalmadıysa fark edilen kayıp, aynı kaldıysa maskelenen.
- **Korumasız yapıda üç kopyanın ikisi kullanılmaz:** Onlara düşen hata zararsızdır ve hiçbir sayıya girmez. Bu yüzden enjekte edilen hata,
  sonuçların toplamından fazladır.
- **Sistem hatası (G9):** Sessizce yanlış okunan veri ile kartın resetlenmesinin toplamı.
- **Kullanılabilirlik:** Uydunun durum bildirebildiği sürenin oranı. Durum paketi saniyede birdir; 2,5 saniyeyi aşan boşluk kesinti sayılır.
  Bozuk veriyle çalışan kart da "kullanılabilir" görünür, o yüzden korumasızda bu oran tek başına bir şey söylemez.
- **SEFI:** Dört yörüngede bir, seed'den gelen bir anda: Led görevinde döngü ve bekleme, üç güç kopyasında döngü ve HardFault. Türler eşit
  dağılır. Aralık 6 dakikadır; üç hızlı resette girilen güvenli mod (K-023) kampanyayı bozmaz.
- **HardFault iki yapıda da reset getirir.** Korumalı kartta reset sayısının sıfır olması beklenmez, beklenen bu türün sayısı kadardır.
- **Enjeksiyon sayıları tam eşit çıkmaz:** Resetlenen kart yörüngenin kalanında başka hatalar alır (K-042).
- **Koşu resetle başlar:** Sayaçlar ve batarya iki koşuda da aynı yerden başlar. Yarıda kalan koşu kaydedilir ama başarı ölçütünden geçmez.
- **Kartta doğrulanacak:** Hakemin işlemciye getirdiği yük ve bir saatlik iki koşu.

### K-045 · Arayüzün telemetri paneli
- **Grafikler matplotlib ile çizilir:** Rapor grafikleri de onunla üretiliyor, renkler ve görünüm ortak; yeni bağımlılık gelmez. Daha hızlı
  kütüphaneler (pyqtgraph) saniyede bir yenilenen dört grafik için gereksiz.
- **Yenileme pakete değil saate bağlı:** Pencere saniyede bir çizilir. Birikmiş paketler gelirse hepsi tek çizimde görünür.
- **Eski değer güncel gibi gösterilmez:** 2,5 saniye telemetri gelmezse (K-044'teki kesinti sınırı) mod göstergesi "VERİ YOK" olur, grafik
  çizgisi kopar. Sensör okunamadığında da çizgi kopar.
- **Zaman ekseni bilgisayarın saatidir:** Kartın saati resetle sıfırlanır, çizgi geriye dönerdi.
- **Sahte uydu testlerin içindedir:** Kartsız deneme `testler/` altındaki ayrı bir komutla açılır, asıl programda sahte veri seçeneği yoktur.
- **Kartta doğrulanacak:** Panelin gerçek telemetriyle çalışması.

### K-046 · Arayüzün hata tolerans paneli ve sayfaları
- **Sayaçlar log'dan okunur:** Durum paketinde bu sayılar yok, kart onları zaten log satırlarıyla bildiriyor. Paket biçimi ve kart programı
  değişmedi. Bedeli: log satırı şifreli değildir ve kablosuz bağlantıda (Faz 11) bu panel paketlerle beslenmelidir.
- **Satırları deney betiklerinin kodu tanır:** Panelde görünen sayı ile rapordaki sayı aynı tanımdan gelir.
- **TMR uyuşmazlığı iki kaynağın toplamıdır:** Güç kararındaki farklı veya eksik oylar (görev) ve üç kopyalı değişkenlerde maskelenen bit
  hataları (değişken). İkincisini hakem görevi bildirir, yani yalnızca hata enjeksiyonlu derlemede artar.
- **Başlangıç noktaları farklıdır:** ECC ve değişken sayılarını kart açılışından beri kendisi sayar. Oy uyuşmazlığı, kurtarma ve reset arayüz
  açıldıktan sonra sayılır. Kart resetlenince hiçbiri sıfırlanmaz.
- **Sayfalar menüden seçilir:** Dört faz adımının paneli tek ekrana sığmaz. Durum kartları ve bağlantı şeridi her sayfada görünür, çünkü hata
  enjekte ederken de uydunun hali görülmelidir.
- **Artan sayacın kartı 3 saniye renklenir:** Sunumda hangi korumanın çalıştığı görülsün diye.
- **Kartta doğrulanacak:** Sayaçların gerçek log satırlarıyla artması.

### K-047 · Arayüzden komut ve senaryo
- **Komutu okuyucu thread'i gönderir:** Portun tek sahibi odur (K-014). Pencere isteği bir kuyruğa koyar ve beklemeden döner; cevap sinyalle
  gelir. Cevap beklenirken pencere donmaz, gelen telemetri de kaybolmaz.
- **Komutlar yazılmaz, seçilir:** Kart bilmediği enjektör komutunu yalnızca log'a yazar. Seçim kutuları yanlış komutu baştan önler.
- **Bit sayısı türle birlikte seçilir:** Karttaki enjektör SEU'da 1, MBU'da 2 bit çevirir (K-040), başka sayı yoktur.
- **Senaryo 5.3'teki oynatıcıdır:** Aynı kod çalışır, yalnızca beklemeleri 0,2 saniyelik parçalara bölünür. Böylece senaryo sürerken de komut
  verilebilir, kart sussa da senaryo durdurulabilir.
- **Senaryo resetten sonra sürer:** Sunumda kart bilerek resetlenebilir. Durdurulan senaryo hataları kapatır ve uyduyu güneşe alır.
- **Ölçüm için kullanılmaz:** D8 ve D9 kendi betikleriyle yapılır, CSV'yi onlar yazar.
- **Kartta doğrulanacak:** Her düğmenin gerçek kartta kabul edilmesi.

### K-048 · Güvenlik sayfası ve değiştirilmiş paket denemesi
- **İki yön ayrı denenir:** Karta giden komutu kart, karttan gelen telemetriyi yer istasyonu reddeder. Ret sayaçları da ayrıdır.
- **Saldırgan araya girer:** Okuyucu ile seri port arasındaki `AradakiHat`, gerçek bir paketin şifreli yükünde tek bit değiştirir ve CRC'yi
  yeniden hesaplar (K-038). Anahtarı bilmez. İstenmedikçe baytları olduğu gibi geçirir.
- **Sahte telemetri hat sessizken eklenir:** Gerçek bir çerçevenin ortasına düşseydi onu bozar, kayıp paket sayılırdı.
- **"Reddedildi" kartın sayacından anlaşılır:** Bozuk komuttan önce ve sonra durum istenir. Ret sayacı tam bir artmalı, bozuk çerçeve sayacı
  artmamalıdır. Öyle değilse sonuç "belirsiz" yazılır; karta ulaşmayan paket reddedilmiş sayılmaz.
- **Denemenin kendisi de denendi:** Etiketi denetlemeyen zayıf sahte uyduda sonuç "KABUL EDİLDİ" çıkıyor.
- **Ret üç saniye ekranda kalır:** Kart saniyede bir geçerli paket gönderir, yoksa ret görülmeden silinirdi.
- **Nonce'un yalnızca sayacı gösterilir:** Gizli değildir, paketin başlığında açık gider. Üst yarısı kartın kaçıncı açılışı, alt yarısı paket
  numarasıdır (K-036).
- **Ölçüm için kullanılmaz:** Rapordaki sonuçlar D7'nin betiğinden gelir.
- **Kartta doğrulanacak:** Karta gönderilen bozuk komutun gerçek kartta reddedilmesi.

### K-049 · Gürültülü kanalın taklidi
- **Hat sarılır, çekirdek değişmez:** `GurultuluHat` seri portun yerine takılır. Çerçeve ayırma, CRC ve şifre çözme gerçek hattaki kodun
  aynısıdır; ölçülen, yer istasyonunun kendisidir.
- **Bitler birbirinden bağımsız bozulur:** Teorik `(1 − BER)^bit_sayısı` eğrisi bunu varsayar. Gerçek telsizde hatalar çoğu zaman öbek öbek
  gelir; bu fark raporun sınırlamalarına yazılır.
- **Sıradaki hatanın yeri çekilir:** Her bit için ayrı zar atmak yerine kaç sağlam bit geçeceği geometrik dağılımdan seçilir. Sonuç aynıdır,
  düşük BER'de çok daha hızlıdır.
- **Hatanın yeri hattın başından sayılır:** Seri porttan her okumada farklı sayıda bayt gelir. Aynı seed yine de aynı bitleri bozar.
- **Yalnızca yere inen yön bozulur:** G7 telemetrinin paket başarısını ölçer, karta giden komutlar olduğu gibi geçer.

### K-050 · D7 ölçüm yöntemi: BER taraması
- **Paketleri bilgisayar üretir:** Kanal zaten yazılımla taklit edildiği için kart gerekmez. Biçim, şifreleme ve çözme gerçek telemetrininkidir;
  anahtar deneye özeldir.
- **Yalnızca DURUM paketi gönderilir:** En uzun telemetri paketidir, yani gürültüden en çok o etkilenir. Tek boy, teorik eğrinin de tek olmasını
  sağlar. Hatta 640 bittir.
- **Bit sayısına sınır baytları da girer:** 640 bitin her biri tek tek bozularak denendi; hangisi bozulursa bozulsun o paket kaybolur, komşuları ulaşır.
- **Her paketin sonucu kaydedilir:** Kaç bitinin bozulduğu da yazılır. Böylece dokunulmamış paketin kaybolmadığı, bozulmuş paketin kabul
  edilmediği paket paket denetlenir.
- **Teoriyle uyuşma ölçütü:** Oran, teorik değerden şansa bağlı dalgalanmanın (standart sapma) dört katından az uzaklaşmalıdır.
- **Sınırları:** Log satırları hatta yoktur ve hatalar bağımsızdır (K-049). Bozuk paketi yeniden isteme veya düzeltme de yoktur; ölçülen,
  korumasız hattın kaybıdır.

### K-051 · Yığınını taşıran görevin kurtarılması
- **Karar:** Yığınını taşıran görev tek başına yeniden başlatılır. Bu yetmeyecekse kart eskisi gibi durur ve IWDG resetler.
- **Koruma bölgesi:** Her yığının altında 128 baytlık boş bir bölge durur. Küçük bir taşma komşu görevin belleğine değil oraya yazar; yoksa
  yalnızca taşan görevi başlatmak güvenli olmazdı. Bölgenin en alt 16 baytı bozulmuşsa taşma dışarı çıkmış sayılır ve kart resetlenir.
- **Denetleyici hemen uyandırılır:** FreeRTOS taşmayı görev değişiminde fark eder ve bir kanca çağırır. Kanca en öncelikli görev olan
  denetleyiciyi uyandırdığı için taşan görev bir daha çalışmadan silinir. 100 ms'lik denetim beklenseydi taşma bu sürede büyüyebilirdi.
- **Kart reseti gereken durumlar:** İzlenmeyen görevin (log, enjektör, hakem, ölçüm) veya denetleyicinin taşması, korumayı aşan taşma ve yazılım
  watchdog'u kapalı derleme. Üst üste üç denemeden sonra da IWDG beslenmez (K-019).
- **Kalan yığın telemetride:** Saniyede bir görev, adıyla birlikte ayrı bir pakette (YIGIN) bildirilir. Durum paketi büyütülmedi: boyu değişseydi
  D7 BER ölçümü (K-050) geçersiz kalırdı. Yer istasyonu konsolu yalnızca yığınının %10'undan azı kalan görevi gösterir, `--log` ile hepsini.
- **Deney komutu:** `hata tasma`, `Led` görevinin yığınının altına ve korumanın yarısına yazar. Derinliği bellidir, sonuç yinelenebilir.
- **Sınırları:** Denetim yalnızca görev değişiminde yapılır; o ana kadar korumayı aşan taşma komşuyu bozmuş olabilir. Büyük bir dizi korumanın
  üstünden atlayıp iz bırakmadan daha alta da yazabilir. Bunu yazılım göremez; bellek koruma birimi (K-052) yalnızca yazma kritik verilere
  veya programa denk gelirse görür.
- **Bedeli:** Görev başına 128 bayt RAM ve saniyede bir kısa paket. D6 bellek ölçümü (G6a) bu koddan önce alındı, yeniden ölçülmelidir.
- **Kartta doğrulanacak:** Kancanın gerçek görev değişiminde çalışması, `hata tasma` ile kurtarma süresi, görevlerin gerçek kalan yığını.

### K-052 · Bellek koruma birimi (MPU) ile salt okunur bölgeler
- **Karar:** Program ve güç biriminin bütün verileri yazmaya kapalı tutulur. Yasak yazma belleğe ulaşmaz, işlemci MemManage hatasına düşer ve
  yalnızca o görev yeniden başlatılır.
- **TMR varken neden?** TMR rastgele bit hatasını onarır. Bozuk bir pointer ise üç kopyayı birden ezebilir veya sınıfın kopyasız duran
  adreslerini değiştirebilir. MPU bu yazmayı baştan durdurur.
- **Korunan yerler:** 1) Flash'taki program. 2) Flash'ın 0 adresinden görünen kopyası; `nullptr`'a yazma böylece yakalanır. 3) `GucYonetimi`
  nesnesi (K-053 ile 256 baytlık bölge): mod, sınır, yük isteği, batarya ve ölçümler. Bu bölgeden komut da çalıştırılamaz.
- **Yazma kapısı kilittir:** Güç birimi verisini zaten kilit altında yazıyordu. Ona, alınınca bölgeyi açan ve bırakılınca kapatan bir kilit
  (`KorunanBellekKilidi`) verildi. Bölge yalnızca kesmeler kapalıyken açıktır.
- **Kurtarma mı, reset mi?** MemManage'ın önceliği bilerek en düşüktür. Kritik bölgede, bir kesmede veya görevler başlamadan oluşan ihlal bu
  yüzden HardFault'a yükselir ve kartı IWDG resetler: orada yarım kalmış ortak veri olabilir. İzlenmeyen görevin ihlalinde de kart resetlenir.
- **Paket sayacının dönemleri açık kalır:** Flash'ın son 128 KB'ına çalışırken yazılır (K-036). Yeri linker betiğinde değişirse koruma açılmaz ve
  açılış log'u bunu bildirir.
- **Korunmayan kritik veriler:** Paket sayacı ve görev sağlık kayıtları. İlki bozulursa yeni dönem açılır (K-036), ikincisi görevin gereksiz
  yeniden başlatılmasına yol açar; ikisi de güvenli yöndedir. Boot sayacı RAM'de değildir.
- **Denenmeyen seçenek:** Çalışan görevin yığın korumasını da MPU'ya vermek. Bölge her görev değişiminde taşınmalı ve yığınlar hizalanmalıydı;
  8.1'deki denetim yeterli görüldü.
- **Deney komutları:** `hata yaz kod` ve `hata yaz kritik`. `Led` görevi kelimeyi kendi değeriyle yazar: koruma çalışmıyorsa kart bozulmaz,
  log'a "yasak yazma engellenmedi" yazılır.
- **PC testi:** MPU'nun yerini Windows'un sayfa koruması tutar; yazmayı donanım gerçekten durdurur. Kilitsiz yazan bir metot da burada yakalanır:
  `guneseAl()`'ın kilidi silinince test kaldı.
- **Sınırları:** Okuma engellenmez. Koruma, ihlalden önce korunmayan belleğe yapılmış yazmaları göremez. Kilitliyken yapılan yanlış yazma da geçer.
- **Bedeli:** Her kilitlemede bölge açılıp kapanır; süresi ölçülmedi. D6 karşılaştırmasında MPU iki programda da açıktır, ek yükü o farkta görünmez.
- **Kartta doğrulanacak:** MPU ayarlarının kendisi, MemManage işleyicisi, iki komutla kurtarma süresi. Bunlar PC'de çalıştırılamaz.

### K-053 · Aşırı akım (latch-up) koruması
- **Karar:** Akımı 15 mA'yı aşan yükün gücü kesilir, 2 saniye beklenir, güç yeniden verilir. Her yük ayrı izlenir, diğerleri çalışmayı sürdürür.
- **Neden bekleyip açmak?** Latch-up kısa devre gibi davranır ve ancak güç kesilince geçer. Görevi yeniden başlatmak veya TMR bunu çözmez.
- **Eşik:** Bir LED kolu yaklaşık 6 mA çeker, INA3221 0,4 mA adımla ölçer. 15 mA normal akımın iki katından fazladır, gürültü bu eşiği aşmaz.
- **Hata geçmezse:** 10 saniyelik sorunsuz çalışma araya girmeden gelen üçüncü olaydan sonra bekleme 60 saniyeye çıkar. Yük tümden bırakılmaz;
  kısa devre de sürekli beslenmez.
- **Radyo da kesilir:** Güç modu radyoyu hiç kapatmaz (K-028), koruma ise kısa süre kapatır. Kilitlenmiş radyo zaten çalışmaz; yeniden açmak
  haberleşmeyi geri getirmenin tek yoludur.
- **Oylamanın dışında:** Üç güç kopyası yalnızca modu seçer. Akım tek sensörden gelir, üç kez karşılaştırmak yeni bilgi vermezdi. Korumanın
  sayaçları üç kopyalı değildir ama MPU bölgesindedir (K-052). Bozulan sayaç yükü en çok bir bekleme süresi yanlış durumda tutar.
- **Ölçüm yoksa yük kesilmez:** Sensör arızası bütün yükleri kapatmamalıdır. Kesik yükün bekleme süresi ölçümsüz de işler.
- **Telemetri:** Yeni paket YUK_KORUMASI: üç yükün kesik olup olmadığı, olay sayısı ve son olayın akımı. Yalnızca değişince gönderilir. Durum
  paketi K-051'deki nedenle büyütülmedi.
- **Deney komutu:** `hata akim N` (1 radyo, 2 ısıtıcı, 3 faydalı yük). Sensörün okuduğu akıma 40 mA eklenir ve yükün gücü kesilene kadar sürer.
  Gerçek kısa devre yapılmaz; yükü açıp kapatan pinler ve LED ise gerçektir.
- **Vazgeçilen:** INA3221'in donanım uyarı ucu (CRITICAL). Daha hızlı haber verirdi ama ek kablo ister ve yazılımla taklit edilemezdi.
- **Sınırları:** Akım 500 ms'de bir okunur; gerçek uyduda mikrosaniyelerle kesen akım sınırlayıcılı güç anahtarı gerekir. İşlemcinin kendi
  latch-up'ı kapsam dışıdır: kartın beslemesini kendi yazılımı kesemez.
- **Kartta doğrulanacak:** Yüklerin gerçek akımı, eşik payı, LED'in sönüp yanması, algılama süresi.

### K-054 · Arayüzdeki "Ek Koruma" kartı
- **Yeri:** Hata Toleransı sayfası, sayaçlar ile grafiklerin arası. Faz 8'in üç koruması tek kartta durur.
- **İki kaynak:** Kalan yığın ve yük durumu telemetri paketlerinden okunur. Yığın taşması ve yasak yazma, öteki kurtarma sayaçları gibi
  log satırlarından sayılır (K-046); arayüz açılmadan önceki olaylar görünmez.
- **Yığınlar azdan çoğa sıralıdır:** Taşmaya en yakın görev başta görünür. Kart saniyede bir görevi bildirdiği için liste birkaç saniyede dolar.
- **Yeniden açılma anı uydu saatiyledir:** Üstteki "Uydu saati" kartıyla karşılaştırılabilir. Paket saniyede bir gittiği için bir saniyeye
  kadar geç görünür.
- **Reset:** Uydu saatinin geri gitmesinden anlaşılır. Yükler açılmış sayılır, olay sayısı silinmez.
