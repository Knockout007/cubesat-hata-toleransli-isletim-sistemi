/**
 * @file    test_paket.cpp
 * @brief   Paketin çerçeveye çevrilmesi ve çözülmesi için birim testleri.
 */
#include "telemetri/paket.hpp"

#include <gtest/gtest.h>

#include <vector>

using namespace kupuydu::telemetri;
using kupuydu::Sonuc;
using Baytlar = std::vector<uint8_t>;

namespace
{

SifreliPaket paketYap(PaketTuru tur, uint64_t sayac, const Baytlar& yuk)
{
    SifreliPaket paket;
    paket.baslik = {tur, 0xA0B0C0D0U, sayac};
    for (const uint8_t bayt : yuk)
    {
        EXPECT_EQ(paket.yuk.ekle(bayt), Sonuc::BASARILI);
    }
    for (uint32_t i = 0U; i < ETIKET_BOYU; ++i)
    {
        paket.etiket[i] = static_cast<uint8_t>(i * 16U);
    }
    return paket;
}

Baytlar baytlar(const Cerceve& cerceve)
{
    return {cerceve.veri(), cerceve.veri() + cerceve.boyut()};
}

// İki uçtaki sınır baytı olmadan çözer.
Sonuc coz(const Baytlar& cerceve, SifreliPaket& cikti)
{
    return cerceveCoz(cerceve.data() + 1U, static_cast<uint32_t>(cerceve.size()) - 2U, cikti);
}

} // namespace

TEST(Paket, BaslikBaytlariKucukBaytOnceDizilir)
{
    EXPECT_EQ(baslikBaytlari({PaketTuru::MOD_SINIRLA, 0x01020304U, 0x1112131415161718ULL}),
              (BaslikBaytlari{2, 0x82, 4, 3, 2, 1, 0x18, 0x17, 0x16, 0x15, 0x14, 0x13, 0x12, 0x11}));
}

TEST(Paket, HerYukBoyundaGeriCozulur)
{
    for (uint32_t boy = 0U; boy <= EN_UZUN_YUK; ++boy)
    {
        const SifreliPaket giden = paketYap(PaketTuru::DURUM, ~static_cast<uint64_t>(boy), Baytlar(boy, 0U));
        SifreliPaket gelen;
        ASSERT_EQ(coz(baytlar(cerceveYap(giden)), gelen), Sonuc::BASARILI);
        EXPECT_EQ(baslikBaytlari(gelen.baslik), baslikBaytlari(giden.baslik));
        EXPECT_EQ(gelen.yuk.boyut(), boy);
        EXPECT_EQ(gelen.etiket, giden.etiket);
    }
}

// Bozuk çerçeve reddedilir. CRC-16 tek ve çift bit hatalarının tamamını yakalar; COBS
// uzaklıklarını bozan bir bit daha çok baytı etkiler, o yüzden bu garanti kodlu veride ayrıca denenir.
TEST(Paket, TekBitHatasininTamamiReddedilir)
{
    const Baytlar saglam =
        baytlar(cerceveYap(paketYap(PaketTuru::DURUM, 7U, {0x00, 0x10, 0x00, 0xFF, 0x00, 0x7F, 0x01})));
    for (std::size_t yer = 1U; yer < (saglam.size() - 1U); ++yer)
    {
        for (uint32_t bit = 0U; bit < 8U; ++bit)
        {
            Baytlar bozuk = saglam;
            bozuk[yer] = static_cast<uint8_t>(bozuk[yer] ^ (1U << bit));
            SifreliPaket cikti = paketYap(PaketTuru::CEVAP, 99U, {});
            EXPECT_NE(coz(bozuk, cikti), Sonuc::BASARILI) << "bayt " << yer << ", bit " << bit;
            EXPECT_EQ(cikti.baslik.sayac, 99U) << "hatada cikti degismemeli";
        }
    }
}

TEST(Paket, EksikBaytReddedilir)
{
    const Baytlar saglam = baytlar(cerceveYap(paketYap(PaketTuru::DURUM, 7U, {1, 2, 0, 4})));
    for (std::size_t yer = 1U; yer < (saglam.size() - 1U); ++yer)
    {
        Baytlar eksik = saglam;
        eksik.erase(eksik.begin() + static_cast<std::ptrdiff_t>(yer));
        SifreliPaket cikti;
        EXPECT_NE(coz(eksik, cikti), Sonuc::BASARILI) << "bayt " << yer;
    }
}

TEST(Paket, CokKisaVeCokUzunReddedilir)
{
    SifreliPaket cikti;
    constexpr uint32_t KISA = BASLIK_BOYU + ETIKET_BOYU + 2U; // Bir bayt eksik.
    const Baytlar kisa(KISA, 0x01U);
    EXPECT_EQ(cerceveCoz(kisa.data(), KISA, cikti), Sonuc::GECERSIZ_PARAMETRE);
    const Baytlar uzun(EN_UZUN_KODLU + 1U, 0x01U);
    EXPECT_EQ(cerceveCoz(uzun.data(), EN_UZUN_KODLU + 1U, cikti), Sonuc::GECERSIZ_PARAMETRE);
}
