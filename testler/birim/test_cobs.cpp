/**
 * @file    test_cobs.cpp
 * @brief   Cobs için birim testleri.
 */
#include "telemetri/cobs.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

using kupuydu::Sonuc;
using kupuydu::telemetri::Cobs;
using Baytlar = std::vector<uint8_t>;

namespace
{

Baytlar kodla(const Baytlar& veri)
{
    Baytlar cikti(veri.size() + Cobs::EK_BAYT);
    EXPECT_EQ(Cobs::kodla(veri.data(), static_cast<uint32_t>(veri.size()), cikti.data(),
                          static_cast<uint32_t>(cikti.size())),
              Sonuc::BASARILI);
    return cikti;
}

Sonuc coz(const Baytlar& kodlu, Baytlar& cikti)
{
    cikti.assign(kodlu.empty() ? 0U : (kodlu.size() - Cobs::EK_BAYT), 0U);
    return Cobs::coz(kodlu.data(), static_cast<uint32_t>(kodlu.size()), cikti.data(),
                     static_cast<uint32_t>(cikti.size()));
}

} // namespace

TEST(Cobs, BilinenOrnekler)
{
    EXPECT_EQ(kodla({}), (Baytlar{0x01}));
    EXPECT_EQ(kodla({0x00}), (Baytlar{0x01, 0x01}));
    EXPECT_EQ(kodla({0x00, 0x00}), (Baytlar{0x01, 0x01, 0x01}));
    EXPECT_EQ(kodla({0x11, 0x22, 0x00, 0x33}), (Baytlar{0x03, 0x11, 0x22, 0x02, 0x33}));
}

// Her uzunluk ve sıfırların her türlü yeri: kodlu veride sıfır olmamalı ve veri aynen geri gelmeli.
TEST(Cobs, HerUzunluktaGeriCozulur)
{
    for (uint32_t uzunluk = 0U; uzunluk <= Cobs::EN_UZUN_VERI; ++uzunluk)
    {
        for (const uint32_t sifirAraligi : {1U, 2U, 7U, 1000U})
        {
            Baytlar veri(uzunluk);
            for (uint32_t i = 0U; i < uzunluk; ++i)
            {
                veri[i] = ((i % sifirAraligi) == 0U) ? uint8_t{0U} : static_cast<uint8_t>(i | 1U);
            }
            const Baytlar kodlu = kodla(veri);
            ASSERT_EQ(std::count(kodlu.begin(), kodlu.end(), uint8_t{0U}), 0);
            Baytlar geri;
            ASSERT_EQ(coz(kodlu, geri), Sonuc::BASARILI);
            ASSERT_EQ(geri, veri) << uzunluk << " bayt, aralik " << sifirAraligi;
        }
    }
}

TEST(Cobs, UzunVeriVeKucukBufferReddedilir)
{
    const Baytlar veri(Cobs::EN_UZUN_VERI + 1U, 0x55U);
    Baytlar cikti(veri.size() + 1U);
    EXPECT_EQ(Cobs::kodla(veri.data(), static_cast<uint32_t>(veri.size()), cikti.data(),
                          static_cast<uint32_t>(cikti.size())),
              Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(Cobs::kodla(veri.data(), 4U, cikti.data(), 4U), Sonuc::GECERSIZ_PARAMETRE);
    const Baytlar kodlu{0x03, 0x11, 0x22};
    EXPECT_EQ(Cobs::coz(kodlu.data(), 3U, cikti.data(), 1U), Sonuc::GECERSIZ_PARAMETRE);
}

TEST(Cobs, GecersizKodReddedilir)
{
    Baytlar cikti;
    EXPECT_EQ(coz({}, cikti), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(coz({0x00}, cikti), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(coz({0x03, 0x00, 0x22}, cikti), Sonuc::GECERSIZ_PARAMETRE); // İçinde sıfır var.
    EXPECT_EQ(coz({0x05, 0x11, 0x22}, cikti),
              Sonuc::GECERSIZ_PARAMETRE); // Uzaklık verinin dışını gösteriyor.
    EXPECT_EQ(coz({0x03, 0x11, 0x22, 0x05, 0x33}, cikti), Sonuc::GECERSIZ_PARAMETRE);
}
