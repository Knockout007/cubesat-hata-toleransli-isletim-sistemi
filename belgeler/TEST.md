# Test

> Test katmanlarını, testlerin nasıl çalıştırılacağını ve her fazın geçme ölçütünü tanımlar.
> Bir faz, bu belgedeki testi geçmeden tamamlanmış sayılmaz; test edilmemiş kod `main` branch'ine girmez.

## Test katmanları

| Katman | Nerede | Araç | Ne test eder |
|--------|--------|------|--------------|
| Birim | PC | GoogleTest + CTest | Tek sınıfın doğruluğu (TMR, ECC, CRC, paket) |
| Simülasyon | PC | C++ simülatör + Python grafik | İstatistiksel davranış (D1, D2, D3) |
| Entegrasyon (HIL) | Kart + PC | Python (`pyserial`, `cryptography`) | Gerçek zamanlama, watchdog, güç, telemetri |

**HIL** (Hardware-in-the-loop): Kart gerçek kodu çalıştırır; PC hem yer istasyonu hem de sonuçları denetleyen test düzeneği olur.
TMR üç kopyalı oylamayı, ECC hata düzeltme kodunu, CRC bozulmayı algılayan kontrol toplamını ifade eder.

## Birim testleri çalıştırma

VS Code'da: alt çubukta CMake ön ayarı olarak `masaustu-test` seçilir, sonra **Build** ve **Test** düğmeleri kullanılır.
Komut satırından (proje kökünde):

```bash
cmake --preset masaustu-test
cmake --build --preset masaustu-test
ctest --preset masaustu-test
```

## Masaüstü simülatörü (D1, D2, D3)

Deneyler hızlı derlemeyle, proje kökünden çalıştırılır ve `olcumler/ham/` altına CSV yazar. Tamamı yarım dakikadan kısa sürer.

```bash
cmake --preset simulasyon
cmake --build --preset simulasyon
./build/simulasyon/kupuydu_simulator
```

Tek deney için `d1`, `d2` veya `d3`, farklı seed için ikinci parametre verilir (ör. `kupuydu_simulator d2 42`; seed, rastgele dizinin başlangıç değeridir).
Ölçüm, kod commit edildikten **sonra** alınır. Aksi halde CSV'deki commit kimliğinin sonunda `-dirty` yazar.

## Grafikler

Rapor grafikleri ham veriden, proje kökünden tek komutla üretilir (yalnızca biri için sonuna `G2` gibi kodu yazılır).
İkinci komut betiklerin kendi testleridir. Gerekenler: `numpy` ve `matplotlib` (`araclar/requirements.txt`).

```bash
python -m araclar.analiz
python -m unittest discover -s testler/analiz
```

## Yer istasyonu

Kart gerekmez; seri portun yerine sahtesi takılır. Beklenen paket baytları karttaki C++ testlerindekilerle aynıdır.

```bash
python -m unittest discover -s testler/yer_istasyonu
```

Arayüz kart olmadan sahte uyduyla açılabilir. Sahte uydu Komutlar sayfasından yönetilir; en hızlısı yörünge
senaryosunu başlatmaktır. Değerleri uydurmadır.

```bash
python -m testler.yer_istasyonu.sahte_arayuz
```

## Faz testleri

| Faz | Faz testi | Geçme ölçütü |
|-----|-----------|--------------|
| 0 | Birim testleri | `100% tests passed` |
| 1 | Birim testleri + `araclar/analiz` ile G1, G2, G3 | Tüm testler yeşil, D1 başarı ölçütleri sağlandı |
| 2 | `testler/entegrasyon/faz2_watchdog.py` | D5: tüm denemelerde kurtarma |
| 3 | `testler/entegrasyon/faz3_alt_sistemler.py` | D4 maskeleme %100, D8 mod geçişleri doğru |
| 4 | `testler/entegrasyon/faz4_guvenlik.py` | T2: tüm saldırılar reddedildi |
| 5 | `testler/entegrasyon/faz5_kampanya.py` | DEGERLENDIRME §6'daki tüm grafikler üretildi |
| 7 | `testler/entegrasyon/faz7_arayuz.py` | Demo akışının 11 adımı da ekranda beklenen sonucu verdi |
| 9 | `testler/entegrasyon/faz9_kanal.py` | D7 BER taraması: paket başarısı teoriyle uyuşuyor, yanlış veri kabul edilmiyor |

