/**
 * @file    tmr_degisken.hpp
 * @brief   Bir değeri üç kopyada tutup çoğunluk oyuyla okuyan şablon sınıf.
 *
 * @details Radyasyon kaynaklı tek bit hatası (SEU) bir kopyayı bozarsa, diğer iki kopya doğru değeri
 *          verir ve oku() bozuk kopyayı onarır. Üç kopya da farklıysa hangisinin doğru olduğu bilinemez;
 *          sınıf tahmin yürütmez, DUZELTILEMEDI döner.
 *          Kullanım yeri: güç modu, batarya eşikleri gibi kritik durum değişkenleri (MIMARI §4).
 *          Tasarım gerekçeleri: KARARLAR K-016.
 *
 *          Sınırlama: iki kopya aynı biçimde bozulursa yanlış değer çoğunluğu alır ve fark edilmez.
 *          Hataların birikmemesi için seyrek okunan değişkenlerde onar() düzenli çağrılmalıdır.
 *
 * @gereksinim G-02
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace kupuydu::hata_tolerans
{

// Dikkat: Sınıf kilitleme yapmaz. Değişkeni birden çok görev veya ISR paylaşıyorsa çağıran korumalıdır; yarım
// kalmış bir yaz() sırasında araya giren oku(), yeni değeri azınlık sanıp eskisiyle ezebilir.
template <typename T> class TmrDegisken
{
    static_assert(std::is_trivially_copyable_v<T>, "Yalnizca duz veri turleri saklanir.");

  public:
    static constexpr uint32_t KOPYA_SAYISI = 3U;

    explicit TmrDegisken(const T& ilkDeger) noexcept { yaz(ilkDeger); }

    // Değeri üç kopyaya da yazar. Düzeltilemeyen bir hatadan sonra değişkeni yeniden geçerli hale getirir.
    void yaz(const T& deger) noexcept
    {
        for (Kopya& kopya : m_kopyalar)
        {
            std::memcpy(kopya.baytlar.data(), &deger, sizeof(T));
        }
        bellekDegismisSay();
    }

    // Kopyaları oylar, çoğunluk değerini cikti'ya yazar ve azınlık kopyayı onarır.
    // Dönüş: BASARILI (üçü aynı), DUZELTILDI (biri farklıydı, onarıldı),
    //        DUZELTILEMEDI (üçü de farklı; cikti değiştirilmez).
    [[nodiscard]] Sonuc oku(T& cikti) noexcept
    {
        const Oylama oylama = kopyalariOyla();
        azinligiOnar(oylama);
        degeriAktar(oylama, cikti);
        return oylama.sonuc;
    }

    // oku() gibi oylar ama belleğe dokunmaz: bozuk kopya bozuk kalır, DUZELTILDI yalnızca cikti için
    // geçerlidir. const nesnelerde ve D3 deneyinde onarımın etkisini ayırmak için kullanılır.
    [[nodiscard]] Sonuc oyla(T& cikti) const noexcept
    {
        const Oylama oylama = kopyalariOyla();
        degeriAktar(oylama, cikti);
        return oylama.sonuc;
    }

    // Değeri okumadan yalnızca azınlık kopyayı onarır. Dönüş kodları oku() ile aynıdır.
    [[nodiscard]] Sonuc onar() noexcept
    {
        const Oylama oylama = kopyalariOyla();
        azinligiOnar(oylama);
        return oylama.sonuc;
    }

  private:
    // Her kopya kendi 32 bitlik kelimesinde başlar. Yoksa uint8_t'nin üç kopyası aynı kelimeye sığar ve
    // o kelimeye düşen tek bir çoklu bit hatası (MBU) iki kopyayı birden bozabilirdi.
    static constexpr std::size_t KELIME_HIZASI = alignof(uint32_t);

    // Değer T olarak değil, ham bayt olarak saklanır: karşılaştırma T'nin == operatörüne bağlı kalmaz.
    // Örneğin NaN kendisine eşit değildir, float'ı == ile oylamak sağlam kopyaları farklı sayardı.
    struct alignas(T) alignas(KELIME_HIZASI) Kopya
    {
        std::array<uint8_t, sizeof(T)> baytlar;
    };

    struct Oylama
    {
        Sonuc sonuc;
        uint32_t kazanan; // Çoğunluk değerini taşıyan kopya. DUZELTILEMEDI ise anlamsızdır.
        uint32_t azinlik; // Farklı olan kopya. Yalnızca DUZELTILDI ise anlamlıdır.
    };

    [[nodiscard]] Oylama kopyalariOyla() const noexcept
    {
        bellekDegismisSay();

        const bool sifirBirAyni = ayniMi(0U, 1U);
        const bool sifirIkiAyni = ayniMi(0U, 2U);
        if (sifirBirAyni && sifirIkiAyni)
        {
            return {Sonuc::BASARILI, 0U, 0U};
        }
        if (sifirBirAyni)
        {
            return {Sonuc::DUZELTILDI, 0U, 2U};
        }
        if (sifirIkiAyni)
        {
            return {Sonuc::DUZELTILDI, 0U, 1U};
        }
        if (ayniMi(1U, 2U))
        {
            return {Sonuc::DUZELTILDI, 1U, 0U};
        }
        return {Sonuc::DUZELTILEMEDI, 0U, 0U};
    }

    [[nodiscard]] bool ayniMi(uint32_t a, uint32_t b) const noexcept
    {
        return std::memcmp(m_kopyalar[a].baytlar.data(), m_kopyalar[b].baytlar.data(), sizeof(T)) == 0;
    }

    void azinligiOnar(const Oylama& oylama) noexcept
    {
        if (oylama.sonuc == Sonuc::DUZELTILDI)
        {
            m_kopyalar[oylama.azinlik] = m_kopyalar[oylama.kazanan];
            bellekDegismisSay();
        }
    }

    void degeriAktar(const Oylama& oylama, T& cikti) const noexcept
    {
        if (kullanilabilirMi(oylama.sonuc))
        {
            std::memcpy(&cikti, m_kopyalar[oylama.kazanan].baytlar.data(), sizeof(T));
        }
    }

    // Derleyiciye "bu bellek senin görmediğin bir yoldan değişmiş olabilir" der; işlemci komutu üretmez.
    // Bu olmadan optimizasyon, üç kopyanın hep aynı olduğunu kanıtlayıp oylamayı koddan silebilir.
    void bellekDegismisSay() const noexcept { __asm__ volatile("" : : "r"(m_kopyalar.data()) : "memory"); }

    std::array<Kopya, KOPYA_SAYISI> m_kopyalar;
};

} // namespace kupuydu::hata_tolerans
