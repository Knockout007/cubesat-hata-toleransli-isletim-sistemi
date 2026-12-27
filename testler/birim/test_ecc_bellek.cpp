/**
 * @file    test_ecc_bellek.cpp
 * @brief   hata_tolerans/ecc_bellek.hpp için birim testleri.
 */
#include "hata_tolerans/ecc_bellek.hpp"

#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::EccBellek;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::masaustu::kodBitiniCevir;

namespace
{

constexpr uint32_t BOY = 8U;
constexpr uint32_t VERI = 0xDEADBEEFU;

class EccBellekTesti : public ::testing::Test
{
  protected:
    std::array<KodKelimesi, BOY> m_bolge{};
    SahteKilit m_kilit;
    EccBellek m_bellek{m_bolge.data(), BOY, m_kilit};
};

} // namespace

TEST_F(EccBellekTesti, YazilanDegerOkunur)
{
    for (uint32_t sira = 0U; sira < BOY; ++sira)
    {
        ASSERT_EQ(m_bellek.yaz(sira, VERI + sira), Sonuc::BASARILI);
    }
    for (uint32_t sira = 0U; sira < BOY; ++sira)
    {
        uint32_t okunan = 0U;
        EXPECT_EQ(m_bellek.oku(sira, okunan), Sonuc::BASARILI);
        EXPECT_EQ(okunan, VERI + sira);
    }
}

TEST_F(EccBellekTesti, TekBitHatasiOkurkenBellekteDeDuzelir)
{
    for (uint32_t bit = 0U; bit < HammingSecded::KOD_BIT; ++bit)
    {
        ASSERT_EQ(m_bellek.yaz(3U, VERI), Sonuc::BASARILI);
        kodBitiniCevir(m_bolge[3U], bit);
        uint32_t okunan = 0U;
        EXPECT_EQ(m_bellek.oku(3U, okunan), Sonuc::DUZELTILDI);
        EXPECT_EQ(okunan, VERI);
        EXPECT_EQ(m_bellek.oku(3U, okunan), Sonuc::BASARILI);
    }
}

TEST_F(EccBellekTesti, CiftBitHatasindaVeriVerilmez)
{
    ASSERT_EQ(m_bellek.yaz(0U, VERI), Sonuc::BASARILI);
    kodBitiniCevir(m_bolge[0U], 4U);
    kodBitiniCevir(m_bolge[0U], 5U);
    uint32_t okunan = 99U;
    EXPECT_EQ(m_bellek.oku(0U, okunan), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(okunan, 99U);
}

TEST_F(EccBellekTesti, BolgeDisinaErisilmez)
{
    uint32_t okunan = 99U;
    EXPECT_EQ(m_bellek.yaz(BOY, VERI), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(m_bellek.oku(BOY, okunan), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(EccBellek(nullptr, BOY, m_kilit).oku(0U, okunan), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(okunan, 99U);
}

TEST_F(EccBellekTesti, HerErisimKilidiBirKezAlirVeBirakir)
{
    uint32_t okunan = 0U;
    static_cast<void>(m_bellek.yaz(0U, VERI));
    static_cast<void>(m_bellek.oku(0U, okunan));
    EXPECT_EQ(m_kilit.kilitlemeSayisi, 2U);
    EXPECT_EQ(m_kilit.derinlik, 0U);
    EXPECT_EQ(m_kilit.enCokDerinlik, 1U);
}
