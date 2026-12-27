/**
 * @file    cogunluk.hpp
 * @brief   Üç adaydan çoğunluğu bulan ortak karar mantığı.
 *
 * @details TmrDegisken (veri) ve Oylayici (görev sonucu) aynı 2'ye 1 kararını verir. Karar tek yerde
 *          durur ki iki sınıf aynı durumda farklı davranmasın.
 *
 * @gereksinim G-02
 * @bagimlilik ortak/sonuc.hpp, hata_tolerans/koruma.hpp
 */
#pragma once

#include "hata_tolerans/koruma.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

struct Cogunluk
{
    Sonuc sonuc;      // BASARILI (üçü aynı), DUZELTILDI (2'ye 1) veya DUZELTILEMEDI (çoğunluk yok).
    uint32_t kazanan; // Çoğunluk değerini taşıyan aday. DUZELTILEMEDI ise anlamsızdır.
    uint32_t azinlik; // Çoğunluğa uymayan aday. Yalnızca DUZELTILDI ise anlamlıdır.
};

// Üç adayı ikişer ikişer karşılaştırıp çoğunluğu bulur.
// TMR kapalı derlemede tek aday ilkidir; DUZELTILEMEDI, onun da geçersiz (ör. oy vermemiş) olduğunu gösterir.
// ayniMi: iki adayın sırasını (0, 1, 2) alıp değerleri aynıysa true dönen fonksiyon.
template <typename AyniMi> [[nodiscard]] constexpr Cogunluk cogunlukBul(const AyniMi& ayniMi) noexcept
{
    if constexpr (!koruma::TMR)
    {
        return {ayniMi(0U, 0U) ? Sonuc::BASARILI : Sonuc::DUZELTILEMEDI, 0U, 0U};
    }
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

} // namespace kupuydu::hata_tolerans
