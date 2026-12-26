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

Paket paketYap(PaketTuru tur, uint16_t sira, const Baytlar& yuk)
{
    Paket paket;
    paket.tur = tur;
    paket.sira = sira;
    for (const uint8_t bayt : yuk)
    {
        EXPECT_EQ(paket.yuk.ekle(bayt), Sonuc::BASARILI);
    }
    return paket;
}

Baytlar baytlar(const Cerceve& cerceve)
{
    return {cerceve.veri(), cerceve.veri() + cerceve.boyut()};
}

// İki uçtaki sınır baytı olmadan çözer.
Sonuc coz(const Baytlar& cerceve, Paket& cikti)
{
    return cerceveCoz(cerceve.data() + 1U, static_cast<uint32_t>(cerceve.size()) - 2U, cikti);
}

} // namespace

// Beklenen baytlar Python'da ayrıca hesaplandı (binascii.crc_hqx ve ayrı bir COBS kodlayıcı).
TEST(Paket, PythonIleAyniCerceveyiUretir)
{
    EXPECT_EQ(baytlar(cerceveYap(paketYap(PaketTuru::MOD_SINIRLA, 0x1234U, {0x02}))),
              (Baytlar{0x00, 0x08, 0x01, 0x82, 0x34, 0x12, 0x02, 0x3B, 0xD7, 0x00}));
    EXPECT_EQ(baytlar(cerceveYap(paketYap(PaketTuru::DURUM_ISTE, 0U, {}))),
              (Baytlar{0x00, 0x03, 0x01, 0x81, 0x01, 0x03, 0x1E, 0xFE, 0x00}));
}

TEST(Paket, HerYukBoyundaGeriCozulur)
{
    for (uint32_t boy = 0U; boy <= EN_UZUN_YUK; ++boy)
    {
        const Paket giden = paketYap(PaketTuru::DURUM, static_cast<uint16_t>(boy * 1000U), Baytlar(boy, 0U));
        Paket gelen;
        ASSERT_EQ(coz(baytlar(cerceveYap(giden)), gelen), Sonuc::BASARILI);
        EXPECT_EQ(gelen.tur, giden.tur);
        EXPECT_EQ(gelen.sira, giden.sira);
        EXPECT_EQ(gelen.yuk.boyut(), boy);
    }
}

// 3.6'nın çıktısı: bozuk çerçeve reddedilir. CRC-16 tek ve çift bit hatalarının tamamını yakalar; COBS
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
            Paket cikti = paketYap(PaketTuru::CEVAP, 99U, {});
            EXPECT_NE(coz(bozuk, cikti), Sonuc::BASARILI) << "bayt " << yer << ", bit " << bit;
            EXPECT_EQ(cikti.sira, 99U) << "hatada cikti degismemeli";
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
        Paket cikti;
        EXPECT_NE(coz(eksik, cikti), Sonuc::BASARILI) << "bayt " << yer;
    }
}

TEST(Paket, CokKisaVeCokUzunReddedilir)
{
    Paket cikti;
    const Baytlar kisa(6U, 0x01U);
    EXPECT_EQ(cerceveCoz(kisa.data(), 6U, cikti), Sonuc::GECERSIZ_PARAMETRE);
    const Baytlar uzun(EN_UZUN_KODLU + 1U, 0x01U);
    EXPECT_EQ(cerceveCoz(uzun.data(), EN_UZUN_KODLU + 1U, cikti), Sonuc::GECERSIZ_PARAMETRE);
}
