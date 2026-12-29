/**
 * @file    test_guc_yonetimi.cpp
 * @brief   alt_sistemler/guc/guc_yonetimi.hpp için birim testleri. Son test bir yörüngeyi baştan sona
 * oynatır.
 */
#include "alt_sistemler/guc/guc_yonetimi.hpp"

#include "platform/masaustu/sahte_gpio.hpp"

#include <gtest/gtest.h>

#include <vector>

using kupuydu::KilitYok;
using kupuydu::Sonuc;
using kupuydu::alt_sistemler::AsiriAkimKorumasi;
using kupuydu::alt_sistemler::BataryaModeli;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::driver::GucOlcumu;
using kupuydu::driver::IGucOlcer;
using kupuydu::masaustu::SahteGpio;

namespace
{

constexpr uint32_t TUR_MS = 500U;

// Düzeneği taklit eder: pin 0 iken yük açıktır ve akım çeker.
class SahteYukler final : public IGucOlcer
{
  public:
    Sonuc oku(uint32_t kanal, GucOlcumu& cikti) noexcept override
    {
        if (sonuc == Sonuc::BASARILI)
        {
            cikti = {3300, acikMi(kanal) ? akimUa[kanal] : 0};
        }
        return sonuc;
    }

    bool acikMi(uint32_t kanal) const { return !pinler[kanal].oku(); }

    std::array<SahteGpio, KANAL_SAYISI> pinler; // radyo, ısıtıcı, faydalı yük
    std::array<int32_t, KANAL_SAYISI> akimUa{6000, 6000, 6000};
    Sonuc sonuc = Sonuc::BASARILI;
};

} // namespace

class GucYonetimiTesti : public ::testing::Test
{
  protected:
    void SetUp() override { m_guc.uygula(GucModu::NORMAL); }

    GucModu turAt(uint32_t gecenMs = TUR_MS)
    {
        static_cast<void>(m_guc.olc(gecenMs));
        m_guc.uygula(kararVer(m_guc.girdi()));
        return m_guc.mod();
    }

    void yukleriDogrula(bool radyo, bool isitici, bool faydaliYuk)
    {
        EXPECT_EQ(m_yukler.acikMi(0U), radyo);
        EXPECT_EQ(m_yukler.acikMi(1U), isitici);
        EXPECT_EQ(m_yukler.acikMi(2U), faydaliYuk);
    }

    SahteYukler m_yukler;
    YukAnahtarlari m_anahtarlar{m_yukler.pinler[0], m_yukler.pinler[1], m_yukler.pinler[2]};
    KilitYok m_kilit;
    GucYonetimi m_guc{m_yukler, m_anahtarlar, m_kilit};
};

TEST_F(GucYonetimiTesti, HerModKendiYukleriniAcar)
{
    yukleriDogrula(true, true, true);
    m_guc.uygula(GucModu::DUSUK_GUC);
    yukleriDogrula(true, false, true);
    m_guc.uygula(GucModu::GUVENLI);
    yukleriDogrula(true, false, false);
}

TEST_F(GucYonetimiTesti, GecersizModGuvenliOlarakUygulanir)
{
    m_guc.uygula(static_cast<GucModu>(0x40U));
    EXPECT_EQ(m_guc.mod(), GucModu::GUVENLI);
    yukleriDogrula(true, false, false);
}

TEST_F(GucYonetimiTesti, FaydaliYukKomutlaKapanirVeAcilir)
{
    EXPECT_TRUE(m_guc.faydaliYukAcikMi());
    m_guc.faydaliYukuAc(false);
    EXPECT_FALSE(m_guc.faydaliYukAcikMi());
    EXPECT_EQ(turAt(), GucModu::NORMAL);
    yukleriDogrula(true, true, false); // Yalnızca faydalı yük etkilenir.

    m_guc.faydaliYukuAc(true);
    EXPECT_TRUE(m_guc.faydaliYukAcikMi());
    EXPECT_EQ(turAt(), GucModu::NORMAL);
    yukleriDogrula(true, true, true);
}

TEST_F(GucYonetimiTesti, FaydaliYukGuvenliModdaKomutlaDaAcilamaz)
{
    m_guc.uygula(GucModu::GUVENLI);
    m_guc.faydaliYukuAc(true);
    EXPECT_FALSE(m_guc.faydaliYukAcikMi());
    m_guc.uygula(GucModu::GUVENLI);
    yukleriDogrula(true, false, false);
}

TEST_F(GucYonetimiTesti, KapaliFaydaliYukGuvenliModdanCikincaKapaliKalir)
{
    m_guc.faydaliYukuAc(false);
    m_guc.uygula(GucModu::GUVENLI);
    m_guc.uygula(GucModu::DUSUK_GUC);
    EXPECT_FALSE(m_guc.faydaliYukAcikMi());
    yukleriDogrula(true, false, false);
}

