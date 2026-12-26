/**
 * @file    test_komut_suzgeci.cpp
 * @brief   Kaydedilip yeniden gönderilen komutların reddi için birim testleri.
 */
#include "guvenlik/komut_suzgeci.hpp"

#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "platform/masaustu/sahte_isaret_bellegi.hpp"

#include <gtest/gtest.h>

#include <vector>

using kupuydu::Sonuc;
using kupuydu::guvenlik::DonemDefteri;
using kupuydu::guvenlik::KomutSuzgeci;
using kupuydu::guvenlik::NonceSayaci;
using kupuydu::masaustu::bellekBitiniCevir;
using kupuydu::masaustu::degerBiti;
using kupuydu::masaustu::SahteIsaretBellegi;
using kupuydu::telemetri::Paket;
using kupuydu::telemetri::PaketTuru;
using Baytlar = std::vector<uint8_t>;

namespace
{

constexpr uint32_t SAYAC_BIT = 64U;
constexpr uint32_t KOPYA_SAYISI = 3U;

// Reset, aynı Flash ile yeni bir Kart kurmak demektir.
struct Kart
{
    explicit Kart(SahteIsaretBellegi& flash) : defter(flash), sayac(defter), suzgec(sayac)
    {
        EXPECT_EQ(sayac.yeniDonem(donem), Sonuc::BASARILI);
    }

    // TMR kopyaları nesnenin sonunda art arda durur.
    void kopyayiBoz(uint32_t kopya, uint32_t bit)
    {
        constexpr uint32_t KOPYALARIN_YERI = degerBiti<KomutSuzgeci>() - (KOPYA_SAYISI * SAYAC_BIT);
        bellekBitiniCevir(suzgec, KOPYALARIN_YERI + (kopya * SAYAC_BIT) + bit);
    }

    uint32_t donem = 0U;
    DonemDefteri defter;
    NonceSayaci sayac;
    KomutSuzgeci suzgec;
};

Paket komut(uint64_t sayac, uint32_t donem, const Baytlar& yuk = {})
{
    Paket paket{PaketTuru::MOD_SINIRLA, sayac, {}};
    for (uint32_t i = 0U; i < 4U; ++i)
    {
        EXPECT_EQ(paket.yuk.ekle(static_cast<uint8_t>(donem >> (8U * i))), Sonuc::BASARILI);
    }
    for (const uint8_t bayt : yuk)
    {
        EXPECT_EQ(paket.yuk.ekle(bayt), Sonuc::BASARILI);
    }
    return paket;
}

bool kabulMu(Kart& kart, Paket paket)
{
    return kart.suzgec.kabulEt(paket);
}

class KomutSuzgeciTesti : public ::testing::Test
{
  protected:
    SahteIsaretBellegi m_flash{64U};
    Kart m_kart{m_flash};
};

} // namespace

TEST_F(KomutSuzgeciTesti, YeniKomutunBasindakiDonemCikarilir)
{
    Paket paket = komut(10U, m_kart.donem, {0xAAU, 0xBBU});
    ASSERT_TRUE(m_kart.suzgec.kabulEt(paket));
    ASSERT_EQ(paket.yuk.boyut(), 2U);
    EXPECT_EQ(paket.yuk.veri()[0], 0xAAU);
    EXPECT_EQ(paket.yuk.veri()[1], 0xBBU);
}

TEST_F(KomutSuzgeciTesti, TekrarlananVeEskiKomutReddedilir)
{
    EXPECT_TRUE(kabulMu(m_kart, komut(10U, m_kart.donem)));
    EXPECT_FALSE(kabulMu(m_kart, komut(10U, m_kart.donem)));
    EXPECT_FALSE(kabulMu(m_kart, komut(9U, m_kart.donem)));
    EXPECT_TRUE(kabulMu(m_kart, komut(1000U, m_kart.donem)))
        << "kaybolan komutlar yuzunden sayac atlayabilir";
}

TEST_F(KomutSuzgeciTesti, ResettenSonraEskiKomutlarReddedilir)
{
    const Paket eski = komut(10U, m_kart.donem);
    EXPECT_TRUE(kabulMu(m_kart, eski));
    Kart yeni(m_flash);
    EXPECT_FALSE(kabulMu(yeni, eski));
    EXPECT_TRUE(kabulMu(yeni, komut(11U, yeni.donem)));
}

// Reddedilen komutun sayacı kaydedilseydi arkasından gelen doğru komut da reddedilirdi.
TEST_F(KomutSuzgeciTesti, ReddedilenKomutHicbirSeyiDegistirmez)
{
    Paket yanlis = komut(1000U, m_kart.donem + 1U, {1U});
    EXPECT_FALSE(m_kart.suzgec.kabulEt(yanlis));
    EXPECT_EQ(yanlis.yuk.boyut(), 5U);
    Paket kisa{PaketTuru::DURUM_ISTE, 1000U, {}};
    EXPECT_FALSE(m_kart.suzgec.kabulEt(kisa));
    EXPECT_TRUE(kabulMu(m_kart, komut(1U, m_kart.donem)));
}

TEST_F(KomutSuzgeciTesti, TekKopyaBozulursaTekrarYineReddedilir)
{
    for (uint32_t kopya = 0U; kopya < KOPYA_SAYISI; ++kopya)
    {
        for (uint32_t bit = 0U; bit < SAYAC_BIT; ++bit)
        {
            SahteIsaretBellegi flash(64U);
            Kart kart(flash);
            ASSERT_TRUE(kabulMu(kart, komut(10U, kart.donem)));
            kart.kopyayiBoz(kopya, bit);
            EXPECT_FALSE(kabulMu(kart, komut(10U, kart.donem)));
            EXPECT_TRUE(kabulMu(kart, komut(11U, kart.donem)));
        }
    }
}

TEST_F(KomutSuzgeciTesti, KopyalarKurtarilamazsaButunEskiKomutlarGecersizKalir)
{
    const Paket eski = komut(10U, m_kart.donem);
    ASSERT_TRUE(kabulMu(m_kart, eski));
    m_kart.kopyayiBoz(0U, 1U);
    m_kart.kopyayiBoz(1U, 2U);
    EXPECT_FALSE(kabulMu(m_kart, komut(11U, m_kart.donem)));
    EXPECT_FALSE(kabulMu(m_kart, eski));
    EXPECT_TRUE(kabulMu(m_kart, komut(12U, m_kart.donem + 1U)));
}
