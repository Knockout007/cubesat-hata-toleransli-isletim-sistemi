/**
 * @file    test_koruma.cpp
 * @brief   hata_tolerans/koruma.hpp anahtarlarının etkisi.
 *
 * @details Aynı dosya iki programda derlenir: korumalı (birim_testler) ve korumasız (korumasiz_testler).
 *          İkisi aynı seed ile aynı hataları alır.
 */
#include "hata_tolerans/koruma.hpp"

#include "enjeksiyon/bit_hatasi_ureteci.hpp"
#include "enjeksiyon/ecc_hakemi.hpp"
#include "enjeksiyon/hata_hedefi.hpp"
#include "hata_tolerans/ecc_bellek.hpp"
#include "hata_tolerans/oylayici.hpp"
#include "hata_tolerans/task_denetleyici.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::KilitYok;
using kupuydu::Sonuc;
using kupuydu::enjeksiyon::BitHatasiUreteci;
using kupuydu::enjeksiyon::EccHakemi;
using kupuydu::enjeksiyon::EccHedefi;
using kupuydu::hata_tolerans::EccBellek;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::hata_tolerans::Oylayici;
using kupuydu::hata_tolerans::TaskDenetleyici;
using kupuydu::hata_tolerans::TmrDegisken;
using kupuydu::masaustu::kopyaBitiniCevir;
namespace koruma = kupuydu::hata_tolerans::koruma;

namespace
{

constexpr uint32_t DEGER = 0xCAFEF00DU;

uint32_t sabitDeger(uint32_t) noexcept
{
    return DEGER;
}

class SahteBaslatici final : public kupuydu::rtos::ITaskBaslatici
{
  public:
    Sonuc yenidenBaslat(uint32_t) noexcept override
    {
        ++baslatma;
        return Sonuc::BASARILI;
    }
    uint32_t baslatma = 0U;
};

class SahteWatchdog final : public kupuydu::driver::IWatchdog
{
  public:
    void besle() noexcept override { ++besleme; }
    uint32_t besleme = 0U;
};

} // namespace

// Üç anahtar birlikte açılıp kapanır; karışık bir test derlemesi yanlış beklentiyle geçmesin.
static_assert((koruma::TMR == koruma::ECC) && (koruma::ECC == koruma::YAZILIM_WATCHDOG));

// Kopyaların her birine eşit hata düşer. Korumasız sistemde yalnızca ilk kopya canlıdır, yani hataların üçte
// biri değeri bozar; bu, tek kopya tutan bir sistemin aynı ışınımda göreceği hata sayısıdır.
TEST(Koruma, TmrKapaliykenIlkKopyaninHatasiGorulur)
{
    uint32_t yanlis = 0U;
    for (uint32_t kopya = 0U; kopya < 3U; ++kopya)
    {
        for (uint32_t bit = 0U; bit < 32U; ++bit)
        {
            TmrDegisken<uint32_t> degisken(DEGER);
            kopyaBitiniCevir(degisken, kopya, bit);
            uint32_t okunan = 0U;
            EXPECT_TRUE(kullanilabilirMi(degisken.oku(okunan)));
            yanlis += (okunan != DEGER) ? 1U : 0U;
        }
    }
    EXPECT_EQ(yanlis, koruma::TMR ? 0U : 32U);
}

TEST(Koruma, TmrKapaliykenYanlisGorevKarariUygulanir)
{
    Oylayici<uint32_t> oylayici;
    static_cast<void>(oylayici.oyVer(0U, 9U)); // İlk kopya yanlış karar verdi.
    static_cast<void>(oylayici.oyVer(1U, 1U));
    static_cast<void>(oylayici.oyVer(2U, 1U));
    uint32_t karar = 0U;
    EXPECT_TRUE(kullanilabilirMi(oylayici.turuBitir(karar)));
    EXPECT_EQ(karar, koruma::TMR ? 1U : 9U);
}

