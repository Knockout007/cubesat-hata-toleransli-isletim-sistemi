/**
 * @file    test_istatistik.cpp
 * @brief   Istatistik birim testleri. Beklenen değerler Python'un statistics modülüyle hesaplandı.
 *
 * @gereksinim G-02, G-03, G-07, G-08
 * @bagimlilik olcum/istatistik.hpp, GoogleTest
 */
#include "olcum/istatistik.hpp"

#include <gtest/gtest.h>

#include <cstdint>

using kupuydu::olcum::Istatistik;

TEST(Istatistik, OrtalamaVeStandartSapmaDogruHesaplanir)
{
    Istatistik istatistik;
    for (const uint32_t deger : {120U, 118U, 131U, 120U, 125U})
    {
        istatistik.ekle(deger);
    }
    EXPECT_EQ(istatistik.adet(), 5U);
    EXPECT_EQ(istatistik.ortalamaOndaBir(), 1228);
    EXPECT_EQ(istatistik.standartSapmaOndaBir(), 53); // 5,263
    EXPECT_EQ(istatistik.enAz(), 118U);
    EXPECT_EQ(istatistik.enCok(), 131U);
}

TEST(Istatistik, BuyukDegerlerdeTasmaz)
{
    // Bölge taraması yüz binlerce çevrim sürer.
    Istatistik istatistik;
    for (uint32_t i = 0U; i < 1000U; ++i)
    {
        istatistik.ekle(((i % 2U) == 0U) ? 200'000U : 100'000U);
    }
    EXPECT_EQ(istatistik.ortalamaOndaBir(), 1'500'000);
    EXPECT_NEAR(istatistik.standartSapmaOndaBir(), 500'250, 5);
}

TEST(Istatistik, AyniDegerlerdeSapmaSifirdir)
{
    Istatistik istatistik;
    for (uint32_t i = 0U; i < 1000U; ++i)
    {
        istatistik.ekle(37U);
    }
    EXPECT_EQ(istatistik.ortalamaOndaBir(), 370);
    EXPECT_EQ(istatistik.standartSapmaOndaBir(), 0);
}

TEST(Istatistik, OlcumYokkenVeTekOlcumdeSapmaSifirdir)
{
    Istatistik istatistik;
    EXPECT_EQ(istatistik.ortalamaOndaBir(), 0);
    EXPECT_EQ(istatistik.standartSapmaOndaBir(), 0);
    istatistik.ekle(42U);
    EXPECT_EQ(istatistik.ortalamaOndaBir(), 420);
    EXPECT_EQ(istatistik.standartSapmaOndaBir(), 0);
}
