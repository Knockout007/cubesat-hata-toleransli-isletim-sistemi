/**
 * @file    test_tmr_degisken.cpp
 * @brief   hata_tolerans/tmr_degisken.hpp için birim testleri.
 *
 * @details Hatalar, radyasyonun yaptığı gibi sınıfın haberi olmadan doğrudan nesnenin belleğine yazılır.
 */
#include "hata_tolerans/tmr_degisken.hpp"

#include "ortak/bit_islemleri.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

using kupuydu::bitCevir;
using kupuydu::Sonuc;
using kupuydu::hata_tolerans::TmrDegisken;
using kupuydu::masaustu::BAYT_BIT;
using kupuydu::masaustu::bellekBitiniCevir;
using kupuydu::masaustu::kopyaBitiniCevir;

namespace
{

enum class DenemeModu : uint8_t
{
    NORMAL = 1,
    GUVENLI = 2,
};

// Derleyici iki alanın arasına 3 baytlık boşluk koyar; boşluklar oylamayı yanıltmamalı.
struct BoslukluYapi
{
    uint8_t kod;
    uint32_t esikMv;
};

} // namespace

TEST(TmrDegisken, IlkDegerVeYazilanDegerOkunur)
{
    TmrDegisken<uint32_t> degisken(3300U);
    uint32_t okunan = 0U;

    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_EQ(okunan, 3300U);

    degisken.yaz(3700U);

    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_EQ(okunan, 3700U);
}

// 3 kopya x 32 bit = 96 konumun tamamı denenir.
TEST(TmrDegisken, HerTekBitHatasindaDogruDegerOkunurVeKopyaOnarilir)
{
    constexpr uint32_t DEGER = 0xCAFE1234U;

    for (uint32_t kopya = 0U; kopya < TmrDegisken<uint32_t>::KOPYA_SAYISI; ++kopya)
    {
        for (uint32_t bit = 0U; bit < 32U; ++bit)
        {
            SCOPED_TRACE(::testing::Message() << "kopya: " << kopya << ", bit: " << bit);
            TmrDegisken<uint32_t> degisken(DEGER);
            kopyaBitiniCevir(degisken, kopya, bit);

            uint32_t okunan = 0U;
            EXPECT_EQ(degisken.oku(okunan), Sonuc::DUZELTILDI);
            EXPECT_EQ(okunan, DEGER);

            // İkinci okumanın hatasız olması, ilkinin bozuk kopyayı gerçekten onardığını gösterir.
            EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
            EXPECT_EQ(okunan, DEGER);
        }
    }
}

