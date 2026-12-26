/**
 * @file    test_bellek_tarayici.cpp
 * @brief   hata_tolerans/bellek_tarayici.hpp için birim testleri.
 */
#include "hata_tolerans/bellek_tarayici.hpp"

#include "ortak/bit_islemleri.hpp"
#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstring>

using kupuydu::bitCevir;
using kupuydu::Sonuc;
using kupuydu::hata_tolerans::BellekTarayici;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;

class BellekTarayiciTesti : public ::testing::Test
{
  protected:
    static constexpr uint32_t KELIME_SAYISI = 64U;

    BellekTarayiciTesti()
    {
        for (uint32_t sira = 0U; sira < KELIME_SAYISI; ++sira)
        {
            m_bolge[sira] = HammingSecded::kodla(beklenenVeri(sira));
        }
    }

    static uint32_t beklenenVeri(uint32_t sira) { return 0xC0DE0000U + sira * 257U; }

    void bitBoz(uint32_t sira, uint32_t bit) { m_bolge[sira].veri = bitCevir(m_bolge[sira].veri, bit); }

    void ciftBitBoz(uint32_t sira)
    {
        bitBoz(sira, 3U);
        bitBoz(sira, 17U);
    }

    // Kelime ECC'ye başvurmadan, bellekte doğrudan doğru mu?
    bool saglamMi(uint32_t sira) const
    {
        const KodKelimesi beklenen = HammingSecded::kodla(beklenenVeri(sira));
        return (m_bolge[sira].veri == beklenen.veri) && (m_bolge[sira].kontrol == beklenen.kontrol);
    }

    uint32_t saglamSayisi() const
    {
        uint32_t sayi = 0U;
        for (uint32_t sira = 0U; sira < KELIME_SAYISI; ++sira)
        {
            sayi += saglamMi(sira) ? 1U : 0U;
        }
        return sayi;
    }

    std::array<KodKelimesi, KELIME_SAYISI> m_bolge{};
    SahteKilit m_kilit;
    BellekTarayici m_tarayici{m_bolge.data(), KELIME_SAYISI, m_kilit};
};

TEST_F(BellekTarayiciTesti, HatasizBolgedeHicbirSeyDegismez)
{
    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::BASARILI);

    EXPECT_EQ(saglamSayisi(), KELIME_SAYISI);
    EXPECT_EQ(m_tarayici.duzeltilenSayisi(), 0U);
    EXPECT_EQ(m_tarayici.bozukKelimeSayisi(), 0U);
    EXPECT_EQ(m_tarayici.turSayisi(), 1U);
}

TEST_F(BellekTarayiciTesti, HerKelimedekiTekHataBellekteDuzeltilir)
{
    for (uint32_t sira = 0U; sira < KELIME_SAYISI; ++sira)
    {
        bitBoz(sira, sira % HammingSecded::VERI_BIT);
    }
    ASSERT_EQ(saglamSayisi(), 0U);

    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILDI);

    EXPECT_EQ(saglamSayisi(), KELIME_SAYISI);
    EXPECT_EQ(m_tarayici.duzeltilenSayisi(), KELIME_SAYISI);
    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::BASARILI);
    EXPECT_EQ(m_tarayici.duzeltilenSayisi(), KELIME_SAYISI);
}

TEST_F(BellekTarayiciTesti, AdimlarKaldigiYerdenDevamEder)
{
    bitBoz(0U, 1U);
    bitBoz(10U, 1U);
    bitBoz(KELIME_SAYISI - 1U, 1U);

    EXPECT_EQ(m_tarayici.adim(10U), Sonuc::DUZELTILDI);
    EXPECT_TRUE(saglamMi(0U));
    EXPECT_FALSE(saglamMi(10U));

    EXPECT_EQ(m_tarayici.adim(1U), Sonuc::DUZELTILDI);
    EXPECT_TRUE(saglamMi(10U));
    EXPECT_EQ(m_tarayici.turSayisi(), 0U);

    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI - 11U), Sonuc::DUZELTILDI);
    EXPECT_TRUE(saglamMi(KELIME_SAYISI - 1U));
    EXPECT_EQ(m_tarayici.turSayisi(), 1U);
}

TEST_F(BellekTarayiciTesti, SonaGelinceBasaDoner)
{
    ASSERT_EQ(m_tarayici.adim(KELIME_SAYISI - 2U), Sonuc::BASARILI);
    bitBoz(1U, 5U);

    EXPECT_EQ(m_tarayici.adim(4U), Sonuc::DUZELTILDI);

    EXPECT_TRUE(saglamMi(1U));
    EXPECT_EQ(m_tarayici.turSayisi(), 1U);
}

TEST_F(BellekTarayiciTesti, FazlaBuyukAdimBolgeyiBirKezTarar)
{
    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI * 10U), Sonuc::BASARILI);

    EXPECT_EQ(m_tarayici.turSayisi(), 1U);
}

