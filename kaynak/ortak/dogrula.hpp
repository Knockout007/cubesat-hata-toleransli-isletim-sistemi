/**
 * @file    dogrula.hpp
 * @brief   assert yerine kullanılan KUPUYDU_DOGRULA makrosu ve doğrulama hatası kaydı.
 *
 * @details Standart assert uçuş derlemesinde ya tamamen kaybolur ya da programı öldürür; ikisi de
 *          yörüngede istenmez. KUPUYDU_DOGRULA iki derlemede farklı davranır:
 *            - Geliştirme (varsayılan): hatayı bildirir ve programı durdurur, hata hemen görülür.
 *            - Uçuş (KUPUYDU_UCUS tanımlı): hatayı sayar, bildirir ve çalışmaya devam eder.
 *          Makro programcı hatalarını yakalar. Çalışırken beklenen hatalar (geçersiz komut, dolu
 *          buffer, zaman aşımı) için Sonuc döndürülür.
 *
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <atomic>
#include <cstdint>

namespace kupuydu
{

// Doğrulama hatalarını sayan ve log'a ileten ortak kayıt. Nesnesi oluşturulmaz: sistemde tek bir sayaç
// vardır.
class DogrulamaKaydi
{
  public:
    // Hatanın nereye yazılacağını bilen fonksiyon. Kartta UART log'una, PC'de test kaydına bağlanır.
    // Böylece ortak katman log'un nasıl yazıldığını bilmek zorunda kalmaz.
    using Bildirici = void (*)(const char* kosul, const char* dosya, uint32_t satir);

    DogrulamaKaydi() = delete;

    // Bildiriciyi değiştirir. nullptr verilirse hatalar yalnızca sayılır.
    static void bildiriciAyarla(Bildirici bildirici) noexcept;

    // Hatayı sayar ve varsa bildiriciye iletir. Doğrudan değil, KUPUYDU_DOGRULA üzerinden çağrılır.
    // Dikkat: ISR içinden de çağrılabilir, bu yüzden bildirici beklemeye girmemelidir.
    static void bildir(const char* kosul, const char* dosya, uint32_t satir) noexcept;

    // Açılıştan veya son sıfırlamadan beri görülen hata sayısını döndürür.
    [[nodiscard]] static uint32_t hataSayisi() noexcept;

    static void sifirla() noexcept;

    // Programı durdurur, geri dönmez. Yalnızca geliştirme derlemesinde kullanılır.
    [[noreturn]] static void durdur() noexcept;

  private:
    // atomic: iki görev aynı anda hata bildirirse sayımlardan biri kaybolmasın.
    static std::atomic<uint32_t> s_hataSayisi;
    static std::atomic<Bildirici> s_bildirici;
};

} // namespace kupuydu

// Koşul her iki derlemede de tam bir kez değerlendirilir.
// Dikkat: Uçuş derlemesinde hata sonrası akış devam eder. Devamı güvenli değilse çağıran ayrıca Sonuc
// dönmelidir.
#if defined(KUPUYDU_UCUS)
#define KUPUYDU_DOGRULA(kosul)                                                                               \
    do                                                                                                       \
    {                                                                                                        \
        if (!(kosul))                                                                                        \
        {                                                                                                    \
            ::kupuydu::DogrulamaKaydi::bildir(#kosul, __FILE__, static_cast<uint32_t>(__LINE__));            \
        }                                                                                                    \
    } while (false)
#else
#define KUPUYDU_DOGRULA(kosul)                                                                               \
    do                                                                                                       \
    {                                                                                                        \
        if (!(kosul))                                                                                        \
        {                                                                                                    \
            ::kupuydu::DogrulamaKaydi::bildir(#kosul, __FILE__, static_cast<uint32_t>(__LINE__));            \
            ::kupuydu::DogrulamaKaydi::durdur();                                                             \
        }                                                                                                    \
    } while (false)
#endif
