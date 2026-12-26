/**
 * @file    test_enjeksiyon_komutu.cpp
 * @brief   KomutOkuyucu testleri.
 */
#include "enjeksiyon/enjeksiyon_komutu.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::enjeksiyon::Komut;
using kupuydu::enjeksiyon::KomutIstegi;
using kupuydu::enjeksiyon::KomutOkuyucu;

namespace
{

// Metni harf harf verir, son harfin sonucunu döndürür.
KomutIstegi istekVer(KomutOkuyucu& okuyucu, const std::string& metin)
{
    KomutIstegi istek;
    for (const char harf : metin)
    {
        istek = okuyucu.ekle(static_cast<uint8_t>(harf));
    }
    return istek;
}

Komut ver(KomutOkuyucu& okuyucu, const std::string& metin)
{
    return istekVer(okuyucu, metin).komut;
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

TEST(KomutOkuyucu, GucKopyasiKomutlariNumarasiylaTaninir)
{
    KomutOkuyucu okuyucu;
    const KomutIstegi girdi = istekVer(okuyucu, "hata girdi 1\n");
    EXPECT_EQ(girdi.komut, Komut::GUC_GIRDI);
    EXPECT_EQ(girdi.kopya, 0U);
    const KomutIstegi durum = istekVer(okuyucu, "hata durum 2\n");
    EXPECT_EQ(durum.komut, Komut::GUC_DURUM);
    EXPECT_EQ(durum.kopya, 1U);
    const KomutIstegi dongu = istekVer(okuyucu, "hata kopya 3\n");
    EXPECT_EQ(dongu.komut, Komut::GUC_DONGU);
    EXPECT_EQ(dongu.kopya, 2U);
}

TEST(KomutOkuyucu, OlmayanKopyaReddedilir)
{
    KomutOkuyucu okuyucu;
    EXPECT_EQ(ver(okuyucu, "hata girdi 0\n"), Komut::BILINMEYEN);
    EXPECT_EQ(ver(okuyucu, "hata girdi 4\n"), Komut::BILINMEYEN);
    EXPECT_EQ(ver(okuyucu, "hata girdi \n"), Komut::BILINMEYEN);
    EXPECT_EQ(ver(okuyucu, "hata girdi 11\n"), Komut::BILINMEYEN);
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
