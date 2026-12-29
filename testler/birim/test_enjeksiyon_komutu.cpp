/**
 * @file    test_enjeksiyon_komutu.cpp
 * @brief   KomutOkuyucu testleri.
 */
#include "enjeksiyon/enjeksiyon_komutu.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::enjeksiyon::HataBolgesi;
using kupuydu::enjeksiyon::HataTuru;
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
    EXPECT_EQ(ver(okuyucu, "hata tasma\n"), Komut::TASMA);
    EXPECT_EQ(ver(okuyucu, "hata yaz kod\n"), Komut::YAZMA_KOD);
    EXPECT_EQ(ver(okuyucu, "hata yaz kritik\n"), Komut::YAZMA_KRITIK);
    EXPECT_EQ(ver(okuyucu, "hata hardfault\n"), Komut::HARDFAULT);
    EXPECT_EQ(ver(okuyucu, "hata akim 3\n"), Komut::ASIRI_AKIM);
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
    EXPECT_EQ(ver(okuyucu, "hata akim 4\n"), Komut::BILINMEYEN);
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

TEST(KomutOkuyucu, BitHatasiKomutuTurBolgeOranVeSeedTasir)
{
    KomutOkuyucu okuyucu;
    const KomutIstegi seu = istekVer(okuyucu, "seu ecc 60 42\n");
    ASSERT_EQ(seu.komut, Komut::BIT_HATASI);
    EXPECT_EQ(seu.bitHatasi.tur, HataTuru::SEU);
    EXPECT_EQ(seu.bitHatasi.bolge, HataBolgesi::ECC);
    EXPECT_EQ(seu.bitHatasi.oran, 60U);
    EXPECT_TRUE(seu.bitHatasi.seedVar);
    EXPECT_EQ(seu.bitHatasi.seed, 42U);

    const KomutIstegi mbu = istekVer(okuyucu, "mbu tmr 0\n");
    ASSERT_EQ(mbu.komut, Komut::BIT_HATASI);
    EXPECT_EQ(mbu.bitHatasi.tur, HataTuru::MBU);
    EXPECT_EQ(mbu.bitHatasi.bolge, HataBolgesi::TMR);
    EXPECT_EQ(mbu.bitHatasi.oran, 0U);
    EXPECT_FALSE(mbu.bitHatasi.seedVar);

    const KomutIstegi enUzun = istekVer(okuyucu, "seu tmr 4294967295 4294967295\n");
    ASSERT_EQ(enUzun.komut, Komut::BIT_HATASI);
    EXPECT_EQ(enUzun.bitHatasi.seed, UINT32_MAX);
}

TEST(KomutOkuyucu, EksikVeyaBozukBitHatasiKomutuReddedilir)
{
    KomutOkuyucu okuyucu;
    for (const char* satir :
         {"seu", "seu ecc", "seu ecc ", "seu flash 60", "sel ecc 60", "seu ecc -1", "seu ecc 60x",
          "seu ecc 60 x", "seu ecc 60 1 2", "seu ecc 4294967296", "seu  ecc 60"})
    {
        EXPECT_EQ(ver(okuyucu, std::string(satir) + "\n"), Komut::BILINMEYEN) << satir;
    }
}
