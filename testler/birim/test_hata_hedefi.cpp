/**
 * @file    test_hata_hedefi.cpp
 * @brief   enjeksiyon/hata_hedefi.hpp için birim testleri.
 */
#include "enjeksiyon/hata_hedefi.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::driver::GucOlcumu;
using kupuydu::enjeksiyon::EccHedefi;
using kupuydu::enjeksiyon::HataYeri;
using kupuydu::enjeksiyon::KritikDegiskenler;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::masaustu::SahteGpio;

namespace
{

constexpr uint32_t KELIME_SAYISI = 4U;
constexpr uint32_t VERI = 0x12345678U;

class BosOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, GucOlcumu&) noexcept override { return Sonuc::DONANIM_HATASI; }
};

} // namespace

class EccHedefiTesti : public ::testing::Test
{
  protected:
    EccHedefiTesti() { m_bolge.fill(HammingSecded::kodla(VERI)); }

    // Yalnızca beklenen kelimenin, beklenen sonuçla bozulduğunu denetler ve bölgeyi eski haline getirir.
    void yalnizcaBuBozuk(uint32_t kelime, Sonuc beklenen)
    {
        for (uint32_t i = 0U; i < KELIME_SAYISI; ++i)
        {
            uint32_t veri = 0U;
            EXPECT_EQ(HammingSecded::coz(m_bolge[i], veri), (i == kelime) ? beklenen : Sonuc::BASARILI);
        }
        m_bolge.fill(HammingSecded::kodla(VERI));
    }

    std::array<KodKelimesi, KELIME_SAYISI> m_bolge{};
    SahteKilit m_kilit;
    EccHedefi m_hedef{m_bolge.data(), KELIME_SAYISI, m_kilit};
};

TEST_F(EccHedefiTesti, HerTekBitHatasiDuzeltilebilirTurdendir)
{
    ASSERT_EQ(m_hedef.bitSayisi(), KELIME_SAYISI * HammingSecded::KOD_BIT);
    for (uint32_t sira = 0U; sira < m_hedef.bitSayisi(); ++sira)
    {
        const HataYeri yer = m_hedef.cevir(sira, 1U);
        EXPECT_EQ((yer.kelime * HammingSecded::KOD_BIT) + yer.bit, sira);
        yalnizcaBuBozuk(yer.kelime, Sonuc::DUZELTILDI);
    }
    EXPECT_EQ(m_kilit.kilitlemeSayisi, m_hedef.bitSayisi());
    EXPECT_EQ(m_kilit.derinlik, 0U);
}

TEST_F(EccHedefiTesti, CiftBitHatasiKelimeninDisinaTasmaz)
{
    for (uint32_t sira = 0U; sira < m_hedef.bitSayisi(); ++sira)
    {
        const HataYeri yer = m_hedef.cevir(sira, 2U);
        EXPECT_EQ(yer.kelime, sira / HammingSecded::KOD_BIT);
        EXPECT_LE(yer.bit + 2U, HammingSecded::KOD_BIT);
        yalnizcaBuBozuk(yer.kelime, Sonuc::DUZELTILEMEDI);
    }
}

class KritikDegiskenlerTesti : public ::testing::Test
{
  protected:
    static constexpr uint32_t MOD_BITI = 8U;
    static constexpr uint32_t ENERJI_BITI = 32U;
    static constexpr uint32_t ENERJI_BASI = 3U * 3U * MOD_BITI; // Önce üç adet bir baytlık değişken.

    void SetUp() override
    {
        m_guc.uygula(GucModu::NORMAL);
        m_guc.sinirla(GucModu::NORMAL);
    }

    void cevir(uint32_t sira, uint32_t adet = 1U) { static_cast<void>(m_hedef.cevir(sira, adet)); }

    void degerlerDogru()
    {
        EXPECT_EQ(m_guc.mod(), GucModu::NORMAL);
        EXPECT_TRUE(m_guc.faydaliYukAcikMi());
        EXPECT_EQ(m_guc.durum().dolulukBinde, 1000U);
        EXPECT_EQ(kararVer(m_guc.girdi()), GucModu::NORMAL);
    }

    BosOlcer m_olcer;
    std::array<SahteGpio, 3U> m_pinler;
    YukAnahtarlari m_yukler{m_pinler[0], m_pinler[1], m_pinler[2]};
    SahteKilit m_kilit;
    GucYonetimi m_guc{m_olcer, m_yukler, m_kilit};
    KritikDegiskenler m_hedef{m_guc, m_kilit};
};

TEST_F(KritikDegiskenlerTesti, TekKopyayaDusenHerHataMaskelenir)
{
    ASSERT_EQ(m_hedef.bitSayisi(), ENERJI_BASI + (3U * ENERJI_BITI));
    for (uint32_t adet = 1U; adet <= 2U; ++adet)
    {
        for (uint32_t sira = 0U; sira < m_hedef.bitSayisi(); ++sira)
        {
            cevir(sira, adet);
            degerlerDogru(); // Okurken kopyalar da onarılır, hatalar birikmez.
        }
    }
    EXPECT_EQ(m_hedef.etki().maskelenen, 2U * m_hedef.bitSayisi());
    EXPECT_EQ(m_hedef.etki().sdc, 0U);
    EXPECT_EQ(m_hedef.etki().kayip, 0U);
}

// Hatanın gerçekten değişkenin belleğine düştüğünü gösterir: iki kopya aynı biçimde bozulunca TMR yanılır.
TEST_F(KritikDegiskenlerTesti, IkiKopyaAyniBozulursaDegerDegisir)
{
    cevir(0U);
    cevir(MOD_BITI);
    EXPECT_NE(m_guc.mod(), GucModu::NORMAL);

    constexpr uint32_t BIT = 20U; // 2^20 uJ, kapasitenin yarısından fazla.
    cevir(ENERJI_BASI + BIT);
    cevir(ENERJI_BASI + ENERJI_BITI + BIT);
    EXPECT_NE(m_guc.durum().dolulukBinde, 1000U);
    EXPECT_EQ(m_hedef.etki().sdc, 2U);
    EXPECT_EQ(m_hedef.etki().maskelenen, 2U);
}

TEST_F(KritikDegiskenlerTesti, FarkEdilenKayipSessizSayilmaz)
{
    cevir(0U);
    cevir(MOD_BITI + 1U); // İki kopya farklı biçimde bozuk: çoğunluk kalmaz.
    cevir(MOD_BITI + 2U);
    EXPECT_EQ(m_hedef.etki().maskelenen, 1U);
    EXPECT_EQ(m_hedef.etki().kayip, 1U);
    EXPECT_EQ(m_hedef.etki().sdc, 0U);
}

TEST_F(KritikDegiskenlerTesti, YerKopyaVeBitOlarakBildirilir)
{
    const HataYeri ilk = m_hedef.cevir(0U, 1U);
    EXPECT_EQ(ilk.kelime, 0U);
    EXPECT_EQ(ilk.bit, 0U);
    const HataYeri son = m_hedef.cevir(m_hedef.bitSayisi() - 1U, 2U);
    EXPECT_EQ(son.kelime, 11U);
    EXPECT_EQ(son.bit, 30U);
}
