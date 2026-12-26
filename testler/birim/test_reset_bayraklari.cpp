/**
 * @file    test_reset_bayraklari.cpp
 * @brief   Reset bayraklarının doğru nedene çevrildiğini denetler.
 *
 * @details Bayrak birleşimleri RM0390 başvuru kılavuzundan alınmıştır, kartta doğrulanacaktır.
 */
#include "platform/stm32f4/reset_bayraklari.hpp"

#include <gtest/gtest.h>

using kupuydu::hata_tolerans::ResetNedeni;
using kupuydu::stm32f4::ResetBayragi;
using kupuydu::stm32f4::resetNedeniCoz;

TEST(ResetBayraklari, YalnizDugmeBayragiDugmedir)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::DUGME), ResetNedeni::RESET_DUGMESI);
}

TEST(ResetBayraklari, WatchdogResetiDugmeSanilmaz)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::DONANIM_WATCHDOG | ResetBayragi::DUGME),
              ResetNedeni::DONANIM_WATCHDOG);
}

TEST(ResetBayraklari, YazilimResetiDugmeSanilmaz)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::YAZILIM | ResetBayragi::DUGME), ResetNedeni::YAZILIM);
}

TEST(ResetBayraklari, GucAcilisiDusukGerilimSanilmaz)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::GUC_ACILISI | ResetBayragi::DUSUK_GERILIM | ResetBayragi::DUGME),
              ResetNedeni::GUC_ACILISI);
}

TEST(ResetBayraklari, GucKesilmedenDusenBeslemeDusukGerilimdir)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::DUSUK_GERILIM | ResetBayragi::DUGME), ResetNedeni::DUSUK_GERILIM);
}

TEST(ResetBayraklari, KullanilmayanVeyaEksikBayrakBilinmiyorSayilir)
{
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::DIGER | ResetBayragi::DUGME), ResetNedeni::BILINMIYOR);
    EXPECT_EQ(resetNedeniCoz(0U), ResetNedeni::BILINMIYOR);
}

TEST(ResetBayraklari, DigerBitlerSonucuDegistirmez)
{
    constexpr uint32_t LSI_ACIK = 3U; // Aynı register'da LSI saatinin bitleri de durur.
    EXPECT_EQ(resetNedeniCoz(ResetBayragi::DUGME | LSI_ACIK), ResetNedeni::RESET_DUGMESI);
}
