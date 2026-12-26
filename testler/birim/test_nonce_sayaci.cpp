/**
 * @file    test_nonce_sayaci.cpp
 * @brief   guvenlik/donem_defteri.hpp ve guvenlik/nonce_sayaci.hpp için birim testleri.
 */
#include "guvenlik/nonce_sayaci.hpp"

#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "platform/masaustu/sahte_isaret_bellegi.hpp"

#include <gtest/gtest.h>

using kupuydu::bitCevir;
using kupuydu::Sonuc;
using kupuydu::driver::IIsaretBellegi;
using kupuydu::guvenlik::DonemDefteri;
using kupuydu::guvenlik::NonceSayaci;
using kupuydu::masaustu::bellekBitiniCevir;
using kupuydu::masaustu::degerBiti;
using kupuydu::masaustu::SahteIsaretBellegi;

namespace
{

constexpr uint32_t BOY = 64U;
constexpr uint32_t KELIME_BIT = 32U;
constexpr uint32_t SAYAC_BIT = 64U;
constexpr uint32_t KOPYA_SAYISI = 3U;

// Açılışta kurulan nesneler. Reset, yenilerini aynı Flash ile kurmak demektir; RAM'dekiler kaybolur.
struct Acilis
{
    explicit Acilis(IIsaretBellegi& bellek) : defter(bellek), sayac(defter) {}

    uint64_t sonraki(Sonuc beklenen = Sonuc::BASARILI)
    {
        uint64_t deger = 0U;
        EXPECT_EQ(sayac.sonraki(deger), beklenen);
        return deger;
    }

    // TMR kopyaları nesnenin sonunda art arda durur.
    void kopyayiBoz(uint32_t kopya, uint32_t bit)
    {
        constexpr uint32_t KOPYALARIN_YERI = degerBiti<NonceSayaci>() - (KOPYA_SAYISI * SAYAC_BIT);
        bellekBitiniCevir(sayac, KOPYALARIN_YERI + (kopya * SAYAC_BIT) + bit);
    }

    DonemDefteri defter;
    NonceSayaci sayac;
};

class NonceSayaciTesti : public ::testing::Test
{
  protected:
    uint32_t yeniDonem(Sonuc beklenen = Sonuc::BASARILI)
    {
        uint32_t donem = 0U;
        EXPECT_EQ(DonemDefteri(m_flash).yeniDonem(donem), beklenen);
        return donem;
    }

    SahteIsaretBellegi m_flash{BOY};
};

} // namespace

TEST_F(NonceSayaciTesti, SayacBirerBirerArtar)
{
    Acilis acilis(m_flash);
    const uint64_t ilk = acilis.sonraki();
    EXPECT_GT(ilk, 0U);
    for (uint64_t i = 1U; i < 1000U; ++i)
    {
        ASSERT_EQ(acilis.sonraki(), ilk + i);
    }
}

// 4.3'ün çıktısı: reset sonrası ilk paketin sayacı öncekinden büyük.
TEST_F(NonceSayaciTesti, HerResettenSonraSayacOncekindenBuyuktur)
{
    uint64_t onceki = 0U;
    for (uint32_t reset = 0U; reset < BOY; ++reset)
    {
        Acilis acilis(m_flash);
        for (uint32_t paket = 0U; paket < 100U; ++paket)
        {
            const uint64_t simdiki = acilis.sonraki();
            ASSERT_GT(simdiki, onceki);
            onceki = simdiki;
        }
    }
}

TEST_F(NonceSayaciTesti, AcilistaBildirilenDonemSayacinUstYarisidir)
{
    static_cast<void>(yeniDonem());
    Acilis acilis(m_flash);
    uint32_t donem = 0U;
    ASSERT_EQ(acilis.sayac.yeniDonem(donem), Sonuc::BASARILI);
    EXPECT_EQ(donem, 2U);
    EXPECT_EQ(acilis.sonraki(), (2ULL << NonceSayaci::PAKET_BIT) + 1U);
}