Faz 8'in betiği, kart geldiğinde 8.5 adımında yazılacaktır.

### Faz 2 testi (D5)

Kart takılı ve program yüklüyken proje kökünden çalıştırılır. Dört hata türünü 30'ar kez dener ve `olcumler/ham/d5_watchdog.csv`
yazar; yaklaşık 7 dakika sürer. Önce kod commit edilir ve o halinden derlenip karta yüklenir. Açık seri terminal kapatılır.

```bash
python -m testler.entegrasyon.faz2_watchdog --tur 2   # önce kısa deneme
python -m testler.entegrasyon.faz2_watchdog
python -m araclar.analiz G5
```

### Faz 3 testi (D4 ve D8)

Hazırlığı Faz 2 testiyle aynıdır; ayrıca sensörler ve üç yük LED'i bağlı olmalıdır (KURULUM). D4 üç hata türünü her kopyada 10'ar kez
dener, D8 90 saniyelik yörüngeyi üç kez oynatır.

```bash
python -m testler.entegrasyon.faz3_alt_sistemler --tur 1 --yorunge 1   # önce kısa deneme
python -m testler.entegrasyon.faz3_alt_sistemler
python -m araclar.analiz G4 G8
```

Sonuçlar `olcumler/ham` altındaki `d4_gorev_tmr.csv`, `d4_oylar.csv` ve `d8_yorunge.csv` dosyalarına yazılır. Yalnızca birini
çalıştırmak için `--yalniz d4` veya `--yalniz d8` eklenir.

### Faz 4 testi (D7)

Hazırlığı Faz 2 testiyle aynıdır; sensörler bağlı olmasa da çalışır. Karttaki program bu bilgisayardaki `uydu.key` ile derlenmiş olmalıdır.
Yedi saldırı türünü iki yönde 100'er kez dener ve kartı bir kez resetler; birkaç dakika sürmesi beklenir.

```bash
python -m testler.entegrasyon.faz4_guvenlik --deneme 5   # önce kısa deneme
python -m testler.entegrasyon.faz4_guvenlik
python -m araclar.analiz T2
```

Sonuçlar `olcumler/ham` altındaki `d7_saldirilar.csv` ve `d7_hat.csv` dosyalarına yazılır. Kısa deneme bir dakikadan sık yinelenmemelidir: üst üste
üç hızlı reset kartı güvenli moda alır (K-023).

### Faz 9 testi (D7, BER taraması)

Kart gerekmez. Beş gürültü düzeyinin her birinde 1.000 telemetri paketi gönderir; birkaç saniye sürer.

```bash
python -m testler.entegrasyon.faz9_kanal
python -m araclar.analiz G7
```

Her paketin sonucu `olcumler/ham/d7_ber_taramasi.csv` dosyasına yazılır.

### Ek yük ölçümü (D6)

Bellek ölçümü kart istemez, iki programı kendisi derler:

```bash
python -m testler.entegrasyon.faz5_ek_yuk bellek
python -m araclar.analiz G6a
```

Süre ve işlemci yükü için iki program sırayla yüklenir, her birinden sonra betik çalıştırılır (yaklaşık iki dakika):

```bash
cmake --build --preset stm32-olcum-korumali --target yukle
python -m testler.entegrasyon.faz5_ek_yuk kart
cmake --build --preset stm32-olcum-korumasiz --target yukle
python -m testler.entegrasyon.faz5_ek_yuk kart
python -m araclar.analiz G6b T1
```

