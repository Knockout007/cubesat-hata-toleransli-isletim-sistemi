/**
 * @file    test_bmp180_driver.cpp
 * @brief   driver/bmp180_driver.hpp için birim testleri. Beklenen değerler veri sayfasındaki hesap örneğidir.
 */
#include "driver/bmp180_driver.hpp"

#include "platform/masaustu/sahte_i2c.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

using kupuydu::Sonuc;
using kupuydu::driver::Bmp180Driver;
using kupuydu::driver::Bmp180Ornekleme;
using kupuydu::driver::CevreOlcumu;
using kupuydu::driver::IGecikme;
using kupuydu::masaustu::SahteI2c;

namespace
{

constexpr uint8_t ADRES = Bmp180Driver::ADRES;
constexpr uint8_t KOMUT = 0xF4U;

// Sensörün zamanla davranışını taklit eder: sonuç ancak yeterince beklenince hazır olur.
class OlcenSensor final : public IGecikme
{
  public:
    explicit OlcenSensor(SahteI2c& hat) : m_hat(hat) {}

    void bekle(uint32_t sureMs) noexcept override
    {
        const uint8_t komut = m_hat.bayt(ADRES, KOMUT);
        const bool sicaklikMi = komut == 0x2EU;
        const uint32_t oss = komut >> 6U;
        constexpr std::array<uint32_t, 4U> BASINC_SURESI_US{4500U, 7500U, 13500U, 25500U};
        const uint32_t gerekenUs = sicaklikMi ? 4500U : BASINC_SURESI_US[oss];
        if (bozuk || ((sureMs * 1000U) < gerekenUs))
        {
            return;
        }
        const uint32_t sonuc = sicaklikMi ? (hamSicaklik << 8U) : (hamBasinc << (8U - oss));
        m_hat.bayt(ADRES, 0xF6U) = static_cast<uint8_t>(sonuc >> 16U);
        m_hat.bayt(ADRES, 0xF7U) = static_cast<uint8_t>((sonuc >> 8U) & 0xFFU);
        m_hat.bayt(ADRES, 0xF8U) = static_cast<uint8_t>(sonuc & 0xFFU);
        m_hat.bayt(ADRES, KOMUT) = static_cast<uint8_t>(komut & ~0x20U);
    }

    uint32_t hamSicaklik = 27898U;
    uint32_t hamBasinc = 23843U;
    bool bozuk = false;

  private:
    SahteI2c& m_hat;
};

} // namespace

class Bmp180Testi : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        m_hat.cihazEkle(ADRES, 1U);
        m_hat.bayt(ADRES, 0xD0U) = 0x55U;
        constexpr std::array<int32_t, 11U> KATSAYILAR{408,  -72, -14383, 32741, 32757, 23153,
                                                      6190, 4,   -32768, -8711, 2868};
        for (std::size_t i = 0U; i < KATSAYILAR.size(); ++i)
        {
            katsayiYaz(i, static_cast<uint16_t>(KATSAYILAR[i]));
        }
    }

    void katsayiYaz(std::size_t sira, uint16_t deger)
    {
        m_hat.bayt(ADRES, static_cast<uint8_t>(0xAAU + (2U * sira))) = static_cast<uint8_t>(deger >> 8U);
        m_hat.bayt(ADRES, static_cast<uint8_t>(0xABU + (2U * sira))) = static_cast<uint8_t>(deger & 0xFFU);
    }

    SahteI2c m_hat;
    OlcenSensor m_sensor{m_hat};
    Bmp180Driver m_driver{m_hat, m_sensor, Bmp180Ornekleme::BIR};
    CevreOlcumu m_olcum;
};

TEST_F(Bmp180Testi, VeriSayfasindakiOrnekDogruHesaplanir)
{
    ASSERT_EQ(m_driver.oku(m_olcum), Sonuc::BASARILI);
    EXPECT_EQ(m_olcum.sicaklikOndaC, 150);
    EXPECT_EQ(m_olcum.basincPa, 69964);
}

TEST_F(Bmp180Testi, HerOrneklemeYeterinceBekler)
{
    for (const auto ornekleme :
         {Bmp180Ornekleme::BIR, Bmp180Ornekleme::IKI, Bmp180Ornekleme::DORT, Bmp180Ornekleme::SEKIZ})
    {
        m_sensor.hamBasinc = 23843U << static_cast<uint32_t>(ornekleme);
        Bmp180Driver driver(m_hat, m_sensor, ornekleme);
        ASSERT_EQ(driver.oku(m_olcum), Sonuc::BASARILI);
        // Aynı basınç: örnekleme yalnızca yuvarlamayı değiştirir.
        EXPECT_NEAR(m_olcum.basincPa, 69964, 5);
    }
}

TEST_F(Bmp180Testi, BitmeyenOlcumZamanAsimiVerir)
{
    m_sensor.bozuk = true;
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::ZAMAN_ASIMI);
}

TEST_F(Bmp180Testi, GecersizKalibrasyonReddedilir)
{
    katsayiYaz(4U, 0xFFFFU);
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
    katsayiYaz(4U, 0U);
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
}

TEST_F(Bmp180Testi, SifiraBolmeHataSayilir)
{
    katsayiYaz(10U, 1U);
    m_sensor.hamSicaklik = 23152U; // X1 = -1, MD = 1
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
}

TEST_F(Bmp180Testi, AralikDisiSonucReddedilir)
{
    m_olcum = {1, 2};
    m_sensor.hamBasinc = 0U;
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
    EXPECT_EQ(m_olcum.sicaklikOndaC, 1);
    EXPECT_EQ(m_olcum.basincPa, 2);
}

TEST_F(Bmp180Testi, BaskaCihazReddedilir)
{
    m_hat.bayt(ADRES, 0xD0U) = 0x58U; // BMP280
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
}

TEST_F(Bmp180Testi, HatadanSonraKalibrasyonYenidenOkunur)
{
    ASSERT_EQ(m_driver.oku(m_olcum), Sonuc::BASARILI);
    m_hat.hataVer(Sonuc::DONANIM_HATASI, 1U);
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
    m_hat.bayt(ADRES, 0xD0U) = 0U; // Yeniden tanıma yapılmasaydı bu fark edilmezdi.
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::DONANIM_HATASI);
    m_hat.bayt(ADRES, 0xD0U) = 0x55U;
    EXPECT_EQ(m_driver.oku(m_olcum), Sonuc::BASARILI);
}
