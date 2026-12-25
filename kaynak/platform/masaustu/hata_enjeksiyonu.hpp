/**
 * @file    hata_enjeksiyonu.hpp
 * @brief   Radyasyonun yaptığı gibi, nesnelerin belleğindeki bitleri çeviren yardımcılar.
 *
 * @details Koruma sınıfları hata enjekte etmek için kapı açmaz; öyle bir kapı uçuş kodunda da kalırdı.
 *          Hata, sınıfın haberi olmadan doğrudan belleğe yazılır.
 *
 * @bagimlilik ortak/bit_islemleri.hpp, hata_tolerans/hamming_secded.hpp, hata_tolerans/tmr_degisken.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "ortak/bit_islemleri.hpp"

#include <cstdint>

namespace kupuydu::masaustu
{

constexpr uint32_t BAYT_BIT = 8U;

template <typename T> constexpr uint32_t degerBiti() noexcept
{
    return static_cast<uint32_t>(sizeof(T)) * BAYT_BIT;
}

// Nesnenin belleğinde, başından itibaren verilen sıradaki biti çevirir.
template <typename Nesne> void bellekBitiniCevir(Nesne& nesne, uint32_t bit) noexcept
{
    auto* baytlar = reinterpret_cast<uint8_t*>(&nesne);
    baytlar[bit / BAYT_BIT] = bitCevir(baytlar[bit / BAYT_BIT], bit % BAYT_BIT);
}

// Verilen TMR kopyasının değerindeki bir biti çevirir. Kopyalar nesne içinde eşit aralıkla dizilidir.
template <typename T>
void kopyaBitiniCevir(hata_tolerans::TmrDegisken<T>& degisken, uint32_t kopya, uint32_t bit) noexcept
{
    using Degisken = hata_tolerans::TmrDegisken<T>;
    constexpr uint32_t KOPYA_ARALIGI = degerBiti<Degisken>() / Degisken::KOPYA_SAYISI;
    bellekBitiniCevir(degisken, kopya * KOPYA_ARALIGI + bit);
}

// Kod kelimesinin 0-38 arası bitini çevirir: önce 32 veri biti, sonra 7 kontrol biti.
inline void kodBitiniCevir(hata_tolerans::KodKelimesi& kelime, uint32_t bit) noexcept
{
    using hata_tolerans::HammingSecded;
    if (bit < HammingSecded::VERI_BIT)
    {
        kelime.veri = bitCevir(kelime.veri, bit);
    }
    else
    {
        kelime.kontrol = bitCevir(kelime.kontrol, bit - HammingSecded::VERI_BIT);
    }
}

} // namespace kupuydu::masaustu
