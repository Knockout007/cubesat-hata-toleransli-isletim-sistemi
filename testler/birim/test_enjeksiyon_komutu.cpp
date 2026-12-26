/**
 * @file    test_enjeksiyon_komutu.cpp
 * @brief   KomutOkuyucu testleri.
 */
#include "enjeksiyon/enjeksiyon_komutu.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::enjeksiyon::Komut;
using kupuydu::enjeksiyon::KomutOkuyucu;

namespace
{

// Metni harf harf verir, son harfin sonucunu döndürür.
Komut ver(KomutOkuyucu& okuyucu, const std::string& metin)
{
    Komut komut = Komut::YOK;
    for (const char harf : metin)
    {
        komut = okuyucu.ekle(static_cast<uint8_t>(harf));
    }
    return komut;
}

} // namespace

TEST(KomutOkuyucu, TumKomutlarTaninir)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, "hata dongu\n"), Komut::DONGU);
    EXPECT_EQ(ver(okuyucu, "hata bloke\n"), Komut::BLOKE);
    EXPECT_EQ(ver(okuyucu, "hata hardfault\n"), Komut::HARDFAULT);
    EXPECT_EQ(ver(okuyucu, "hata denetleyici\n"), Komut::DENETLEYICI);
    EXPECT_EQ(ver(okuyucu, "sayac sifirla\n"), Komut::SAYAC_SIFIRLA);
}

TEST(KomutOkuyucu, SatirBitmedenKomutCalismaz)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, "hata dongu"), Komut::YOK);
}

TEST(KomutOkuyucu, WindowsSatirSonuKomutuIkiKezCalistirmaz)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, "hata bloke\r"), Komut::BLOKE);
    EXPECT_EQ(ver(okuyucu, "\n"), Komut::YOK);
}

TEST(KomutOkuyucu, BenzerAmaYanlisKomutReddedilir)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, "hata\n"), Komut::BILINMEYEN);
    EXPECT_EQ(ver(okuyucu, "hata dongu2\n"), Komut::BILINMEYEN);
}

TEST(KomutOkuyucu, FazlaUzunSatirReddedilirVeSonrakiKomutCalisir)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, std::string(KomutOkuyucu::EN_UZUN_KOMUT + 1U, 'a') + "\n"), Komut::BILINMEYEN);
    EXPECT_EQ(ver(okuyucu, "hata dongu\n"), Komut::DONGU);
}
