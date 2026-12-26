/**
 * @file    test_reset_kaydi.cpp
 * @brief   hata_tolerans/reset_kaydi.hpp için birim testleri.
 */
#include "hata_tolerans/reset_kaydi.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::hata_tolerans::AcilisDurumu;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::hata_tolerans::ResetNedeni;

namespace
{

class SahteYedekBellek final : public kupuydu::driver::IYedekBellek
{
  public:
    uint32_t oku(uint32_t sira) const noexcept override { return kelimeler.at(sira); }
    void yaz(uint32_t sira, uint32_t deger) noexcept override { kelimeler.at(sira) = deger; }

    std::array<uint32_t, KELIME_SAYISI> kelimeler{};
};

} // namespace

class ResetKaydiTesti : public ::testing::Test
{
  protected:
    // Her açılışta nesne yeniden kurulur; kartta da RAM silinir, yalnızca yedek bellek kalır.
    AcilisDurumu ac(ResetNedeni neden) { return ResetKaydi(m_bellek).acilisiKaydet(neden); }

    SahteYedekBellek m_bellek;
};

TEST_F(ResetKaydiTesti, IlkGucAcilisiNormaldir)
{
    const AcilisDurumu durum = ac(ResetNedeni::GUC_ACILISI);
    EXPECT_EQ(durum.bootSayisi, 1U);
    EXPECT_EQ(durum.hizliResetSayisi, 0U);
    EXPECT_FALSE(durum.guvenliMod);
}

TEST_F(ResetKaydiTesti, SinirdaGuvenliModaGecer)
{
    ac(ResetNedeni::GUC_ACILISI);
    EXPECT_FALSE(ac(ResetNedeni::DONANIM_WATCHDOG).guvenliMod);
    EXPECT_FALSE(ac(ResetNedeni::YAZILIM).guvenliMod);

    const AcilisDurumu ucuncu = ac(ResetNedeni::DONANIM_WATCHDOG);
    EXPECT_TRUE(ucuncu.guvenliMod);
    EXPECT_EQ(ucuncu.bootSayisi, 4U);
}

// Güvenli modda da resetlenmeye devam eden kart normal moda dönmemeli.
TEST_F(ResetKaydiTesti, GuvenliModdaGelenResetlerGuvenliModdaKalir)
{
    for (uint32_t i = 0U; i < ResetKaydi::HIZLI_RESET_SINIRI; ++i)
    {
        ac(ResetNedeni::DONANIM_WATCHDOG);
    }
    EXPECT_TRUE(ac(ResetNedeni::DONANIM_WATCHDOG).guvenliMod);
}

TEST_F(ResetKaydiTesti, KararliCalismaAradakiResetleriSifirlar)
{
    for (uint32_t i = 0U; i < 10U; ++i)
    {
        EXPECT_FALSE(ac(ResetNedeni::DONANIM_WATCHDOG).guvenliMod);
        ResetKaydi(m_bellek).kararliCalisiyor();
    }
}

TEST_F(ResetKaydiTesti, InsanMudahalesiHataSayaciniSifirlar)
{
    for (const ResetNedeni neden : {ResetNedeni::RESET_DUGMESI, ResetNedeni::GUC_ACILISI})
    {
        ac(ResetNedeni::DONANIM_WATCHDOG);
        ac(ResetNedeni::DONANIM_WATCHDOG);
        EXPECT_EQ(ac(neden).hizliResetSayisi, 0U);
    }
}

TEST_F(ResetKaydiTesti, NedeniBilinmeyenResetHataSayilir)
{
    EXPECT_EQ(ac(ResetNedeni::BILINMIYOR).hizliResetSayisi, 1U);
    EXPECT_EQ(ac(static_cast<ResetNedeni>(200U)).hizliResetSayisi, 2U);
}

TEST_F(ResetKaydiTesti, TekKopyaBozulursaSayaclarDogruKalir)
{
    ac(ResetNedeni::GUC_ACILISI);
    ac(ResetNedeni::DONANIM_WATCHDOG);
    m_bellek.kelimeler[1U] ^= 1U << 9U; // Boot sayacının bir kopyası.
    m_bellek.kelimeler[5U] ^= 1U << 1U; // Hızlı reset sayacının bir kopyası.

    const AcilisDurumu durum = ac(ResetNedeni::DONANIM_WATCHDOG);
    EXPECT_EQ(durum.bootSayisi, 3U);
    EXPECT_EQ(durum.hizliResetSayisi, 2U);
    EXPECT_EQ(m_bellek.kelimeler[1U], 3U); // Bozuk kopya da onarıldı.
}

TEST_F(ResetKaydiTesti, SayacKurtarilamazsaGuvenliModaGecer)
{
    ac(ResetNedeni::GUC_ACILISI);
    m_bellek.kelimeler[3U] = 7U;
    m_bellek.kelimeler[4U] = 8U;

    EXPECT_TRUE(ac(ResetNedeni::DONANIM_WATCHDOG).guvenliMod);
}