TEST(TmrDegisken, UcKopyaFarkliysaDuzeltilemezVeCiktiDegismez)
{
    TmrDegisken<uint32_t> degisken(100U);
    kopyaBitiniCevir(degisken, 0U, 3U);
    kopyaBitiniCevir(degisken, 1U, 7U);
    uint32_t okunan = 0xEEEEEEEEU;

    EXPECT_EQ(degisken.oku(okunan), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(okunan, 0xEEEEEEEEU);
    EXPECT_EQ(degisken.oyla(okunan), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(okunan, 0xEEEEEEEEU);
    EXPECT_EQ(degisken.onar(), Sonuc::DUZELTILEMEDI);
}

TEST(TmrDegisken, DuzeltilemeyenHatadanSonraYazmakKurtarir)
{
    TmrDegisken<uint32_t> degisken(100U);
    kopyaBitiniCevir(degisken, 0U, 3U);
    kopyaBitiniCevir(degisken, 1U, 7U);

    degisken.yaz(200U);

    uint32_t okunan = 0U;
    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_EQ(okunan, 200U);
}

TEST(TmrDegisken, OylaDogruDegeriVerirAmaBellegiOnarmaz)
{
    TmrDegisken<uint32_t> degisken(100U);
    kopyaBitiniCevir(degisken, 2U, 5U);
    const TmrDegisken<uint32_t>& saltOkunur = degisken;
    uint32_t okunan = 0U;

    EXPECT_EQ(saltOkunur.oyla(okunan), Sonuc::DUZELTILDI);
    EXPECT_EQ(okunan, 100U);
    EXPECT_EQ(saltOkunur.oyla(okunan), Sonuc::DUZELTILDI);
}

TEST(TmrDegisken, AradaOnarilirsaArdArdaGelenHatalarBirikmez)
{
    TmrDegisken<uint32_t> degisken(100U);

    kopyaBitiniCevir(degisken, 0U, 3U);
    EXPECT_EQ(degisken.onar(), Sonuc::DUZELTILDI);
    EXPECT_EQ(degisken.onar(), Sonuc::BASARILI);
    kopyaBitiniCevir(degisken, 1U, 7U);

    uint32_t okunan = 0U;
    EXPECT_EQ(degisken.oku(okunan), Sonuc::DUZELTILDI);
    EXPECT_EQ(okunan, 100U);
}

// TMR'ın bilinen sınırı: çoğunluk aynı biçimde bozulursa yanlış değer kazanır. Rapordaki sınırlamanın kanıtı.
TEST(TmrDegisken, IkiKopyaAyniBicimdeBozulursaHataFarkEdilmez)
{
    TmrDegisken<uint32_t> degisken(100U);
    kopyaBitiniCevir(degisken, 0U, 3U);
    kopyaBitiniCevir(degisken, 1U, 3U);

    uint32_t okunan = 0U;
    EXPECT_EQ(degisken.oku(okunan), Sonuc::DUZELTILDI);
    EXPECT_EQ(okunan, bitCevir(100U, 3U));
}

// Tek baytlık türde bile bir kelimeye düşen çoklu bit hatası (MBU) en fazla bir kopyaya zarar vermeli.
TEST(TmrDegisken, AyniKelimedekiCiftBitHatasiMaskelenir)
{
    using Degisken = TmrDegisken<DenemeModu>;
    constexpr uint32_t KELIME_BIT = 32U;
    constexpr auto KELIME_SAYISI = static_cast<uint32_t>(sizeof(Degisken) / sizeof(uint32_t));
    ASSERT_EQ(KELIME_SAYISI, Degisken::KOPYA_SAYISI) << "Her kopya ayrı bir kelimede olmalı.";

    for (uint32_t kelime = 0U; kelime < KELIME_SAYISI; ++kelime)
    {
        for (uint32_t ilk = 0U; ilk < KELIME_BIT; ++ilk)
        {
            for (uint32_t ikinci = ilk + 1U; ikinci < KELIME_BIT; ++ikinci)
            {
                Degisken degisken(DenemeModu::GUVENLI);
                bellekBitiniCevir(degisken, kelime * KELIME_BIT + ilk);
                bellekBitiniCevir(degisken, kelime * KELIME_BIT + ikinci);

                DenemeModu okunan = DenemeModu::NORMAL;
                ASSERT_TRUE(kullanilabilirMi(degisken.oku(okunan)))
                    << "kelime: " << kelime << ", bitler: " << ilk << ", " << ikinci;
                ASSERT_EQ(okunan, DenemeModu::GUVENLI);
            }
        }
    }
}

TEST(TmrDegisken, NaNDegeriHataSayilmaz)
{
    TmrDegisken<float> degisken(std::numeric_limits<float>::quiet_NaN());
    float okunan = 0.0F;

    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_TRUE(std::isnan(okunan));
}

TEST(TmrDegisken, BoslukluYapiKorunur)
{
    TmrDegisken<BoslukluYapi> degisken(BoslukluYapi{7U, 3300U});
    BoslukluYapi okunan{};

    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);

    // esikMv alanı 4. bayttan başlar.
    kopyaBitiniCevir(degisken, 0U, 4U * BAYT_BIT + 2U);

    EXPECT_EQ(degisken.oku(okunan), Sonuc::DUZELTILDI);
    EXPECT_EQ(okunan.kod, 7U);
    EXPECT_EQ(okunan.esikMv, 3300U);
}
