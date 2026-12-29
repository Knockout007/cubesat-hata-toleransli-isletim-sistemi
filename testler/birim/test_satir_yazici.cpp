/**
 * @file    test_satir_yazici.cpp
 * @brief   ortak/satir_yazici.hpp için birim testleri.
 */
#include "ortak/satir_yazici.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::SatirYazici;

namespace
{

std::string icerik(const SatirYazici& satir)
{
    return {satir.veri(), satir.uzunluk()};
}

} // namespace

TEST(SatirYazici, MetinVeSayiArtArdaEklenir)
{
    SatirYazici satir;
    satir.metin("yuk: %").sayi(42U).metin(" sure: ").sayi(1005U);
    EXPECT_EQ(icerik(satir), "yuk: %42 sure: 1005");
}

TEST(SatirYazici, SayininUcDegerleriDogruYazilir)
{
    SatirYazici satir;
    satir.sayi(0U).metin(" ").sayi(4294967295U);
    EXPECT_EQ(icerik(satir), "0 4294967295");
}

TEST(SatirYazici, IsaretliSayiYazilir)
{
    SatirYazici satir;
    satir.isaretliSayi(-40).metin(" ").isaretliSayi(7).metin(" ").isaretliSayi(INT32_MIN);
    EXPECT_EQ(icerik(satir), "-40 7 -2147483648");
}

TEST(SatirYazici, OndaBirlikDegerNoktaliYazilir)
{
    SatirYazici satir;
    satir.ondaBirlik(253).metin(" ").ondaBirlik(-5).metin(" ").ondaBirlik(0);
    EXPECT_EQ(icerik(satir), "25.3 -0.5 0.0");
}

TEST(SatirYazici, SigmayanMetinKesilir)
{
    const std::string uzun(200U, 'a');
    SatirYazici satir;
    satir.metin("bas ").metin(uzun.c_str()).sayi(7U);

    EXPECT_EQ(satir.uzunluk(), SatirYazici::KAPASITE);
    EXPECT_EQ(icerik(satir).substr(0U, 5U), "bas a");
}

TEST(SatirYazici, AdresOnaltilikVeSekizBasamakYazilir)
{
    SatirYazici satir;
    satir.onaltilik(0x20000A4FU).metin(" ").onaltilik(0U);
    EXPECT_EQ(icerik(satir), "0x20000A4F 0x00000000");
}
