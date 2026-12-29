# Kod Standardı

> Bu standart, kodu sonradan inceleyen kişinin neyin neden yapıldığını anlayabilmesini ve gömülü sistemin öngörülebilir
> davranmasını amaçlar. Kuralların yanında kısa gerekçeleri verilmiştir.

---

## 1. Dil ve derleyici ayarları

- **C++17**, gömülü alt küme. Derleyici bayrakları: `-fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Werror`.
- FreeRTOS ve STM32 HAL **C** olarak kalır; ince C++ sınıflarıyla sarılır (`kaynak/rtos/`, `kaynak/platform/`).

| Kullanılmaz | Neden | Yerine |
|-------------|-------|--------|
| `throw` / `try` / `catch` | Kod boyutunu büyütür, çalışma süresi öngörülemez olur | `Sonuc` dönüş kodu (§6) |
| `new`, `delete`, `malloc` (başlangıçtan sonra) | Bellek parçalanır, uzun görevde sonunda tükenir | Statik nesneler, `std::array`, FreeRTOS `...Static` API'leri |
| `dynamic_cast`, `typeid` (RTTI) | Ek bellek ister | Sanal fonksiyonlar, tasarımla çözmek |
| `std::string`, `std::vector`, `std::map`, `iostream` | Arka planda dinamik bellek kullanır | `std::array`, sabit boyutlu buffer'lar |
| Özyineleme (recursion) | Yığın (stack) kullanımı önceden hesaplanamaz | Döngü |
| `#define` ile sabit | Türü yoktur, hata ayıklayıcıda görünmez | `constexpr` |

**Nesne ömrü:** C++'ta kullanılmayan belleği kendiliğinden toplayan bir mekanizma (garbage collector) yoktur; nesnenin ömründen onu
oluşturan kod sorumludur. Bunu kolaylaştırmak için büyük nesneler **program başında bir kez, statik olarak** oluşturulur.

---

## 2. İsimlendirme

**İsimler Türkçedir ve yalnızca ASCII harflerle yazılır:** `ç→c, ğ→g, ı→i, ö→o, ş→s, ü→u`.
*Neden:* Derleyici UTF-8 isimleri kabul etse de linker haritası, hata ayıklayıcı ve bazı araçlar bu isimleri doğru göstermez.
Yorumlar ve belgeler tam Türkçe karakterli yazılır (dosyalar UTF-8).

| Öğe | Kural | Örnek |
|-----|-------|-------|
| Klasör ve dosya | `kucuk_harf_alt_cizgi` | `hata_tolerans/tmr_degisken.hpp` |
| Sınıf, struct, enum | `PascalCase` | `GucYonetimi`, `TmrDegisken`, `enum class GucModu` |
| Arayüz (saf sanal sınıf) | `I` + `PascalCase` | `ISensor`, `IUart` |
| Metot ve fonksiyon | `camelCase` | `oku()`, `modDegistir()` |
| Yerel değişken, parametre | `camelCase` | `olculenAkim` |
| Üye değişken | `m_` + `camelCase` | `m_kopyalar` |
| Sabit (`constexpr`), enum değeri | `BUYUK_HARF` | `MAKS_GOREV_SAYISI`, `GucModu::DUSUK_GUC` |
| Namespace | `kucuk_harf` | `kupuydu::hata_tolerans` |
| Birim içeren değişken | Sona birim eki | `zamanAsimiMs`, `gerilimMv`, `akimMa` |

### Yerelleştirilmeyen terimler

Yerleşik İngilizce terimler, çevirileri anlaşılırlığı azalttığı için olduğu gibi kullanılır:
`task, driver, buffer, watchdog, mutex, queue, callback, ISR, log, scrub, hash, nonce, payload` (ama "faydalı yük"
klasör adında kalır), `HAL, GPIO, UART, I2C, SPI, DMA, TMR, ECC, CRC`.
Örnek: `GucTask`, `UartDriver`, `RingBuffer`, `TaskDenetleyici`.

---

## 3. Dosya başlığı (docstring) — her dosyada zorunlu

Her `.hpp` ve `.cpp` dosyası Doxygen uyumlu bir başlıkla başlar. *Neden:* Dosyanın ne olduğu,
neden var olduğu ve neye bağlı olduğu ilk satırlarda görülmelidir. Doxygen bu başlıklardan otomatik belge üretebilir.

