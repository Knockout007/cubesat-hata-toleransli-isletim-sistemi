/**
 * @file    test_yer_komutu.cpp
 * @brief   Yer komutlarının denetimi için birim testleri.
 */
#include "alt_sistemler/haberlesme/yer_komutu.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::alt_sistemler::komutGecerliMi;
using kupuydu::telemetri::Paket;
using kupuydu::telemetri::PaketTuru;

namespace
{

bool gecerliMi(PaketTuru tur, const std::string& yuk)
{
    Paket paket;
    paket.tur = tur;
    for (const char bayt : yuk)
    {
        static_cast<void>(paket.yuk.ekle(static_cast<uint8_t>(bayt)));
    }
    return komutGecerliMi(paket);
}

} // namespace

TEST(YerKomutu, GecerliKomutlarKabulEdilir)
{
    EXPECT_TRUE(gecerliMi(PaketTuru::DURUM_ISTE, ""));
    for (const char mod : {'\0', '\1', '\2'})
    {
        EXPECT_TRUE(gecerliMi(PaketTuru::MOD_SINIRLA, std::string(1U, mod)));
    }
    for (const char deger : {'\0', '\1'})
    {
        EXPECT_TRUE(gecerliMi(PaketTuru::FAYDALI_YUKU_AC, std::string(1U, deger)));
        EXPECT_TRUE(gecerliMi(PaketTuru::GUNESE_AL, std::string(1U, deger)));
    }
    EXPECT_TRUE(gecerliMi(PaketTuru::HATA_ENJEKTE_ET, "hata girdi 1"));
}

TEST(YerKomutu, YanlisDegerVeBoyReddedilir)
{
    EXPECT_FALSE(gecerliMi(PaketTuru::DURUM_ISTE, "x"));
    EXPECT_FALSE(gecerliMi(PaketTuru::MOD_SINIRLA, "\3"));
    EXPECT_FALSE(gecerliMi(PaketTuru::MOD_SINIRLA, ""));
    EXPECT_FALSE(gecerliMi(PaketTuru::MOD_SINIRLA, "\1\1"));
    EXPECT_FALSE(gecerliMi(PaketTuru::FAYDALI_YUKU_AC, "\2"));
    EXPECT_FALSE(gecerliMi(PaketTuru::GUNESE_AL, "\2"));
}

TEST(YerKomutu, EnjeksiyonMetniDenetlenir)
{
    EXPECT_FALSE(gecerliMi(PaketTuru::HATA_ENJEKTE_ET, ""));
    EXPECT_FALSE(gecerliMi(PaketTuru::HATA_ENJEKTE_ET, "hata dongu\nhata bloke"));
    EXPECT_FALSE(gecerliMi(PaketTuru::HATA_ENJEKTE_ET, std::string(33U, 'a')));
}

TEST(YerKomutu, TelemetriVeBilinmeyenTurKomutSayilmaz)
{
    EXPECT_FALSE(gecerliMi(PaketTuru::DURUM, ""));
    EXPECT_FALSE(gecerliMi(PaketTuru::CEVAP, ""));
    EXPECT_FALSE(gecerliMi(static_cast<PaketTuru>(0xFFU), ""));
}
