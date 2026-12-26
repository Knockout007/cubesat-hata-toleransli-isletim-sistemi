/**
 * @file    test_sahte_donanim.cpp
 * @brief   Sahte I2C, GPIO ve UART'ın driver arayüzlerine uyduğunu doğrular. Driver testleri bunlara dayanır.
 */
#include "platform/masaustu/sahte_gpio.hpp"
#include "platform/masaustu/sahte_i2c.hpp"
#include "platform/masaustu/sahte_uart.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::Sonuc;
using kupuydu::driver::IGpio;
using kupuydu::driver::II2c;
using kupuydu::masaustu::SahteGpio;
using kupuydu::masaustu::SahteI2c;
using kupuydu::masaustu::SahteUart;

namespace
{

constexpr uint8_t BIR_BAYTLIK = 0x77U; // BMP180'in adresi
constexpr uint8_t IKI_BAYTLIK = 0x40U; // INA3221'in adresi

} // namespace

class SahteI2cTesti : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        m_sahte.cihazEkle(BIR_BAYTLIK, 1U);
        m_sahte.cihazEkle(IKI_BAYTLIK, 2U);
    }

    SahteI2c m_sahte;
    II2c& m_hat = m_sahte;
};

TEST_F(SahteI2cTesti, YazilanDegerGeriOkunur)
{
    const std::array<uint8_t, 2U> yazilan{0x12U, 0x34U};
    std::array<uint8_t, 2U> okunan{};
    EXPECT_EQ(m_hat.yaz(IKI_BAYTLIK, 0x07U, yazilan.data(), 2U), Sonuc::BASARILI);
    EXPECT_EQ(m_hat.oku(IKI_BAYTLIK, 0x07U, okunan.data(), 2U), Sonuc::BASARILI);
    EXPECT_EQ(okunan, yazilan);
}

TEST_F(SahteI2cTesti, BirBaytlikRegisterlarArdArdaOkunur)
{
    m_sahte.bayt(BIR_BAYTLIK, 0xAAU) = 1U;
    m_sahte.bayt(BIR_BAYTLIK, 0xABU) = 2U;
    std::array<uint8_t, 2U> okunan{};
    EXPECT_EQ(m_hat.oku(BIR_BAYTLIK, 0xAAU, okunan.data(), 2U), Sonuc::BASARILI);
    EXPECT_EQ(okunan, (std::array<uint8_t, 2U>{1U, 2U}));
}

TEST_F(SahteI2cTesti, IkiBaytlikRegisterKomsusunuEtkilemez)
{
    const std::array<uint8_t, 2U> yazilan{0xFFU, 0xFFU};
    EXPECT_EQ(m_hat.yaz(IKI_BAYTLIK, 1U, yazilan.data(), 2U), Sonuc::BASARILI);
    EXPECT_EQ(m_sahte.bayt(IKI_BAYTLIK, 0U, 1U), 0U);
    EXPECT_EQ(m_sahte.bayt(IKI_BAYTLIK, 2U, 0U), 0U);
}

TEST_F(SahteI2cTesti, OlmayanCihazCevapVermez)
{
    uint8_t veri = 0xA5U;
    EXPECT_EQ(m_hat.oku(0x10U, 0U, &veri, 1U), Sonuc::DONANIM_HATASI);
    EXPECT_EQ(veri, 0xA5U);
}

TEST_F(SahteI2cTesti, GecersizParametreReddedilir)
{
    uint8_t veri = 0U;
    EXPECT_EQ(m_hat.oku(BIR_BAYTLIK, 0U, nullptr, 1U), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(m_hat.yaz(BIR_BAYTLIK, 0U, &veri, 0U), Sonuc::GECERSIZ_PARAMETRE);
}

TEST_F(SahteI2cTesti, IstenenKadarHataVerir)
{
    m_sahte.hataVer(Sonuc::ZAMAN_ASIMI, 1U);
    uint8_t veri = 0U;
    EXPECT_EQ(m_hat.oku(BIR_BAYTLIK, 0U, &veri, 1U), Sonuc::ZAMAN_ASIMI);
    EXPECT_EQ(m_hat.oku(BIR_BAYTLIK, 0U, &veri, 1U), Sonuc::BASARILI);
}

TEST(SahteGpio, YazilanSeviyeOkunur)
{
    SahteGpio sahte;
    IGpio& pin = sahte;
    EXPECT_FALSE(pin.oku());
    pin.yaz(true);
    EXPECT_TRUE(pin.oku());
    EXPECT_EQ(sahte.yazmaSayisi(), 1U);
}

TEST(SahteUart, GonderilenlerBirikir)
{
    SahteUart uart;
    const std::array<uint8_t, 2U> veri{'o', 'k'};
    EXPECT_EQ(uart.gonder(veri.data(), 2U), Sonuc::BASARILI);
    EXPECT_EQ(uart.gonder(veri.data(), 1U), Sonuc::BASARILI);
    EXPECT_EQ(uart.metin(), "oko");
}