```cpp
/**
 * @file    tmr_degisken.hpp
 * @brief   Bir değeri üç kopyada tutup çoğunluk oyuyla okuyan şablon sınıf.
 *
 * @details Radyasyon kaynaklı tek bit hatası (SEU) bir kopyayı bozarsa, diğer iki
 *          kopya doğru değeri verir. oku() her çağrıldığında azınlık kopya onarılır.
 *          Kullanım yeri: güç modu, eşik değerleri gibi kritik durum değişkenleri.
 *
 * @gereksinim G-02
 * @bagimlilik ortak/sonuc.hpp
 */
```

## 4. Fonksiyon açıklamaları — satır içi yorum

Fonksiyonlar, bildirimlerinin hemen üstünde `//` yorumlarıyla açıklanır. İçerik şu sırayla yazılır:
**ne yapar → parametreler (gerekirse) → ne döner → dikkat edilecek nokta.**

```cpp
// Üç kopyayı oylayıp çoğunluk değerini döndürür ve azınlık kopyayı onarır.
// cikti: oylanan değer buraya yazılır.
// Dönüş: BASARILI (üçü aynı), DUZELTILDI (biri farklıydı, onarıldı),
//        DUZELTILEMEDI (üçü de farklı; cikti değiştirilmez).
// Dikkat: Kilitleme yapmaz. Birden çok görev paylaşıyorsa PaylasilanTmr kullanılır.
[[nodiscard]] Sonuc oku(T& cikti);
```

Fonksiyon **gövdesinde** ise yalnızca "neden"i açıklayan yorum yazılır, "ne"yi açıklayan değil:

```cpp
// Kötü:  // i'yi bir artır
// İyi:   // Kopya 0 ve 1 farklıysa hakem kopya 2'dir; önce onu kontrol etmek bir karşılaştırma kazandırır.
```

---

## 5. Nesne yönelimli tasarım kuralları

Kod, gömülü sistemin sınırları içinde nesne yönelimli (OOP) olarak tasarlanır.

1. **Arayüzle programlama.** Donanıma erişen her bileşenin bir arayüzü vardır (`IUart`, `II2c`, `ISensor`).
   *Neden:* Kartta gerçek driver, PC'de sahte (mock) driver takılır. Aynı iş mantığı iki yerde de test edilir.
2. **Bağımlılıklar kurucudan verilir** (dependency injection). Sınıf ihtiyaç duyduğu nesneyi kendisi yaratmaz:
   ```cpp
   GucYonetimi guc(ina3221Driver, yukAnahtarlari);
   ```
3. **Kalıtım derinliği en fazla 2.** `ISensor → Bmp180Driver` yeterli. Derin hiyerarşi gömülüde takibi zorlaştırır.
4. **Sanal fonksiyon kullanılabilir, sık çalışan döngülerde dikkat edilir.** Her sanal çağrı bir dolaylı atlamadır. Saniyede
   binlerce kez çağrılan küçük fonksiyonlarda (ör. TMR okuma) şablon (`template`) tercih edilir.
5. **Donanım temsil eden sınıflar kopyalanamaz.** Aynı UART'ı iki nesne yönetemez:
   ```cpp
   UartDriver(const UartDriver&) = delete;
   UartDriver& operator=(const UartDriver&) = delete;
   ```
6. **Kapsülleme:** Üye değişkenler `private`. Dışarıya yalnızca gereken metotlar açılır.
7. **`const` doğruluğu:** Nesneyi değiştirmeyen her metot `const`. Değiştirilmeyen her parametre `const&`.
8. **Düz `enum` yerine `enum class` kullanılır.** *Neden:* İsimler çakışmaz, yanlışlıkla `int`'e dönüşmez.
9. **Bir sınıf, bir sorumluluk.** Tek cümleyle anlatılamayan sınıf bölünmelidir.

---

## 6. Hata yönetimi

- Başarısız olabilecek her fonksiyon `Sonuc` döner ve `[[nodiscard]]` ile işaretlenir.
  *Neden:* Derleyici, dönüş değeri kontrol edilmezse uyarı verir (`-Werror` nedeniyle hataya dönüşür).
- Asıl veri, çıktı parametresiyle (`T& cikti`) döndürülür.
- Kurtarılamaz durumda (`DUZELTILEMEDI`, beklenmeyen durum) sistem **güvenli moda** geçer, sessizce devam etmez.
- `assert` yerine `KUPUYDU_DOGRULA(kosul)` makrosu kullanılır: geliştirmede durdurur, uçuş derlemesinde hata sayacını artırıp loglar.

## 7. Gömülü sisteme özgü kurallar