// Yedeksiz sistemde kararı veren tek görev susarsa eski kararı yeni sanılmamalıdır.
TEST(Koruma, TmrKapaliykenSusanGoreveUyulmaz)
{
    Oylayici<uint32_t> oylayici;
    static_cast<void>(oylayici.oyVer(1U, 1U));
    static_cast<void>(oylayici.oyVer(2U, 1U));
    uint32_t karar = 0U;
    EXPECT_EQ(oylayici.turuBitir(karar), koruma::TMR ? Sonuc::DUZELTILDI : Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(karar, koruma::TMR ? 1U : 0U);
}

TEST(Koruma, AyniHatalarEccKapaliykenYanlisOkunur)
{
    constexpr uint32_t KELIME_SAYISI = 1024U;
    constexpr uint32_t HATA_SAYISI = 2000U;
    KilitYok kilit;
    std::array<KodKelimesi, KELIME_SAYISI> bolge{};
    EccBellek bellek(bolge.data(), KELIME_SAYISI, kilit);
    EccHedefi hedef(bolge.data(), KELIME_SAYISI, kilit);
    BitHatasiUreteci uretec;
    uretec.baslat(42U, 0U, BitHatasiUreteci::EN_COK_ORAN);

    uint32_t yanlis = 0U;
    uint32_t veriyeDusen = 0U;
    while (uretec.olaySayisi() < HATA_SAYISI)
    {
        uretec.ilerlet(20U);
        uint32_t sira = 0U;
        while ((uretec.olaySayisi() < HATA_SAYISI) && uretec.olayAl(hedef.bitSayisi(), sira))
        {
            const uint32_t kelime = sira / HammingSecded::KOD_BIT;
            ASSERT_EQ(bellek.yaz(kelime, DEGER), Sonuc::BASARILI);
            veriyeDusen += (hedef.cevir(sira, 1U).bit < HammingSecded::VERI_BIT) ? 1U : 0U;
            uint32_t okunan = 0U;
            EXPECT_TRUE(kullanilabilirMi(bellek.oku(kelime, okunan)));
            yanlis += (okunan != DEGER) ? 1U : 0U;
        }
    }
    ASSERT_GT(veriyeDusen, HATA_SAYISI / 2U);
    EXPECT_EQ(yanlis, koruma::ECC ? 0U : veriyeDusen);
}

// D9'un sonucu bu sayaca dayanır: korumasızda her veri hatasını bir kez saymalı, korumalıda onarmamalıdır.
TEST(Koruma, HakemSessizHatalariSayar)
{
    KilitYok kilit;
    std::array<KodKelimesi, 1U> bolge{HammingSecded::kodla(DEGER)};
    EccHedefi hedef(bolge.data(), 1U, kilit);
    EccHakemi hakem(bolge.data(), 1U, &sabitDeger, kilit);
    for (uint32_t bit = 0U; bit < HammingSecded::KOD_BIT; ++bit)
    {
        static_cast<void>(hedef.cevir(bit, 1U));
        hakem.denetle();
        hakem.denetle(); // İkinci bakışta aynı hata yeniden sayılmaz.
        if (koruma::ECC)
        {
            uint32_t veri = 0U;
            EXPECT_EQ(HammingSecded::coz(bolge[0], veri), Sonuc::DUZELTILDI);
        }
        bolge[0] = HammingSecded::kodla(DEGER);
    }
    EXPECT_EQ(hakem.sdcSayisi(), koruma::ECC ? 0U : HammingSecded::VERI_BIT);

    // Fark edilen çift hata sessiz değildir.
    const uint32_t once = hakem.sdcSayisi();
    static_cast<void>(hedef.cevir(3U, 2U));
    hakem.denetle();
    EXPECT_EQ(hakem.sdcSayisi() - once, koruma::ECC ? 0U : 1U);
}

TEST(Koruma, WatchdogKapaliykenGorevBaslatilmazKartResetlenir)
{
    SahteBaslatici baslatici;
    SahteWatchdog watchdog;
    TaskDenetleyici denetleyici(baslatici, watchdog);
    uint32_t taskNo = 0U;
    ASSERT_EQ(denetleyici.kaydet(100U, 0U, taskNo), Sonuc::BASARILI);
    TaskDenetleyici::Olaylar olaylar;

    EXPECT_EQ(denetleyici.kontrol(50U, olaylar), Sonuc::BASARILI);
    EXPECT_EQ(watchdog.besleme, 1U); // Sağlıklı sistemde donanım watchdog'u iki derlemede de beslenir.

    EXPECT_EQ(denetleyici.kontrol(200U, olaylar),
              koruma::YAZILIM_WATCHDOG ? Sonuc::DUZELTILDI : Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(baslatici.baslatma, koruma::YAZILIM_WATCHDOG ? 1U : 0U);
    EXPECT_EQ(watchdog.besleme, 1U);
}

// Hatalar iki derlemede aynı baytlara düşmezse karşılaştırma adil olmaz.
TEST(Koruma, BellekYerlesimiIkiDerlemedeAynidir)
{
    EXPECT_EQ(sizeof(TmrDegisken<uint8_t>), 12U);
    EXPECT_EQ(sizeof(TmrDegisken<uint32_t>), 12U);
    EXPECT_EQ(sizeof(TmrDegisken<uint64_t>), 24U);
    EXPECT_EQ(sizeof(KodKelimesi), 8U);
}
