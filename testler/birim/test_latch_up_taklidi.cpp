/**
 * @file    test_latch_up_taklidi.cpp
 * @brief   enjeksiyon/latch_up_taklidi.hpp için birim testleri.
 */
#include "enjeksiyon/latch_up_taklidi.hpp"

#include "platform/masaustu/sahte_gpio.hpp"

#include <gtest/gtest.h>

using kupuydu::Sonuc;
using kupuydu::driver::GucOlcumu;
using kupuydu::driver::IGucOlcer;
using kupuydu::enjeksiyon::LatchUpTaklidi;
using kupuydu::masaustu::SahteGpio;

namespace
{

constexpr int32_t NORMAL_UA = 6'000;

class SahteSensor final : public IGucOlcer
{
  public:
    Sonuc oku(uint32_t, GucOlcumu& cikti) noexcept override
    {
        if (sonuc == Sonuc::BASARILI)
        {
            cikti = {3300, NORMAL_UA};
        }
        return sonuc;
    }

    Sonuc sonuc = Sonuc::BASARILI;
};

} // namespace

class LatchUpTaklidiTesti : public ::testing::Test
{
  protected:
    int32_t akim(uint32_t kanal)
    {
        GucOlcumu olcum;
        EXPECT_EQ(m_taklit.oku(kanal, olcum), Sonuc::BASARILI);
        return olcum.akimUa;
    }

    SahteSensor m_sensor;
    SahteGpio m_pinler[3]; // Pin 0 iken yük açık.
    LatchUpTaklidi m_taklit{m_sensor, {&m_pinler[0], &m_pinler[1], &m_pinler[2]}};
};

TEST_F(LatchUpTaklidiTesti, YalnizcaSecilenYukunAkimiArtar)
{
    EXPECT_EQ(akim(1U), NORMAL_UA);
    ASSERT_TRUE(m_taklit.baslat(1U));
    EXPECT_EQ(akim(0U), NORMAL_UA);
    EXPECT_EQ(akim(1U), NORMAL_UA + LatchUpTaklidi::EK_AKIM_UA);
    EXPECT_EQ(akim(1U), NORMAL_UA + LatchUpTaklidi::EK_AKIM_UA) << "Kendiliginden gecmemeli";
    EXPECT_EQ(akim(2U), NORMAL_UA);
}

TEST_F(LatchUpTaklidiTesti, GucKesilinceGecer)
{
    ASSERT_TRUE(m_taklit.baslat(1U));
    m_pinler[1].yaz(true);
    EXPECT_EQ(akim(1U), NORMAL_UA);
    m_pinler[1].yaz(false);
    EXPECT_EQ(akim(1U), NORMAL_UA);
}

TEST_F(LatchUpTaklidiTesti, KapaliVeyaOlmayanYuktaBaslamaz)
{
    m_pinler[2].yaz(true);
    EXPECT_FALSE(m_taklit.baslat(2U));
    EXPECT_FALSE(m_taklit.baslat(3U));
    m_pinler[2].yaz(false);
    EXPECT_EQ(akim(2U), NORMAL_UA);
}

TEST_F(LatchUpTaklidiTesti, SensorHatasiOlduguGibiIletilir)
{
    ASSERT_TRUE(m_taklit.baslat(0U));
    m_sensor.sonuc = Sonuc::DONANIM_HATASI;
    GucOlcumu olcum{1, 2};
    EXPECT_EQ(m_taklit.oku(0U, olcum), Sonuc::DONANIM_HATASI);
    EXPECT_EQ(olcum.akimUa, 2);
}
