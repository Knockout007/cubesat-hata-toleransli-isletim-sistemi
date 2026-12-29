/**
 * @file    test_korunan_bellek_kilidi.cpp
 * @brief   hata_tolerans/korunan_bellek_kilidi.hpp için birim testleri.
 */
#include "hata_tolerans/korunan_bellek_kilidi.hpp"

#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

using kupuydu::KilitKoruyucu;
using kupuydu::hata_tolerans::KorunanBellekKilidi;

namespace
{

class SahteKoruma final : public kupuydu::driver::IYazmaKorumasi
{
  public:
    explicit SahteKoruma(const SahteKilit& kilit) : m_kilit(kilit) {}

    void ac() const noexcept override { degistir(true); }
    void kapat() const noexcept override { degistir(false); }

    mutable bool acik = false;
    mutable uint32_t degisim = 0U;
    mutable bool hepKilitliyken = true;

  private:
    void degistir(bool yeni) const noexcept
    {
        acik = yeni;
        ++degisim;
        hepKilitliyken = hepKilitliyken && (m_kilit.derinlik > 0U);
    }

    const SahteKilit& m_kilit;
};

} // namespace

TEST(KorunanBellekKilidi, BellekYalnizcaKilitliykenAciktir)
{
    SahteKilit ic;
    const SahteKoruma koruma(ic);
    KorunanBellekKilidi kilit(ic, koruma);
    {
        const KilitKoruyucu koruyucu(kilit);
        EXPECT_TRUE(koruma.acik);
        EXPECT_EQ(ic.derinlik, 1U);
    }
    EXPECT_FALSE(koruma.acik);
    EXPECT_EQ(ic.derinlik, 0U);
    // Kilit bırakıldıktan sonra kapatılsaydı araya giren görev belleği açık bulurdu.
    EXPECT_TRUE(koruma.hepKilitliyken);
}

TEST(KorunanBellekKilidi, IcIceKilitteBellekEnSonKapanir)
{
    SahteKilit ic;
    const SahteKoruma koruma(ic);
    KorunanBellekKilidi kilit(ic, koruma);
    {
        const KilitKoruyucu dis(kilit);
        {
            const KilitKoruyucu icteki(kilit);
        }
        EXPECT_TRUE(koruma.acik);
    }
    EXPECT_FALSE(koruma.acik);
    EXPECT_EQ(koruma.degisim, 2U);
}
