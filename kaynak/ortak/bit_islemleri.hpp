/**
 * @file    bit_islemleri.hpp
 * @brief   İşaretsiz tamsayılarda tek bit okuma, çevirme ve sayma yardımcıları.
 *
 * @details Projenin iki tarafı da bit düzeyinde çalışır: hata enjeksiyonu radyasyonu taklit etmek için
 *          bit çevirir, Hamming kodu ise bozulan biti bulup geri çevirir. Aynı işlemler tek yerde
 *          durursa maskeleme hataları da tek yerde test edilir.
 *
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>
#include <limits>
#include <type_traits>

namespace kupuydu
{

// T türünün bit cinsinden genişliği. İşaretli türler kabul edilmez: işaret bitini kaydırmak taşınabilir
// değildir.
template <typename T> constexpr uint32_t bitGenisligi() noexcept
{
    static_assert(std::is_unsigned_v<T> && !std::is_same_v<T, bool>, "Yalnizca isaretsiz tamsayi turleri.");
    return static_cast<uint32_t>(std::numeric_limits<T>::digits);
}

// Yalnızca verilen konumdaki biti 1 olan değeri döndürür (konum 0 = en düşük bit).
// Konum türün dışındaysa 0 döner; tür genişliğini aşan kaydırma C++'ta tanımsız davranıştır.
template <typename T> [[nodiscard]] constexpr T bitMaskesi(uint32_t konum) noexcept
{
    return (konum < bitGenisligi<T>()) ? static_cast<T>(T{1} << konum) : T{0};
}

// Verilen konumdaki bit 1 ise true döner. Konum türün dışındaysa false döner.
template <typename T> [[nodiscard]] constexpr bool bitOku(T deger, uint32_t konum) noexcept
{
    return (deger & bitMaskesi<T>(konum)) != 0U;
}

// Verilen konumdaki biti ters çevirip yeni değeri döndürür. Konum türün dışındaysa değer aynen döner.
template <typename T> [[nodiscard]] constexpr T bitCevir(T deger, uint32_t konum) noexcept
{
    return static_cast<T>(deger ^ bitMaskesi<T>(konum));
}

// Değerdeki 1 bitlerinin sayısını döndürür. bitSayisi(a ^ b), iki değerin kaç bitte ayrıldığını verir.
template <typename T> [[nodiscard]] constexpr uint32_t bitSayisi(T deger) noexcept
{
    uint32_t sayi = 0U;
    for (uint32_t konum = 0U; konum < bitGenisligi<T>(); ++konum)
    {
        sayi += bitOku(deger, konum) ? 1U : 0U;
    }
    return sayi;
}

// 1 bitlerinin sayısı tekse 1, çiftse 0 döner. bitSayisi()'ndan hızlıdır: her adımda kelimeyi ikiye katlar,
// 32 bit için beş işlem yeter. ECC her bellek erişiminde birkaç kez parite hesapladığı için fark önemlidir.
[[nodiscard]] constexpr uint32_t parite(uint32_t deger) noexcept
{
    deger ^= deger >> 16U;
    deger ^= deger >> 8U;
    deger ^= deger >> 4U;
    deger ^= deger >> 2U;
    deger ^= deger >> 1U;
    return deger & 1U;
}

} // namespace kupuydu
