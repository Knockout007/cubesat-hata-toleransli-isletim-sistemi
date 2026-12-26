/**
 * @file    test_ina3221_driver.cpp
 * @brief   driver/ina3221_driver.hpp için birim testleri.
 */
#include "driver/ina3221_driver.hpp"

#include "platform/masaustu/sahte_i2c.hpp"

#include <gtest/gtest.h>

using kupuydu::Sonuc;
using kupuydu::driver::GucOlcumu;
using kupuydu::driver::Ina3221Driver;
using kupuydu::masaustu::SahteI2c;

class Ina3221Testi : public ::testing::Test
{
  protected:
    static constexpr uint8_t ADRES = Ina3221Driver::VARSAYILAN_ADRES;

    void SetUp() override
    {
        m_hat.cihazEkle(ADRES, 2U);
        registerYaz(0xFEU, 0x5449U);
    }

    void registerYaz(uint8_t registerNo, uint16_t deger)
    {
        m_hat.bayt(ADRES, registerNo, 0U) = static_cast<uint8_t>(deger >> 8U);
        m_hat.bayt(ADRES, registerNo, 1U) = static_cast<uint8_t>(deger & 0xFFU);
    }

    uint32_t ayar() { return (m_hat.bayt(ADRES, 0U, 0U) * 256U) + m_hat.bayt(ADRES, 0U, 1U); }

    SahteI2c m_hat;
    Ina3221Driver m_driver{m_hat};
    GucOlcumu m_olcum;
};

TEST_F(Ina3221Testi, HerKanalKendiRegisterindanOkunur)
{
    for (uint8_t kanal = 0U; kanal < 3U; ++kanal)
    {
        // Ölçüm üst 13 bittedir: n adım, register'da n * 8 olarak durur.
        registerYaz(static_cast<uint8_t>(1U + (2U * kanal)), static_cast<uint16_t>((10U + kanal) * 8U));
        registerYaz(static_cast<uint8_t>(2U + (2U * kanal)), static_cast<uint16_t>((400U + kanal) * 8U));
    }
    for (uint32_t kanal = 0U; kanal < 3U; ++kanal)
    {
        ASSERT_EQ(m_driver.oku(kanal, m_olcum), Sonuc::BASARILI);
        // 0,1 ohm'da bir adım 40 uV / 0,1 ohm = 400 uA, gerilimde bir adım 8 mV.
        EXPECT_EQ(m_olcum.akimUa, static_cast<int32_t>((10U + kanal) * 400U));
        EXPECT_EQ(m_olcum.gerilimMv, static_cast<int32_t>((400U + kanal) * 8U));
    }
}

TEST_F(Ina3221Testi, TersAkimEksiOkunur)
{
    registerYaz(0x01U, 0xFFF8U); // -1 adım
    ASSERT_EQ(m_driver.oku(0U, m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(m_olcum.akimUa, -400);
}

TEST_F(Ina3221Testi, UcDegerlerTasmaz)
{
    registerYaz(0x01U, 0x7FF8U); // Veri sayfası: 163,8 mV tam ölçek.
    ASSERT_EQ(m_driver.oku(0U, m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(m_olcum.akimUa, 1'638'000);
}

TEST_F(Ina3221Testi, SontDegeriAkimiEtkiler)
{
    Ina3221Driver onMohm(m_hat, ADRES, 10U);
    registerYaz(0x01U, 8U);
    ASSERT_EQ(onMohm.oku(0U, m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(m_olcum.akimUa, 4000);
}

TEST_F(Ina3221Testi, IlkOkumadaSensorAyarlanir)
{
    ASSERT_EQ(m_driver.oku(0U, m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(ayar(), 0x7527U);
}

TEST_F(Ina3221Testi, HatadanSonraYenidenAyarlanir)
{
    ASSERT_EQ(m_driver.oku(0U, m_olcum), Sonuc::BASARILI);
    registerYaz(0x00U, 0x7127U); // Sensörün gücü kesilip geldi: ayarı fabrika değerine döndü.
    m_hat.hataVer(Sonuc::DONANIM_HATASI, 1U);
    EXPECT_EQ(m_driver.oku(0U, m_olcum), Sonuc::DONANIM_HATASI);
    EXPECT_EQ(m_driver.oku(0U, m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(ayar(), 0x7527U);
}

TEST_F(Ina3221Testi, BasarisizOkumaCiktiyiDegistirmez)
{
    m_olcum = {123, 456};
    m_hat.hataVer(Sonuc::ZAMAN_ASIMI, 1U);
    EXPECT_EQ(m_driver.oku(0U, m_olcum), Sonuc::ZAMAN_ASIMI);
    EXPECT_EQ(m_driver.oku(3U, m_olcum), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(m_olcum.gerilimMv, 123);
    EXPECT_EQ(m_olcum.akimUa, 456);
}

TEST_F(Ina3221Testi, BaskaCihazReddedilir)
{
    registerYaz(0xFEU, 0x1234U);
    EXPECT_EQ(m_driver.oku(0U, m_olcum), Sonuc::DONANIM_HATASI);
}
