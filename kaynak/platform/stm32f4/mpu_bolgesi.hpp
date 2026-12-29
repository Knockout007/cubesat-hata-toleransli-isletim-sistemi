/**
 * @file    mpu_bolgesi.hpp
 * @brief   Bellek koruma biriminin (MPU) bölge register'larına yazılacak değerleri hesaplar.
 *
 * @details MPU bölgesinin boyu 2'nin kuvveti olmalı ve bölge kendi boyunun katı bir adreste başlamalıdır.
 *          MpuHizali bir nesneyi bu kurala uydurur. Bit yerleri PM0214 programlama kılavuzundandır.
 *          HAL'e bağlı olmadığı için PC'de test edilir.
 *
 * @gereksinim G-02
 * @bagimlilik yok
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace kupuydu::stm32f4
{

struct MpuBolgesi
{
    uint32_t taban; // RBAR
    uint32_t ayar;  // RASR
};

struct MpuAyari
{
    static constexpr uint32_t ACIK = 1U;
    static constexpr uint32_t BOY_KAYMASI = 1U;
    static constexpr uint32_t KAPALI_PARCA_KAYMASI = 8U;
    static constexpr uint32_t ONBELLEKLENEBILIR = 1U << 17U; // C: olağan bellek, donanım register'ı değil.
    static constexpr uint32_t SALT_OKUNUR = 6U << 24U; // AP: görevler ayrıcalıklı çalışır, onlara da kapalı.
    static constexpr uint32_t CALISTIRILAMAZ = 1U << 28U; // XN
};

constexpr uint32_t EN_KUCUK_MPU_BOYU = 32U;

// Verilen boyu alan en küçük bölge boyu.
[[nodiscard]] constexpr uint32_t mpuBoyu(std::size_t bayt) noexcept
{
    uint32_t boy = EN_KUCUK_MPU_BOYU;
    while (boy < bayt)
    {
        boy *= 2U;
    }
    return boy;
}

[[nodiscard]] constexpr bool mpuBolgesiGecerliMi(uint32_t adres, uint32_t boy) noexcept
{
    return (boy >= EN_KUCUK_MPU_BOYU) && ((boy & (boy - 1U)) == 0U) && ((adres & (boy - 1U)) == 0U);
}

enum class MpuIcerigi : uint8_t
{
    KOD,
    VERI, // Buradan komut çalıştırılamaz.
};

// Bölgeyi yazmaya kapatan değerler. Adres ve boy mpuBolgesiGecerliMi()'ye uymalıdır.
// kapaliParcalar: bölge sekiz eşit parçadan oluşur; biti 1 olan parça korunmaz (en az 256 baytlık bölgede).
[[nodiscard]] constexpr MpuBolgesi saltOkunurBolge(uint32_t adres, uint32_t boy, MpuIcerigi icerik,
                                                   uint8_t kapaliParcalar = 0U) noexcept
{
    uint32_t kuvvet = 0U; // boy, 2 üzeri kuvvettir.
    while ((boy >> kuvvet) > 1U)
    {
        ++kuvvet;
    }
    const uint32_t calistirma = (icerik == MpuIcerigi::VERI) ? MpuAyari::CALISTIRILAMAZ : 0U;
    return {adres, calistirma | MpuAyari::SALT_OKUNUR | MpuAyari::ONBELLEKLENEBILIR |
                       (static_cast<uint32_t>(kapaliParcalar) << MpuAyari::KAPALI_PARCA_KAYMASI) |
                       ((kuvvet - 1U) << MpuAyari::BOY_KAYMASI) | MpuAyari::ACIK};
}

// Nesneyi tek başına bir MPU bölgesine yerleştirir. Boyu da hizaya yuvarlandığı için komşu değişken bölgeye
// giremez.
template <typename T> struct alignas(mpuBoyu(sizeof(T))) MpuHizali
{
    T nesne;
};

} // namespace kupuydu::stm32f4
