/**
 * @file    test_oylayici.cpp
 * @brief   hata_tolerans/oylayici.hpp için birim testleri.
 */
#include "hata_tolerans/oylayici.hpp"

#include <gtest/gtest.h>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::Oylayici;

namespace
{

enum class DenemeModu : uint8_t
{
    NORMAL,
    DUSUK_GUC,
    GUVENLI,
};

using ModOylayici = Oylayici<DenemeModu>;

void oyVer(ModOylayici& oylayici, uint32_t kopya, DenemeModu oy)
{
    ASSERT_EQ(oylayici.oyVer(kopya, oy), Sonuc::BASARILI);
}

} // namespace

TEST(Oylayici, UcKopyaAyniysaKararHatasizdir)
{
    ModOylayici oylayici;
    for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
    {
        oyVer(oylayici, kopya, DenemeModu::DUSUK_GUC);
    }

    DenemeModu karar = DenemeModu::NORMAL;
    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::BASARILI);

    EXPECT_EQ(karar, DenemeModu::DUSUK_GUC);
    EXPECT_EQ(oylayici.uyusmazlikSayisi(), 0U);
    EXPECT_FALSE(oylayici.hataliMi(0U));
    EXPECT_FALSE(oylayici.hataliMi(1U));
    EXPECT_FALSE(oylayici.hataliMi(2U));
}

// Farklı oy veren kopya hangisi olursa olsun karar değişmemeli ve yalnızca o kopya işaretlenmeli.
TEST(Oylayici, IkiyeBirdeCogunlukKazanirVeAzinlikIsaretlenir)
{
    for (uint32_t hatali = 0U; hatali < ModOylayici::KOPYA_SAYISI; ++hatali)
    {
        SCOPED_TRACE(::testing::Message() << "hatalı kopya: " << hatali);
        ModOylayici oylayici;
        for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
        {
            oyVer(oylayici, kopya, (kopya == hatali) ? DenemeModu::GUVENLI : DenemeModu::DUSUK_GUC);
        }

        DenemeModu karar = DenemeModu::NORMAL;
        EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILDI);

        EXPECT_EQ(karar, DenemeModu::DUSUK_GUC);
        EXPECT_EQ(oylayici.uyusmazlikSayisi(), 1U);
        for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
        {
            EXPECT_EQ(oylayici.hataliMi(kopya), kopya == hatali);
            EXPECT_EQ(oylayici.hataSayisi(kopya), (kopya == hatali) ? 1U : 0U);
        }
    }
}

TEST(Oylayici, UcuFarkliysaKararVerilmezVeKimseSuclanmaz)
{
    ModOylayici oylayici;
    oyVer(oylayici, 0U, DenemeModu::NORMAL);
    oyVer(oylayici, 1U, DenemeModu::DUSUK_GUC);
    oyVer(oylayici, 2U, DenemeModu::GUVENLI);

    auto karar = static_cast<DenemeModu>(0xEEU);
    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILEMEDI);

    EXPECT_EQ(karar, static_cast<DenemeModu>(0xEEU));
    EXPECT_EQ(oylayici.uyusmazlikSayisi(), 1U);
    EXPECT_FALSE(oylayici.hataliMi(0U));
    EXPECT_FALSE(oylayici.hataliMi(1U));
    EXPECT_FALSE(oylayici.hataliMi(2U));
}

// Kilitlenen görev oy veremez; sağlam iki kopya anlaşıyorsa sistem kararsız kalmamalı.
TEST(Oylayici, SessizKopyaHataliSayilirAmaKararVerilir)
{
    for (uint32_t sessiz = 0U; sessiz < ModOylayici::KOPYA_SAYISI; ++sessiz)
    {
        SCOPED_TRACE(::testing::Message() << "sessiz kopya: " << sessiz);
        ModOylayici oylayici;
        for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
        {
            if (kopya != sessiz)
            {
                oyVer(oylayici, kopya, DenemeModu::GUVENLI);
            }
        }

        DenemeModu karar = DenemeModu::NORMAL;
        EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILDI);

        EXPECT_EQ(karar, DenemeModu::GUVENLI);
        for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
        {
            EXPECT_EQ(oylayici.hataliMi(kopya), kopya == sessiz);
        }
    }
}

TEST(Oylayici, IkiOyAnlasamazsaYalnizcaSessizKopyaSuclanir)
{
    ModOylayici oylayici;
    oyVer(oylayici, 0U, DenemeModu::NORMAL);
    oyVer(oylayici, 1U, DenemeModu::GUVENLI);

    DenemeModu karar = DenemeModu::NORMAL;
    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILEMEDI);

    EXPECT_FALSE(oylayici.hataliMi(0U));
    EXPECT_FALSE(oylayici.hataliMi(1U));
    EXPECT_TRUE(oylayici.hataliMi(2U));
}

// Tek oy veya hiç oy olmaması çoğunluk değildir. Varsayılan değerler "aynı oy" gibi görünmemeli.
TEST(Oylayici, IkidenAzOylaKararVerilmez)
{
    ModOylayici oylayici;
    DenemeModu karar = DenemeModu::GUVENLI;

    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILEMEDI);
    oyVer(oylayici, 1U, DenemeModu::NORMAL);
    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILEMEDI);

    EXPECT_EQ(karar, DenemeModu::GUVENLI);
}

TEST(Oylayici, EskiOylarYeniTuraTasinmaz)
{
    ModOylayici oylayici;
    DenemeModu karar = DenemeModu::NORMAL;
    for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
    {
        oyVer(oylayici, kopya, DenemeModu::DUSUK_GUC);
    }
    ASSERT_EQ(oylayici.turuBitir(karar), Sonuc::BASARILI);

    // Kopya 2 bu turda kilitli; önceki turdaki oyu sayılmamalı.
    oyVer(oylayici, 0U, DenemeModu::DUSUK_GUC);
    oyVer(oylayici, 1U, DenemeModu::DUSUK_GUC);

    EXPECT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILDI);
    EXPECT_TRUE(oylayici.hataliMi(2U));
}

TEST(Oylayici, DuzelenKopyaninIsaretiKalkarAmaSayaciKalir)
{
    ModOylayici oylayici;
    DenemeModu karar = DenemeModu::NORMAL;
    oyVer(oylayici, 0U, DenemeModu::NORMAL);
    oyVer(oylayici, 1U, DenemeModu::NORMAL);
    ASSERT_EQ(oylayici.turuBitir(karar), Sonuc::DUZELTILDI);

    for (uint32_t kopya = 0U; kopya < ModOylayici::KOPYA_SAYISI; ++kopya)
    {
        oyVer(oylayici, kopya, DenemeModu::NORMAL);
    }
    ASSERT_EQ(oylayici.turuBitir(karar), Sonuc::BASARILI);

    EXPECT_FALSE(oylayici.hataliMi(2U));
    EXPECT_EQ(oylayici.hataSayisi(2U), 1U);
    EXPECT_EQ(oylayici.uyusmazlikSayisi(), 1U);
}

TEST(Oylayici, GecersizKopyaNumarasiReddedilir)
{
    ModOylayici oylayici;

    EXPECT_EQ(oylayici.oyVer(ModOylayici::KOPYA_SAYISI, DenemeModu::NORMAL), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_FALSE(oylayici.hataliMi(ModOylayici::KOPYA_SAYISI));
    EXPECT_EQ(oylayici.hataSayisi(ModOylayici::KOPYA_SAYISI), 0U);
}
