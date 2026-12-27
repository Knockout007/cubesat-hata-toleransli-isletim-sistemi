/**
 * @file    test_bit_hatasi_ureteci.cpp
 * @brief   enjeksiyon/bit_hatasi_ureteci.hpp için birim testleri.
 */
#include "enjeksiyon/bit_hatasi_ureteci.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

using kupuydu::enjeksiyon::BitHatasiUreteci;

namespace
{

constexpr uint32_t BIT_SAYISI = 1024U * 39U;
constexpr uint32_t DAKIKA_MS = 60'000U;

struct Olay
{
    uint32_t zamanMs;
    uint32_t bit;
    bool operator==(const Olay& diger) const { return (zamanMs == diger.zamanMs) && (bit == diger.bit); }
};

std::vector<Olay> calistir(BitHatasiUreteci& uretec, uint32_t sureMs, uint32_t adimMs = 20U)
{
    std::vector<Olay> olaylar;
    for (uint32_t zaman = adimMs; zaman <= sureMs; zaman += adimMs)
    {
        uretec.ilerlet(adimMs);
        uint32_t bit = 0U;
        while (uretec.olayAl(BIT_SAYISI, bit))
        {
            olaylar.push_back({zaman, bit});
        }
    }
    return olaylar;
}

std::vector<Olay> yeniDizi(uint32_t seed, uint32_t akis, uint32_t oran, uint32_t sureMs)
{
    BitHatasiUreteci uretec;
    uretec.baslat(seed, akis, oran);
    return calistir(uretec, sureMs);
}

std::vector<uint32_t> yerler(const std::vector<Olay>& olaylar)
{
    std::vector<uint32_t> sonuc;
    for (const Olay& olay : olaylar)
    {
        sonuc.push_back(olay.bit);
    }
    return sonuc;
}

} // namespace

TEST(BitHatasiUreteci, AyniSeedAyniDiziyiUretir)
{
    const auto ilk = yeniDizi(42U, 0U, 60U, 60U * DAKIKA_MS);
    EXPECT_GT(ilk.size(), 3000U);
    EXPECT_EQ(ilk, yeniDizi(42U, 0U, 60U, 60U * DAKIKA_MS));
}

// Değerler Python ile ayrıca hesaplandı. Kartın log'undaki ilk hatalar da bunlar olmalıdır.
TEST(BitHatasiUreteci, DizininBasiDegismez)
{
    auto bas = yerler(yeniDizi(42U, 0U, 1200U, DAKIKA_MS));
    bas.resize(4U);
    EXPECT_EQ(bas, (std::vector<uint32_t>{8185U, 19384U, 32932U, 16911U}));
}

TEST(BitHatasiUreteci, FarkliSeedVeAkisFarkliDiziUretir)
{
    const auto temel = yerler(yeniDizi(42U, 0U, 600U, DAKIKA_MS));
    EXPECT_NE(temel, yerler(yeniDizi(43U, 0U, 600U, DAKIKA_MS)));
    EXPECT_NE(temel, yerler(yeniDizi(42U, 1U, 600U, DAKIKA_MS)));
}

TEST(BitHatasiUreteci, HataSayisiOranaUyar)
{
    constexpr uint32_t BEKLENEN = 12'000U; // 200 dakika, dakikada 60.
    const auto olaylar = yeniDizi(7U, 0U, 60U, 200U * DAKIKA_MS);
    // Poisson sapması karekök kadardır; beş katı pay bırakılır.
    EXPECT_NEAR(static_cast<double>(olaylar.size()), BEKLENEN, 5.0 * std::sqrt(BEKLENEN));
}

// Üstel dağılımda beklemelerin yaklaşık %63,2'si ortalamadan kısadır. Eşit aralıklı hatalarda bu sağlanmazdı.
TEST(BitHatasiUreteci, HatalarRastgeleAraliklarlaDuser)
{
    const auto olaylar = yeniDizi(9U, 0U, 60U, 200U * DAKIKA_MS);
    uint32_t kisa = 0U;
    for (std::size_t i = 1U; i < olaylar.size(); ++i)
    {
        kisa += ((olaylar[i].zamanMs - olaylar[i - 1U].zamanMs) < 1000U) ? 1U : 0U;
    }
    EXPECT_NEAR(static_cast<double>(kisa) / static_cast<double>(olaylar.size() - 1U), 0.632, 0.025);
}

TEST(BitHatasiUreteci, YerlerBolgeyeEsitDagilir)
{
    constexpr uint32_t DILIM = 8U;
    std::array<uint32_t, DILIM> sayilar{};
    const auto olaylar = yeniDizi(11U, 0U, 1200U, 20U * DAKIKA_MS);
    for (const Olay& olay : olaylar)
    {
        ASSERT_LT(olay.bit, BIT_SAYISI);
        ++sayilar[olay.bit / (BIT_SAYISI / DILIM)];
    }
    const double beklenen = static_cast<double>(olaylar.size()) / DILIM;
    for (const uint32_t sayi : sayilar)
    {
        EXPECT_NEAR(sayi, beklenen, 5.0 * std::sqrt(beklenen));
    }
}

// SAA geçişinde oran artar; iki sistemin yine aynı hataları alması buna bağlıdır.
TEST(BitHatasiUreteci, OranDegisinceHatalarinSirasiDegismez)
{
    const auto sabit = yerler(yeniDizi(42U, 0U, 1200U, 5U * DAKIKA_MS));
    BitHatasiUreteci uretec;
    uretec.baslat(42U, 0U, 60U);
    auto degisken = yerler(calistir(uretec, DAKIKA_MS));
    uretec.oranAyarla(600U);
    const auto devami = yerler(calistir(uretec, DAKIKA_MS));
    degisken.insert(degisken.end(), devami.begin(), devami.end());

    ASSERT_GT(devami.size(), 400U);
    ASSERT_LE(degisken.size(), sabit.size());
    EXPECT_TRUE(std::equal(degisken.begin(), degisken.end(), sabit.begin()));
}

TEST(BitHatasiUreteci, SifirOranDurdururVeKalinanYerdenSurer)
{
    BitHatasiUreteci uretec;
    EXPECT_FALSE(uretec.calisiyorMu());
    uretec.baslat(5U, 0U, 600U);
    const auto ilk = calistir(uretec, DAKIKA_MS);
    uretec.oranAyarla(0U);
    EXPECT_FALSE(uretec.calisiyorMu());
    EXPECT_TRUE(calistir(uretec, DAKIKA_MS).empty());
    uretec.oranAyarla(600U);
    auto toplam = yerler(ilk);
    const auto devami = yerler(calistir(uretec, DAKIKA_MS));
    toplam.insert(toplam.end(), devami.begin(), devami.end());
    EXPECT_EQ(toplam, yerler(yeniDizi(5U, 0U, 600U, 2U * DAKIKA_MS)));
    EXPECT_EQ(uretec.olaySayisi(), toplam.size());
}

TEST(BitHatasiUreteci, OranUstSiniriAsmazVeBosBolgeyeHataDusmez)
{
    const auto sinirda = yeniDizi(3U, 0U, BitHatasiUreteci::EN_COK_ORAN, DAKIKA_MS);
    EXPECT_EQ(sinirda, yeniDizi(3U, 0U, UINT32_MAX, DAKIKA_MS));

    BitHatasiUreteci uretec;
    uretec.baslat(3U, 0U, 1200U);
    uretec.ilerlet(DAKIKA_MS);
    uint32_t bit = 0U;
    EXPECT_FALSE(uretec.olayAl(0U, bit));
}