TEST_F(BellekTarayiciTesti, DuzeltilemeyenKelimeninYeriBildirilir)
{
    uint32_t sira = 999U;
    EXPECT_EQ(m_tarayici.sonBozukKelime(sira), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(sira, 999U);

    ciftBitBoz(20U);

    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(m_tarayici.sonBozukKelime(sira), Sonuc::BASARILI);
    EXPECT_EQ(sira, 20U);
    EXPECT_EQ(m_tarayici.bozukKelimeSayisi(), 1U);
    EXPECT_EQ(m_tarayici.duzeltilenSayisi(), 0U);
}

// Aynı bozuk kelime her turda yeniden bulunur; sayaç şişmemeli, kelime yeniden yazılınca da sıfırlanmalı.
TEST_F(BellekTarayiciTesti, BozukKelimeSayisiOAnkiDurumuGosterir)
{
    ciftBitBoz(5U);
    ciftBitBoz(40U);

    ASSERT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILEMEDI);
    ASSERT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(m_tarayici.bozukKelimeSayisi(), 2U);

    m_bolge[5U] = HammingSecded::kodla(beklenenVeri(5U));
    m_bolge[40U] = HammingSecded::kodla(beklenenVeri(40U));

    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::BASARILI);
    EXPECT_EQ(m_tarayici.bozukKelimeSayisi(), 0U);
}

// Düzeltilen hatalar kurtarılamayan bir kelimeyi gölgelememeli, sıraları ne olursa olsun.
TEST_F(BellekTarayiciTesti, AdimSonucuEnKotuDurumdur)
{
    bitBoz(1U, 0U);
    ciftBitBoz(2U);
    bitBoz(3U, 0U);

    EXPECT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILEMEDI);

    EXPECT_EQ(m_tarayici.duzeltilenSayisi(), 2U);
    EXPECT_EQ(m_tarayici.bozukKelimeSayisi(), 1U);
}

// Scrubbing'in varlık nedeni: aynı kelimeye gelen iki hata, arada tarama varsa kurtarılır, yoksa
// kurtarılamaz.
TEST_F(BellekTarayiciTesti, AradaTaramaVarsaHatalarBirikmez)
{
    bitBoz(7U, 3U);
    bitBoz(8U, 3U);
    ASSERT_EQ(m_tarayici.adim(8U), Sonuc::DUZELTILDI); // Yalnızca 0-7 arası tarandı.

    bitBoz(7U, 17U);
    bitBoz(8U, 17U);
    ASSERT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::DUZELTILEMEDI);

    EXPECT_TRUE(saglamMi(7U));
    EXPECT_FALSE(saglamMi(8U));
}

// Radyasyon tarayıcının kendi sıra numarasını bozarsa bölge dışına yazılmamalı, tarama baştan sürmeli.
TEST_F(BellekTarayiciTesti, BozulanSiraNumarasiBolgeDisinaTasmaz)
{
    constexpr uint32_t ADIM = 37U;
    ASSERT_EQ(m_tarayici.adim(ADIM), Sonuc::BASARILI);

    // Hazırla: sıra numarasını nesnenin belleğinde değerinden bul ve bölge dışını gösterecek hale getir.
    auto* baytlar = reinterpret_cast<uint8_t*>(&m_tarayici);
    uint32_t bozulanAlan = 0U;
    for (std::size_t konum = 0U; konum + sizeof(uint32_t) <= sizeof(m_tarayici); konum += sizeof(uint32_t))
    {
        uint32_t deger = 0U;
        std::memcpy(&deger, baytlar + konum, sizeof(deger));
        if (deger == ADIM)
        {
            deger = bitCevir(deger, 20U);
            std::memcpy(baytlar + konum, &deger, sizeof(deger));
            ++bozulanAlan;
        }
    }
    ASSERT_EQ(bozulanAlan, 1U);
    bitBoz(0U, 2U);

    EXPECT_EQ(m_tarayici.adim(1U), Sonuc::DUZELTILDI);
    EXPECT_TRUE(saglamMi(0U));
}

// Kilit adım boyunca değil, kelime başına tutulmalı; yoksa büyük adımlar kesmeleri uzun süre bekletir.
TEST_F(BellekTarayiciTesti, KilitHerKelimeIcinAyriAlinirVeBirakilir)
{
    bitBoz(2U, 5U);
    ASSERT_EQ(m_tarayici.adim(8U), Sonuc::DUZELTILDI);

    EXPECT_EQ(m_kilit.kilitlemeSayisi, 8U);
    EXPECT_EQ(m_kilit.derinlik, 0U);
    EXPECT_EQ(m_kilit.enCokDerinlik, 1U);
}

// Kilit bırakılır bırakılmaz araya giren bir görevin yazdığı değer sonraki kelimeler taranırken korunmalı.
TEST_F(BellekTarayiciTesti, TaramaSirasindaYazilanYeniDegerKaybolmaz)
{
    constexpr uint32_t YENI_DEGER = 0x12345678U;
    m_kilit.birakilinca = [this] { m_bolge[1U] = HammingSecded::kodla(YENI_DEGER); };
    bitBoz(1U, 4U);

    ASSERT_EQ(m_tarayici.adim(KELIME_SAYISI), Sonuc::BASARILI); // Bozuk kelime taranmadan yenisi yazıldı.

    EXPECT_EQ(m_bolge[1U].veri, YENI_DEGER);
}

TEST(BellekTarayiciDeathTest, BosBolgeGelistirmedeDurdurur)
{
    SahteKilit kilit;
    EXPECT_DEATH(BellekTarayici(nullptr, 4U, kilit), "");
}