- **Sabit genişlikli tipler:** `int` yerine `int32_t`, `uint8_t` vb. *Neden:* `int`'in boyutu platforma göre değişir.
- **`volatile`:** ISR ile görev arasında paylaşılan değişkenlerde zorunludur. `volatile` senkronizasyon sağlamaz;
  paylaşılan veri kritik bölge veya kuyrukla korunur.
- **ISR (kesme fonksiyonu) kısa tutulur:** ISR içinde yalnızca veri alınır, bayrak kaldırılır ve görev uyandırılır. İşlem görevde yapılır.
- **Her `switch` bir `default` içerir**, `enum class` üzerinde bile. *Neden:* Bir bit hatası enum'u geçersiz bir değere çevirebilir.
- **Her döngünün üst sınırı bellidir.** "Donanım hazır olana kadar bekle" döngülerinde zaman aşımı zorunlu.
- **Kritik değişkenler `TmrDegisken` içinde (üç kopyalı) tutulur.** Hangi değişkenlerin kritik olduğu MIMARI.md'de listelenir.
- **Fonksiyon uzunluğu:** Hedef 40 satır, üst sınır 60. Aşan fonksiyon bölünür.
- **Sihirli sayı yok.** `if (gerilim < 3300)` değil, `if (gerilimMv < KRITIK_GERILIM_MV)`.

## 8. Dosya düzeni

- Başlık dosyası `.hpp`, kaynak `.cpp`. Başlıkta `#pragma once`.
- `#include` sırası: (1) kendi başlığı, (2) proje başlıkları, (3) üçüncü parti (FreeRTOS, HAL), (4) standart kütüphane.
- Her modül kendi namespace'inde: `kupuydu::hata_tolerans`, `kupuydu::alt_sistemler`, …
- Biçimlendirme **elle yapılmaz**: `.clang-format` dosyası VS Code'da kaydederken otomatik uygular.
- **Emoji kullanılmaz:** kodda, yorumlarda, log mesajlarında, belgelerde ve commit mesajlarında. Durum belirtmek
  için kelime kullanılır ("Evet / Hayır", "olmazsa olmaz / zaman kalırsa"). *Neden:* Seri terminal, derleyici
  çıktısı ve bazı editörler emojiyi bozuk karakter olarak gösterir; resmi rapora kopyalanan metin de sade kalır.

## 9. Test kuralları

- `kaynak/` altındaki donanımdan bağımsız her sınıfın `testler/birim/` altında bir test dosyası vardır: `test_<dosya_adi>.cpp`.
- FreeRTOS'a bağlı ama donanımdan bağımsız kod `testler/rtos/` altında, FreeRTOS'un PC uyarlamasıyla denenir.
- Test isimleri Türkçe ve cümle gibi okunur: `TEST(TmrDegisken, TekKopyaBozulursaDogruDegerOkunur)`.
- Her hata düzeltmesi, o hatayı yakalayan bir testle birlikte commit edilir.

## 10. Git kuralları

**Branch'ler:** `main` her zaman derlenen ve testleri geçen koddur. Her faz `faz-N-kisa-isim` branch'inde
yapılır (ör. `faz-1-cekirdek`). Faz testi geçince `main`'e merge edilir ve `faz-N-tamam` etiketi atılır.

**Commit mesajı:** Conventional Commits biçimi. Tür İngilizce kalır (yerleşik terim), açıklama Türkçedir.

```
<tur>(<kapsam>): <kısa özet, en fazla 72 karakter>

<Neden yapıldı, ne değişti. Gerekiyorsa madde madde.>

Gereksinim: G-02
```

| Tür | Ne zaman |
|-----|----------|
| `feat` | Yeni özellik |
| `fix` | Hata düzeltme |
| `test` | Test ekleme/düzeltme |
| `docs` | Yalnızca belge |
| `refactor` | Davranışı değiştirmeyen düzenleme |
| `build` | CMake, araç, bağımlılık |
| `chore` | Diğer küçük işler |

Örnek: `feat(hata_tolerans): TmrDegisken sınıfına onarım eklendi`

---

## 11. Önerilen ek maddeler (henüz kural değildir)

- [ ] **clang-tidy** ile otomatik statik analiz (Faz 10; raporda kod kalitesinin kanıtı olarak kullanılabilir)
- [ ] **Kod gözden geçirme listesi:** merge öncesi 5 maddelik kontrol (testler, docstring, `[[nodiscard]]`, sihirli sayı, `default`)
- [ ] **Yığın kullanımı ölçümü:** her görevin kalan yığını `uxTaskGetStackHighWaterMark` ile raporlanır (yazıldı, K-051; kartta ölçülecek)
