/**
 * @file    sabit_buffer.hpp
 * @brief   Kapasitesi derleme zamanında belli olan, dinamik bellek kullanmayan dizi.
 *
 * @details std::vector büyürken heap'ten yer ister ve projede yasaktır (KOD_STANDART §1, K-010).
 *          std::array ise kaç elemanın dolu olduğunu bilmez. SabitBuffer ikisinin arasındadır: yeri
 *          baştan ayrılır, doluluğunu kendisi tutar ve taşma yerine Sonuc::DOLU döner.
 *          Kullanım yeri: telemetri paketi, komut satırı gibi uzunluğu değişen ama üst sınırı belli veriler.
 *
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>
#include <type_traits>

namespace kupuydu
{

template <typename T, uint32_t KAPASITE> class SabitBuffer
{
    static_assert(KAPASITE > 0U, "Kapasite sifir olamaz.");
    static_assert(std::is_trivially_copyable_v<T>, "Yalnizca duz veri turleri saklanir.");

  public:
    // Elemanı sona ekler.
    // Dönüş: BASARILI veya yer kalmadıysa DOLU (içerik değişmez).
    [[nodiscard]] constexpr Sonuc ekle(const T& eleman) noexcept
    {
        if (doluMu())
        {
            return Sonuc::DOLU;
        }
        m_elemanlar[m_boyut] = eleman;
        ++m_boyut;
        return Sonuc::BASARILI;
    }

    // Verilen sıradaki elemanı cikti'ya yazar.
    // Dönüş: BASARILI veya sıra dolu kısmın dışındaysa GECERSIZ_PARAMETRE (cikti değiştirilmez).
    [[nodiscard]] constexpr Sonuc oku(uint32_t sira, T& cikti) const noexcept
    {
        if (sira >= boyut())
        {
            return Sonuc::GECERSIZ_PARAMETRE;
        }
        cikti = m_elemanlar[sira];
        return Sonuc::BASARILI;
    }

    constexpr void temizle() noexcept { m_boyut = 0U; }

    // Dolu eleman sayısını döndürür. Bit hatası m_boyut'u büyütse bile sonuç kapasiteyi aşmaz;
    // aksi halde veri() ile okuyan kod dizinin dışına taşardı.
    [[nodiscard]] constexpr uint32_t boyut() const noexcept
    {
        return (m_boyut < KAPASITE) ? m_boyut : KAPASITE;
    }

    [[nodiscard]] static constexpr uint32_t kapasite() noexcept { return KAPASITE; }
    [[nodiscard]] constexpr bool bosMu() const noexcept { return m_boyut == 0U; }
    [[nodiscard]] constexpr bool doluMu() const noexcept { return m_boyut >= KAPASITE; }

    // Elemanların bellekteki başlangıcı. CRC ve UART gibi ham veri isteyen kod boyut() ile birlikte kullanır.
    [[nodiscard]] constexpr const T* veri() const noexcept { return m_elemanlar.data(); }

  private:
    std::array<T, KAPASITE> m_elemanlar{};
    uint32_t m_boyut = 0U;
};

} // namespace kupuydu
