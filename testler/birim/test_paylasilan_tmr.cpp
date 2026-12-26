/**
 * @file    test_paylasilan_tmr.cpp
 * @brief   hata_tolerans/paylasilan_tmr.hpp için birim testleri.
 */
#include "hata_tolerans/paylasilan_tmr.hpp"

#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <mutex>
#include <thread>

using kupuydu::IKilit;
using kupuydu::Sonuc;
using kupuydu::hata_tolerans::PaylasilanTmr;

namespace
{

// PC'de gerçek iş parçacıklarıyla denemek için.
class StdKilit final : public IKilit
{
  public:
    void kilitle() noexcept override { m_mutex.lock(); }
    void birak() noexcept override { m_mutex.unlock(); }

  private:
    std::mutex m_mutex;
};

} // namespace

TEST(PaylasilanTmr, YazilanDegerOkunur)
{
    SahteKilit kilit;
    PaylasilanTmr<uint32_t> degisken(5U, kilit);
    degisken.yaz(42U);

    uint32_t okunan = 0U;
    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_EQ(okunan, 42U);
}

TEST(PaylasilanTmr, HerIslemKilitAltindaYapilir)
{
    SahteKilit kilit;
    PaylasilanTmr<uint32_t> degisken(5U, kilit);
    uint32_t okunan = 0U;

    degisken.yaz(1U);
    EXPECT_EQ(kilit.kilitlemeSayisi, 1U);
    EXPECT_EQ(degisken.oku(okunan), Sonuc::BASARILI);
    EXPECT_EQ(kilit.kilitlemeSayisi, 2U);
    EXPECT_EQ(degisken.onar(), Sonuc::BASARILI);
    EXPECT_EQ(kilit.kilitlemeSayisi, 3U);
    EXPECT_EQ(kilit.derinlik, 0U);
}

// Hata yokken okuyan hiçbir zaman uyuşmazlık görmemeli ve değer geriye gitmemeli.
TEST(PaylasilanTmr, AyniAndaYazipOkumakUyusmazlikUretmez)
{
    constexpr uint32_t YAZMA_SAYISI = 100'000U;
    StdKilit kilit;
    PaylasilanTmr<uint32_t> degisken(0U, kilit);
    std::atomic<bool> bitti{false};

    std::thread yazan(
        [&]
        {
            for (uint32_t deger = 1U; deger <= YAZMA_SAYISI; ++deger)
            {
                degisken.yaz(deger);
            }
            bitti.store(true);
        });

    uint32_t uyusmazlik = 0U;
    uint32_t geriyeGiden = 0U;
    uint32_t onceki = 0U;
    while (!bitti.load())
    {
        uint32_t okunan = 0U;
        uyusmazlik += (degisken.oku(okunan) != Sonuc::BASARILI) ? 1U : 0U;
        geriyeGiden += (okunan < onceki) ? 1U : 0U;
        onceki = okunan;
    }
    yazan.join();

    uint32_t son = 0U;
    EXPECT_EQ(degisken.oku(son), Sonuc::BASARILI);
    EXPECT_EQ(son, YAZMA_SAYISI);
    EXPECT_EQ(uyusmazlik, 0U);
    EXPECT_EQ(geriyeGiden, 0U);
}
