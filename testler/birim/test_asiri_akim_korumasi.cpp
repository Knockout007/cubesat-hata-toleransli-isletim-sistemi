/**
 * @file    test_asiri_akim_korumasi.cpp
 * @brief   alt_sistemler/guc/asiri_akim_korumasi.hpp için birim testleri.
 */
#include "alt_sistemler/guc/asiri_akim_korumasi.hpp"

#include <gtest/gtest.h>

using kupuydu::alt_sistemler::AsiriAkimKorumasi;
using kupuydu::alt_sistemler::YUK_SAYISI;
using kupuydu::alt_sistemler::YukKanali;

namespace
{

constexpr uint32_t TUR_MS = 500U;
constexpr int32_t NORMAL_UA = 6'000;
constexpr int32_t ASIRI_UA = 46'000;

} // namespace

class AsiriAkimTesti : public ::testing::Test
{
  protected:
    void turAt(int32_t isiticiUa, uint32_t gecenMs = TUR_MS)
    {
        const AsiriAkimKorumasi::Olcumler olcumler{{{3300, NORMAL_UA}, {3300, isiticiUa}, {3300, NORMAL_UA}}};
        m_koruma.ilerlet(gecenMs, &olcumler);
    }

    bool kesikMi() const { return m_koruma.kesikMi(YukKanali::ISITICI); }

    // Yük kesikken geçen süre. Yük açılınca durur.
    uint32_t acilanaKadarBekle()
    {
        uint32_t sure = 0U;
        while (kesikMi())
        {
            turAt(0);
            sure += TUR_MS;
        }
        return sure;
    }

    AsiriAkimKorumasi m_koruma;
};

TEST_F(AsiriAkimTesti, EsigeKadarOlanAkimKesilmez)
{
    turAt(AsiriAkimKorumasi::ESIK_UA);
    EXPECT_FALSE(kesikMi());
    turAt(AsiriAkimKorumasi::ESIK_UA + 1);
    EXPECT_TRUE(kesikMi());
}

TEST_F(AsiriAkimTesti, YalnizcaAsiriAkimCekenYukKesilir)
{
    turAt(ASIRI_UA);
    EXPECT_FALSE(m_koruma.kesikMi(YukKanali::RADYO));
    EXPECT_TRUE(m_koruma.kesikMi(YukKanali::ISITICI));
    EXPECT_FALSE(m_koruma.kesikMi(YukKanali::FAYDALI_YUK));

    const auto durum = m_koruma.durumlar()[1];
    EXPECT_TRUE(durum.kesik);
    EXPECT_EQ(durum.olaySayisi, 1U);
    EXPECT_EQ(durum.sonAkimUa, ASIRI_UA);
}

TEST_F(AsiriAkimTesti, YukBeklemeSuresiDoluncaAcilir)
{
    turAt(ASIRI_UA);
    EXPECT_EQ(acilanaKadarBekle(), AsiriAkimKorumasi::BEKLEME_MS);
    turAt(NORMAL_UA);
    EXPECT_FALSE(kesikMi());
    EXPECT_EQ(m_koruma.durumlar()[1].olaySayisi, 1U);
}

TEST_F(AsiriAkimTesti, OlcumAlinamazsaYukKesilmezAmaKesikYukYineAcilir)
{
    m_koruma.ilerlet(TUR_MS, nullptr);
    EXPECT_FALSE(kesikMi());
    turAt(ASIRI_UA);
    m_koruma.ilerlet(AsiriAkimKorumasi::BEKLEME_MS, nullptr);
    EXPECT_FALSE(kesikMi());
}

TEST_F(AsiriAkimTesti, GecmeyenHatadaDenemelerSeyreklesir)
{
    for (uint32_t olay = 1U; olay <= AsiriAkimKorumasi::ART_ARDA_SINIRI + 1U; ++olay)
    {
        turAt(ASIRI_UA);
        ASSERT_TRUE(kesikMi());
        const uint32_t beklenen = (olay < AsiriAkimKorumasi::ART_ARDA_SINIRI)
                                      ? AsiriAkimKorumasi::BEKLEME_MS
                                      : AsiriAkimKorumasi::UZUN_BEKLEME_MS;
        EXPECT_EQ(acilanaKadarBekle(), beklenen) << "olay " << olay;
    }
}

TEST_F(AsiriAkimTesti, SorunsuzCalisanYukunGecmisiSilinir)
{
    for (uint32_t olay = 0U; olay < 2U * AsiriAkimKorumasi::ART_ARDA_SINIRI; ++olay)
    {
        turAt(ASIRI_UA);
        EXPECT_EQ(acilanaKadarBekle(), AsiriAkimKorumasi::BEKLEME_MS);
        turAt(NORMAL_UA, AsiriAkimKorumasi::IYILESME_MS);
    }
    EXPECT_EQ(m_koruma.durumlar()[1].olaySayisi, 2U * AsiriAkimKorumasi::ART_ARDA_SINIRI);
}

TEST(YukKanali, AdlariVar)
{
    using kupuydu::alt_sistemler::yukKanaliAdi;
    EXPECT_STREQ(yukKanaliAdi(YukKanali::RADYO), "radyo");
    EXPECT_STREQ(yukKanaliAdi(YukKanali::ISITICI), "isitici");
    EXPECT_STREQ(yukKanaliAdi(YukKanali::FAYDALI_YUK), "faydali yuk");
    EXPECT_STREQ(yukKanaliAdi(static_cast<YukKanali>(YUK_SAYISI)), "gecersiz");
}