TEST_F(GucYonetimiTesti, GolgedeOlculenTuketimKadarBosalir)
{
    m_guc.guneseAl(false);
    ASSERT_EQ(m_guc.olc(10'000U), Sonuc::BASARILI);
    // 3 x 3300 mV x 6 mA = 59,4 mW; 10 saniyede 594 mJ, 1800 mJ'nin binde 330'u.
    EXPECT_EQ(m_guc.durum().dolulukBinde, 670U);
}

TEST_F(GucYonetimiTesti, DolulukSinirlarininDisinaCikmaz)
{
    ASSERT_EQ(m_guc.olc(1'000'000U), Sonuc::BASARILI);
    EXPECT_EQ(m_guc.durum().dolulukBinde, 1000U);
    m_guc.guneseAl(false);
    ASSERT_EQ(m_guc.olc(1'000'000U), Sonuc::BASARILI);
    EXPECT_EQ(m_guc.durum().dolulukBinde, 0U);
}

TEST_F(GucYonetimiTesti, OlcumYokkenButunYuklerAcikSayilir)
{
    m_guc.guneseAl(false);
    m_guc.uygula(GucModu::GUVENLI);
    m_yukler.sonuc = Sonuc::DONANIM_HATASI;
    EXPECT_EQ(m_guc.olc(3'000U), Sonuc::DONANIM_HATASI);
    EXPECT_EQ(m_guc.durum().olcumSonucu, Sonuc::DONANIM_HATASI);
    EXPECT_EQ(m_guc.durum().dolulukBinde, 900U); // 3 x 20 mW x 3 s = 180 mJ
}

TEST_F(GucYonetimiTesti, KararVermekDurumuDegistirmez)
{
    m_guc.guneseAl(false);
    ASSERT_EQ(m_guc.olc(25'000U), Sonuc::BASARILI);
    EXPECT_EQ(kararVer(m_guc.girdi()), GucModu::GUVENLI);
    EXPECT_EQ(kararVer(m_guc.girdi()), GucModu::GUVENLI);
    EXPECT_EQ(m_guc.mod(), GucModu::NORMAL);
}

TEST_F(GucYonetimiTesti, SinirDahaKisitliModaZorlar)
{
    m_guc.sinirla(GucModu::GUVENLI);
    EXPECT_EQ(turAt(), GucModu::GUVENLI);
    EXPECT_EQ(turAt(), GucModu::GUVENLI);

    m_guc.sinirla(GucModu::NORMAL);
    EXPECT_EQ(turAt(), GucModu::DUSUK_GUC);
    EXPECT_EQ(turAt(), GucModu::NORMAL);
}

TEST_F(GucYonetimiTesti, SinirBosBataryadaYukAcamaz)
{
    m_guc.guneseAl(false);
    static_cast<void>(turAt(1'000'000U));
    m_guc.sinirla(GucModu::NORMAL);
    EXPECT_EQ(turAt(), GucModu::GUVENLI);
}

TEST_F(GucYonetimiTesti, AsiriAkimCekenHerYukKesilirVeYenidenAcilir)
{
    for (uint32_t kanal = 0U; kanal < IGucOlcer::KANAL_SAYISI; ++kanal)
    {
        m_yukler.akimUa[kanal] = 46'000;
        EXPECT_EQ(turAt(), GucModu::NORMAL);
        yukleriDogrula(kanal != 0U, kanal != 1U, kanal != 2U);
        EXPECT_EQ(m_guc.faydaliYukAcikMi(), kanal != 2U);
        EXPECT_TRUE(m_guc.yukKorumasi()[kanal].kesik);

        m_yukler.akimUa[kanal] = 6000; // Gücü kesilen yükün latch-up'ı geçti.
        for (uint32_t ms = TUR_MS; ms < AsiriAkimKorumasi::BEKLEME_MS; ms += TUR_MS)
        {
            static_cast<void>(turAt());
            EXPECT_FALSE(m_yukler.acikMi(kanal)) << "kanal " << kanal << ", " << ms << " ms";
        }
        static_cast<void>(turAt());
        yukleriDogrula(true, true, true);
        EXPECT_EQ(m_guc.yukKorumasi()[kanal].olaySayisi, 1U);
    }
}

TEST_F(GucYonetimiTesti, KorumaSuresiDolanYukuModKapaliTutar)
{
    m_yukler.akimUa[1] = 46'000;
    static_cast<void>(turAt());
    m_guc.sinirla(GucModu::DUSUK_GUC);
    static_cast<void>(turAt(AsiriAkimKorumasi::BEKLEME_MS));
    EXPECT_FALSE(m_guc.yukKorumasi()[1].kesik);
    yukleriDogrula(true, false, true);
}

// D8'in PC karşılığı: 60 saniye güneş, 30 saniye gölge, üç tur.
TEST_F(GucYonetimiTesti, YorungedeModlarTitremedenSirayla)
{
    const std::vector<GucModu> birTur{GucModu::DUSUK_GUC, GucModu::GUVENLI, GucModu::DUSUK_GUC,
                                      GucModu::NORMAL};
    for (uint32_t yorunge = 0U; yorunge < 3U; ++yorunge)
    {
        std::vector<GucModu> gecisler;
        GucModu onceki = m_guc.mod();
        for (uint32_t ms = 0U; ms < 90'000U; ms += TUR_MS)
        {
            m_guc.guneseAl(ms >= 30'000U);
            const GucModu simdi = turAt();
            if (simdi != onceki)
            {
                gecisler.push_back(simdi);
            }
            onceki = simdi;
        }
        EXPECT_EQ(gecisler, birTur) << "yorunge " << yorunge;
        EXPECT_EQ(m_guc.durum().dolulukBinde, 1000U) << "yorunge " << yorunge;
    }
}
