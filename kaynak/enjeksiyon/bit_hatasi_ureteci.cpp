/**
 * @file    bit_hatasi_ureteci.cpp
 * @brief   BitHatasiUreteci sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/bit_hatasi_ureteci.hpp
 */
#include "enjeksiyon/bit_hatasi_ureteci.hpp"

namespace kupuydu::enjeksiyon
{

namespace
{

constexpr uint64_t DAKIKA_MS = 60'000U;
constexpr uint32_t ADIM = 256U; // Ortalama bekleme bu kadar adımdır.

// SplitMix64: kısa, hızlı ve her seed'den dengeli bir dizi üretir. Şifreleme için uygun değildir.
uint32_t rastgele(uint64_t& durum) noexcept
{
    durum += 0x9E3779B97F4A7C15ULL;
    uint64_t deger = durum;
    deger = (deger ^ (deger >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    deger = (deger ^ (deger >> 27U)) * 0x94D049BB133111EBULL;
    return static_cast<uint32_t>((deger ^ (deger >> 31U)) >> 32U);
}

// [0, sinir) aralığında eşit olasılıklı sayı.
uint32_t rastgeleSinirli(uint64_t& durum, uint32_t sinir) noexcept
{
    // 2^32, sinir'a tam bölünmüyorsa artan değerler atılır; yoksa küçük sayılar biraz daha sık çıkardı.
    const uint32_t atilacak = (0U - sinir) % sinir;
    uint32_t deger = rastgele(durum);
    while (deger < atilacak)
    {
        deger = rastgele(durum);
    }
    return deger % sinir;
}

uint64_t diziBasi(uint32_t seed, uint32_t dizi) noexcept
{
    uint64_t durum = (static_cast<uint64_t>(dizi) << 32U) | seed;
    const uint64_t ust = rastgele(durum);
    return (ust << 32U) | rastgele(durum);
}

} // namespace

void BitHatasiUreteci::baslat(uint32_t seed, uint32_t akis, uint32_t oran) noexcept
{
    m_zamanDurumu = diziBasi(seed, 2U * akis);
    m_yerDurumu = diziBasi(seed, (2U * akis) + 1U);
    m_birikim = 0U;
    m_olaySayisi = 0U;
    siradakiniKur();
    oranAyarla(oran);
}

void BitHatasiUreteci::oranAyarla(uint32_t oran) noexcept
{
    m_oran = (oran < EN_COK_ORAN) ? oran : EN_COK_ORAN;
}

void BitHatasiUreteci::ilerlet(uint32_t gecenMs) noexcept
{
    m_birikim += static_cast<uint64_t>(gecenMs) * m_oran * ADIM;
}

bool BitHatasiUreteci::olayAl(uint32_t bitSayisi, uint32_t& bit) noexcept
{
    if ((bitSayisi == 0U) || (m_oran == 0U) || (m_birikim < m_esik))
    {
        return false;
    }
    m_birikim -= m_esik;
    ++m_olaySayisi;
    bit = rastgeleSinirli(m_yerDurumu, bitSayisi);
    siradakiniKur();
    return true;
}

void BitHatasiUreteci::siradakiniKur() noexcept
{
    // Her adımda 1/256 olasılıkla hata düşer. Logaritma kullanılsaydı kart ve PC farklı yuvarlayabilirdi.
    constexpr uint32_t EN_COK_ADIM = 16U * ADIM; // Ulaşılma olasılığı on milyonda bir; döngüyü sınırlar.
    uint32_t adim = 1U;
    while ((adim < EN_COK_ADIM) && ((rastgele(m_zamanDurumu) % ADIM) != 0U))
    {
        ++adim;
    }
    m_esik = static_cast<uint64_t>(adim) * DAKIKA_MS;
}

} // namespace kupuydu::enjeksiyon