TEST_F(NonceSayaciTesti, DonemPaketGonderilmedenOnceDeOkunur)
{
    Acilis acilis(m_flash);
    uint32_t donem = 99U;
    EXPECT_EQ(acilis.sayac.donem(donem), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(donem, 99U) << "hatada degismemeli";
    uint32_t acilan = 0U;
    ASSERT_EQ(acilis.sayac.yeniDonem(acilan), Sonuc::BASARILI);
    EXPECT_EQ(acilis.sayac.donem(donem), Sonuc::BASARILI);
    EXPECT_EQ(donem, acilan);
    static_cast<void>(acilis.sonraki());
    EXPECT_EQ(acilis.sayac.donem(donem), Sonuc::BASARILI);
    EXPECT_EQ(donem, acilan);
}

TEST_F(NonceSayaciTesti, TekKopyaBozulursaSayacSurer)
{
    for (uint32_t kopya = 0U; kopya < KOPYA_SAYISI; ++kopya)
    {
        for (uint32_t bit = 0U; bit < SAYAC_BIT; ++bit)
        {
            SahteIsaretBellegi flash(BOY);
            Acilis acilis(flash);
            const uint64_t onceki = acilis.sonraki();
            acilis.kopyayiBoz(kopya, bit);
            EXPECT_EQ(acilis.sonraki(Sonuc::DUZELTILDI), onceki + 1U);
            EXPECT_EQ(acilis.sonraki(), onceki + 2U);
        }
    }
}

TEST_F(NonceSayaciTesti, KopyalarKurtarilamazsaYeniDonemeGecilir)
{
    Acilis acilis(m_flash);
    const uint64_t onceki = acilis.sonraki();
    acilis.kopyayiBoz(0U, 5U);
    acilis.kopyayiBoz(1U, 6U);
    EXPECT_EQ(acilis.sonraki(Sonuc::DUZELTILDI), (2ULL << NonceSayaci::PAKET_BIT) + 1U);
    EXPECT_GT(acilis.sonraki(), onceki);
}

TEST_F(NonceSayaciTesti, PaketNumarasiBitinceYeniDonemeGecilir)
{
    Acilis acilis(m_flash);
    ASSERT_EQ(acilis.sonraki(), (1ULL << NonceSayaci::PAKET_BIT) + 1U);
    for (uint32_t kopya = 0U; kopya < KOPYA_SAYISI; ++kopya)
    {
        for (uint32_t bit = 1U; bit < KELIME_BIT; ++bit) // Alt yarı 1'di, bütün bitleri 1 olur.
        {
            acilis.kopyayiBoz(kopya, bit);
        }
    }
    EXPECT_EQ(acilis.sonraki(), (2ULL << NonceSayaci::PAKET_BIT) + 1U);
}

TEST_F(NonceSayaciTesti, DefterDoluncaSayacVerilmez)
{
    for (uint32_t i = 1U; i <= BOY; ++i)
    {
        EXPECT_EQ(yeniDonem(), i);
    }
    EXPECT_EQ(yeniDonem(Sonuc::DOLU), 0U);
    EXPECT_EQ(Acilis(m_flash).sonraki(Sonuc::DOLU), 0U);
}

TEST_F(NonceSayaciTesti, YazilamayanDonemKullanilmaz)
{
    m_flash.sonuc = Sonuc::DONANIM_HATASI;
    EXPECT_EQ(yeniDonem(Sonuc::DONANIM_HATASI), 0U);

    m_flash.kelimeler.assign(BOY, IIsaretBellegi::BOS_KELIME);
    m_flash.sonuc = Sonuc::BASARILI;
    m_flash.yazilamayanBitler = IIsaretBellegi::BOS_KELIME; // Driver "yazdım" diyor ama bellek değişmedi.
    EXPECT_EQ(Acilis(m_flash).sonraki(Sonuc::DONANIM_HATASI), 0U);
}

// Güç, işaret yazılırken kesilirse kelimenin yalnızca bir bölümü 0 olur. O dönemde paket gönderilmediği için
// numara yeniden verilebilir; önemli olan sonraki açılışın takılmamasıdır.
TEST_F(NonceSayaciTesti, YarimKalanIsaretSonrakiAcilisiEngellemez)
{
    const uint64_t onceki = Acilis(m_flash).sonraki();
    for (uint32_t bitler = 0U; bitler < KELIME_BIT; ++bitler)
    {
        SahteIsaretBellegi flash = m_flash;
        flash.kelimeler[1U] = IIsaretBellegi::BOS_KELIME << bitler;
        EXPECT_GT(Acilis(flash).sonraki(), onceki) << bitler << " bit yazildi";
    }
}

TEST_F(NonceSayaciTesti, FlashtakiTekBitHatasiDonemiDegistirmez)
{
    constexpr uint32_t KULLANILAN = 5U;
    for (uint32_t i = 0U; i < KULLANILAN; ++i)
    {
        static_cast<void>(yeniDonem());
    }
    for (uint32_t kelime = 0U; kelime < BOY; ++kelime)
    {
        for (uint32_t bit = 0U; bit < KELIME_BIT; ++bit)
        {
            SahteIsaretBellegi flash = m_flash;
            flash.kelimeler[kelime] = bitCevir(flash.kelimeler[kelime], bit);
            uint32_t donem = 0U;
            ASSERT_EQ(DonemDefteri(flash).yeniDonem(donem), Sonuc::BASARILI);
            EXPECT_EQ(donem, KULLANILAN + 1U) << "kelime " << kelime << ", bit " << bit;
        }
    }
}
