/**
 * @file    test_simulasyon.cpp
 * @brief   Masaüstü simülatörünün deney fonksiyonları için birim testleri.
 *
 * @details Deneylerin küçültülmüş halleri çalıştırılır. Seed sabit olduğu için sonuçlar her koşuda aynıdır.
 */
#include "platform/masaustu/deney_d1.hpp"
#include "platform/masaustu/deney_d2.hpp"
#include "platform/masaustu/deney_d3.hpp"
#include "platform/masaustu/rastgele_uretec.hpp"

#include <gtest/gtest.h>

#include <cmath>

using namespace kupuydu::masaustu;

namespace
{
constexpr uint64_t SEED = 7U;
}

TEST(RastgeleUretec, AyniSeedVeAkisAyniDiziyiUretir)
{
    RastgeleUretec ilk(SEED, 1U);
    RastgeleUretec ikinci(SEED, 1U);
    RastgeleUretec baskaAkis(SEED, 2U);
    uint32_t farkli = 0U;

    for (uint32_t i = 0U; i < 100U; ++i)
    {
        const uint32_t deger = ilk.kelime();
        ASSERT_EQ(deger, ikinci.kelime());
        farkli += (deger != baskaAkis.kelime()) ? 1U : 0U;
    }
    EXPECT_GT(farkli, 95U);
}

TEST(RastgeleUretec, PoissonOrtalamasiVeVaryansiDogrudur)
{
    constexpr uint32_t ORNEK = 200000U;
    constexpr double ORTALAMA = 2.5;
    RastgeleUretec uretec(SEED, 0U);
    double toplam = 0.0;
    double kareToplam = 0.0;

    for (uint32_t i = 0U; i < ORNEK; ++i)
    {
        const double olay = uretec.poisson(ORTALAMA);
        toplam += olay;
        kareToplam += olay * olay;
    }

    const double ortalama = toplam / ORNEK;
    EXPECT_NEAR(ortalama, ORTALAMA, 0.02);
    EXPECT_NEAR(kareToplam / ORNEK - ortalama * ortalama, ORTALAMA, 0.05);
}

TEST(DeneyD1, BasariOlcutleriSaglanir)
{
    const auto satirlar = deneyD1({20U, 100U}, SEED);

    EXPECT_EQ(satirlar[0].deneme, 20U * 39U);
    EXPECT_EQ(satirlar[0].duzeltildi, satirlar[0].deneme);
    EXPECT_EQ(satirlar[1].deneme, 20U * 741U);
    EXPECT_EQ(satirlar[1].algilandi, satirlar[1].deneme);
    EXPECT_EQ(satirlar[2].deneme, 20U * 100U);
    EXPECT_EQ(satirlar[2].farkEdilmedi, 0U);
}

// Küçük olasılıklarda formül, elle türetilen yaklaşık değere (C(39,2) x (lambda T)^2) inmeli.
TEST(DeneyD2, TeorikOlasilikKucukOrandaYaklasikFormuleUyar)
{
    const double lambdaT = 1e-8;

    EXPECT_NEAR(kelimeKayipOlasiligi(1e-9, 10.0) / (741.0 * lambdaT * lambdaT), 1.0, 1e-5);
}

TEST(DeneyD2, TeorikOlasilikBuyukOrandaDogrudanHesaplaAynidir)
{
    const double q = 0.5 * (1.0 - std::exp(-2.0 * 0.05));
    const double beklenen = 1.0 - std::pow(1.0 - q, 39.0) - 39.0 * q * std::pow(1.0 - q, 38.0);

    EXPECT_NEAR(kelimeKayipOlasiligi(0.005, 10.0), beklenen, 1e-12);
}

// Kayıp sayısı Poisson dağılır; ölçüm ile teori arasındaki fark dört standart sapmayı aşmamalı.
TEST(DeneyD2, SimulasyonTeoriyleOrtusur)
{
    D2Ayar ayar;
    ayar.kelimeSayisi = 128U;
    ayar.kosuSayisi = 200U;
    ayar.hedefKayip = 5.0;

    const D2Satiri satir = deneyD2(ayar, 1e-5, 300.0, SEED, 0U);

    const double beklenen = satir.teorikOran * satir.toplamSureS;
    const double olculen = static_cast<double>(satir.algilananKayip + satir.sessizKayip);
    EXPECT_GT(beklenen, 900.0);
    EXPECT_NEAR(olculen, beklenen, 4.0 * std::sqrt(beklenen));
}

TEST(DeneyD2, AyniSeedAyniSonucuVerir)
{
    D2Ayar ayar;
    ayar.kelimeSayisi = 64U;
    ayar.kosuSayisi = 20U;

    const D2Satiri ilk = deneyD2(ayar, 1e-5, 1000.0, SEED, 3U);
    const D2Satiri ikinci = deneyD2(ayar, 1e-5, 1000.0, SEED, 3U);

    EXPECT_EQ(ilk.enjekteEdilen, ikinci.enjekteEdilen);
    EXPECT_EQ(ilk.algilananKayip, ikinci.algilananKayip);
    EXPECT_EQ(ilk.sessizKayip, ikinci.sessizKayip);
}

TEST(DeneyD3, HataYoksaHerOkumaDogrudur)
{
    const D3Sonucu sonuc = deneyD3({2U, 100U, 10U}, 0.0, SEED, 0U);

    for (const D3Sayaci& sayac : {sonuc.korumasiz.toplam, sonuc.tmr.toplam, sonuc.tmrOnarimli.toplam})
    {
        EXPECT_EQ(sayac.okuma, 2U * 100U * 5U);
        EXPECT_EQ(sayac.sessizYanlis, 0U);
        EXPECT_EQ(sayac.duzeltilemedi, 0U);
    }
}

TEST(DeneyD3, TmrVeOnarimYanlisOkumayiAzaltir)
{
    const D3Sonucu sonuc = deneyD3({200U, 1000U, 10U}, 3e-5, SEED, 0U);

    EXPECT_GT(sonuc.korumasiz.toplam.sessizOran(), 10.0 * sonuc.tmr.toplam.sessizOran());
    EXPECT_GT(sonuc.korumasiz.toplam.basarisizOran(), sonuc.tmr.toplam.basarisizOran());
    EXPECT_GT(sonuc.tmr.toplam.basarisizOran(), 10.0 * sonuc.tmrOnarimli.toplam.basarisizOran());
}

// Standart hata, deney farklı seed'lerle tekrarlandığında oranın gerçekte ne kadar oynadığını vermeli.
TEST(DeneyD3, StandartHataTekrarlarArasiYayilimaUyar)
{
    constexpr uint32_t TEKRAR = 60U;
    double toplam = 0.0;
    double kareToplam = 0.0;
    double hataToplami = 0.0;

    for (uint32_t tekrar = 0U; tekrar < TEKRAR; ++tekrar)
    {
        const D3Ozeti ozet = deneyD3({50U, 300U, 10U}, 3e-5, SEED, tekrar).korumasiz;
        const double oran = ozet.toplam.sessizOran();
        toplam += oran;
        kareToplam += oran * oran;
        hataToplami += ozet.sessizHata;
    }

    const double ortalama = toplam / TEKRAR;
    const double yayilim = std::sqrt((kareToplam - TEKRAR * ortalama * ortalama) / (TEKRAR - 1U));
    EXPECT_NEAR(hataToplami / TEKRAR / yayilim, 1.0, 0.3);
}