Akım en sona bırakılır, çünkü kablo değişir. Kartın USB'si çekiliyken JP6 jumper'ı çıkarılır; INA3221'in 3. kanalındaki LED sökülür,
kanalın IN+ ve IN- uçları JP6'nın iki pinine bağlanır. Her iki programla `faz5_ek_yuk akim` çalıştırılır. Bitince jumper yerine takılır.

### Faz 5 testi (D9)

Hazırlığı Faz 3 testiyle aynıdır. İki program sırayla yüklenir ve her biriyle bir saatlik koşu yapılır. Bu sırada bilgisayar uykuya geçmemeli,
USB kablosu çıkmamalıdır. Betik kartı kendisi resetler ve hangi programın yüklü olduğunu karttan öğrenir.

```bash
cmake --build --preset stm32-korumasiz --target yukle
python -m testler.entegrasyon.faz5_kampanya --yorunge 2   # önce üç dakikalık deneme
python -m testler.entegrasyon.faz5_kampanya
cmake --build --preset stm32-korumali --target yukle
python -m testler.entegrasyon.faz5_kampanya
python -m araclar.analiz G9 T3
```

Sonuçlar `olcumler/ham` altındaki `d9_ozet_*.csv` ve `d9_zaman_*.csv` dosyalarına yazılır; deneme koşusunun dosyalarını asıl koşu ezer. İki
koşunun commit'i, seed'i veya süresi farklıysa betik geçmez.

### Faz 7 testi ve demo provası

Arayüzü açar, sunumdaki düğmelere sırayla kendisi basar ve her adımın sonucunu ekrandan okur; yaklaşık iki dakika sürer. Bir adım süresinde
olmazsa durur ve `KALDI` yazar. Kartta hata enjeksiyonlu program yüklü, sensörler bağlı olmalıdır. Bir dakikadan sık yinelenmez: üst üste üç
hızlı reset kartı güvenli moda alır (K-023).

```bash
python -m testler.entegrasyon.faz7_arayuz --sahte   # kart olmadan
python -m testler.entegrasyon.faz7_arayuz
```

Sunumda aynı akış elle oynatılır:

| Sıra | Sayfa | Yapılan | Görülen |
|------|-------|---------|---------|
| 1 | Telemetri | Arayüz açılır | Akım, gerilim, batarya ve sıcaklık akıyor |
| 2 | Komutlar | Güç modu: Güvenli, sonra Normal | Mod kartının yazısı ve rengi değişiyor |
| 3 | Komutlar | Yörünge senaryosu: Başlat | Uydu gölgeye giriyor, bellek hataları başlıyor |
| 4 | Hata Toleransı | Beklenir | ECC ve TMR sayaçları artıyor |
| 5 | Komutlar | Görev hatası: Güç kopyası kilitlenir | Watchdog kurtarma bir artıyor |
| 6 | Komutlar | Görev hatası: HardFault | Reset bir artıyor, telemetri ve senaryo sürüyor |
| 7 | Güvenlik | Karta gönder, Yer istasyonuna gönder | İki deneme de "reddedildi" |
| 8 | Komutlar | Senaryonun bitmesi beklenir | "Tamamlandı" |

### Yörünge senaryosu (5.3)

Kart takılıyken bir yörüngeyi (90 saniye) oynatır, her komutun gecikmesini ve kartın yazdığı bellek hatalarını sayar.

```bash
python -m araclar.senaryo.oynatici
```

## Test yazma kuralları

- Her test **tek bir davranışı** kontrol eder ve adı bu davranışı anlatır.
- Testin düzeni **Hazırla → Çalıştır → Doğrula** biçimindedir (Arrange-Act-Assert).
- Rastgelelik kullanan testler sabit seed kullanır. *Neden:* Başarısız bir test yeniden çalıştırıldığında aynı sonucu vermelidir.
