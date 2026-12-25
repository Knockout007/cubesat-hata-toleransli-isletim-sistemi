/**
 * @file    crc16.cpp
 * @brief   Crc16 sınıfının gerçeklemesi.
 *
 * @details Bayt yerine 4 bitlik adımlarla ilerler. Tablo 32 bayt tutar; bayt adımlı yöntem daha hızlıdır
 *          ama 512 baytlık tablo ister, bit adımlı yöntem ise tablosuz ama yaklaşık dört kat fazla adımdır.
 *
 * @bagimlilik ortak/crc16.hpp, ortak/dogrula.hpp
 */
#include "ortak/crc16.hpp"

#include "ortak/dogrula.hpp"

#include <array>

namespace kupuydu
{

namespace
{

constexpr uint32_t POLINOM = 0x1021U;
constexpr uint32_t YARIM_BAYT_BIT = 4U;
constexpr uint32_t YARIM_BAYT_MASKESI = 0x0FU;
constexpr uint32_t TABLO_BOYUTU = 16U;
constexpr uint32_t UST_YARIM_BAYT_KAYMASI = 12U;
constexpr uint32_t EN_UST_BIT = 0x8000U;

// Her 4 bitlik değerin CRC'ye katkısı, derleme zamanında polinomdan hesaplanır.
constexpr std::array<uint16_t, TABLO_BOYUTU> tabloyuHesapla() noexcept
{
    std::array<uint16_t, TABLO_BOYUTU> tablo{};
    for (uint32_t sira = 0U; sira < TABLO_BOYUTU; ++sira)
    {
        uint32_t kalan = sira << UST_YARIM_BAYT_KAYMASI;
        for (uint32_t bit = 0U; bit < YARIM_BAYT_BIT; ++bit)
        {
            const bool tasacak = (kalan & EN_UST_BIT) != 0U;
            kalan = tasacak ? ((kalan << 1U) ^ POLINOM) : (kalan << 1U);
        }
        tablo[sira] = static_cast<uint16_t>(kalan);
    }
    return tablo;
}

constexpr auto TABLO = tabloyuHesapla();

constexpr uint16_t yarimBaytIsle(uint16_t crc, uint32_t yarimBayt) noexcept
{
    const uint32_t sira = (static_cast<uint32_t>(crc) >> UST_YARIM_BAYT_KAYMASI) ^ yarimBayt;
    return static_cast<uint16_t>((static_cast<uint32_t>(crc) << YARIM_BAYT_BIT) ^ TABLO[sira]);
}

} // namespace

uint16_t Crc16::hesapla(const uint8_t* veri, uint32_t uzunluk) noexcept
{
    Crc16 crc;
    crc.ekle(veri, uzunluk);
    return crc.deger();
}

void Crc16::ekle(const uint8_t* veri, uint32_t uzunluk) noexcept
{
    if (veri == nullptr)
    {
        KUPUYDU_DOGRULA(uzunluk == 0U);
        return;
    }
    for (uint32_t sira = 0U; sira < uzunluk; ++sira)
    {
        ekle(veri[sira]);
    }
}

void Crc16::ekle(uint8_t bayt) noexcept
{
    m_deger = yarimBaytIsle(m_deger, static_cast<uint32_t>(bayt) >> YARIM_BAYT_BIT);
    m_deger = yarimBaytIsle(m_deger, bayt & YARIM_BAYT_MASKESI);
}

} // namespace kupuydu
