# Sözlük

> Projede geçen terimler, sıfırdan başlayan biri için. Yeni bir terimle karşılaştıkça buraya ekle.

| Terim | Açılımı | Kısaca |
|-------|---------|--------|
| **LEO** | Low Earth Orbit | Alçak Dünya yörüngesi, ~400–1000 km. Bir tur ~90 dakika. |
| **CubeSat (Küp Uydu)** | — | 10×10×10 cm birimlerden (1U) oluşan küçük uydu standardı. |
| **SEU** | Single Event Upset | Yüklü bir parçacığın bellekte tek bir biti çevirmesi. Kalıcı hasar değil, "yumuşak hata". |
| **MBU** | Multiple Bit Upset | Tek parçacığın birden fazla biti çevirmesi. |
| **SEFI** | Single Event Functional Interrupt | İşlemcinin veya bir çevre biriminin kilitlenmesi. |
| **SEL** | Single Event Latch-up | Aşırı akım çeken kısa devre benzeri durum. Güç kesilmeden geçmez. |
| **SAA** | South Atlantic Anomaly | Güney Atlantik üzerinde radyasyonun yoğun olduğu bölge. LEO uyduları burada daha çok hata görür. |
| **SDC** | Silent Data Corruption | Sessiz veri bozulması: hata oldu ama kimse fark etmedi. En tehlikelisi. |
| **TMR** | Triple Modular Redundancy | Aynı şeyi üç kez tut/hesapla, çoğunluğu (2'ye 1) doğru kabul et. |
| **Oylayıcı (Voter)** | — | TMR'da üç sonucu karşılaştırıp çoğunluğu seçen birim. |
| **ECC** | Error Correcting Code | Veriye ek kontrol bitleri ekleyip hataları algılayan/düzelten kod. |
| **Hamming kodu** | — | Klasik bir ECC. Kontrol bitleri, hatalı bitin konumunu gösterir. |
| **SECDED** | Single Error Correction, Double Error Detection | Tek bit hatasını düzelt, çift bit hatasını algıla. |
| **Scrubbing** | — | Belleği düzenli olarak okuyup ECC ile düzeltip geri yazmak. Hataların birikmesini önler. |
| **Watchdog** | — | "Ölü adam anahtarı". Yazılım belirli sürede onu beslemezse sistemi resetler. |
| **IWDG** | Independent Watchdog | STM32'nin kendi saatiyle çalışan donanım watchdog'u. Yazılım çökse bile çalışır. |
| **Kalp atışı (Heartbeat)** | — | Görevin "hâlâ yaşıyorum" sinyali. |
| **RTOS** | Real-Time Operating System | Görevleri öncelik ve zamana göre çalıştıran küçük işletim sistemi. Bizde FreeRTOS. |
| **Task** | — | FreeRTOS'ta bağımsız çalışan iş parçacığı. C#'taki `Thread`'e benzer. |
| **ISR** | Interrupt Service Routine | Donanım kesmesi geldiğinde çalışan kısa fonksiyon. |
| **HAL** | Hardware Abstraction Layer | ST'nin donanım register'larını saran C kütüphanesi. |
| **HIL** | Hardware-in-the-loop | Gerçek donanımın PC'deki test düzeneğine bağlı olarak test edilmesi. |
| **SWIFI** | Software-Implemented Fault Injection | Hataları yazılımla bit çevirerek taklit etmek. |
| **AES-GCM** | Advanced Encryption Standard – Galois/Counter Mode | Hem şifreleyen hem de bütünlüğü doğrulayan şifreleme modu. |
| **Nonce** | Number used once | Her pakette bir kez kullanılan sayı. Aynı anahtarla tekrar kullanılırsa GCM'in güvenliği çöker. |
| **Replay saldırısı** | — | Eski geçerli bir paketi kaydedip tekrar göndermek. Sayaçla engellenir. |
| **AAD** | Additional Authenticated Data | GCM'de şifrelenmeyen ama değiştirilemeyen ek veri (paket başlığı). |
| **COBS** | Consistent Overhead Byte Stuffing | Seri hatta paket sınırlarını belirlemek için kullanılan kodlama. |
| **CRC** | Cyclic Redundancy Check | Veri bozulmasını algılayan (düzeltmeyen) kontrol toplamı. |
| **BER** | Bit Error Rate | Kanalda bit hatası oranı. |
| **SoC** | State of Charge | Bataryanın doluluk yüzdesi. |
| **Load shedding (yük atma)** | — | Güç azaldığında önemsiz yükleri kapatmak. |
| **DWT** | Data Watchpoint and Trace | Cortex-M içindeki çevrim sayacı. Çok hassas süre ölçümü için. |
| **Monte Carlo** | — | Rastgele denemeleri çok kez tekrarlayarak olasılık tahmin etme yöntemi. |
| **İş parçacığı (Thread)** | — | Aynı program içinde paralel çalışan akış. Yer istasyonunda seri portu arka planda okumak için. |
| **Kuyruk (Queue)** | — | Bir tarafın veri koyup diğer tarafın sırayla aldığı yapı. Thread'ler arasında güvenli veri aktarımı sağlar. |
| **Seri port (COM port)** | — | Kart ile PC arasındaki USB üzerinden çalışan veri hattı. Windows'ta `COM3` gibi görünür. |
| **Telemetri** | — | Uydunun yere gönderdiği durum raporu: güç, sıcaklık, hata sayaçları vb. |
| **Yer istasyonu** | — | Uydudan telemetri alan ve ona komut gönderen sistem. Bizde PC'deki Python programı. |
