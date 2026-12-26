/**
 * @file    test_cerceve_ayirici.cpp
 * @brief   CerceveAyirici için birim testleri.
 */
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using kupuydu::alt_sistemler::CerceveAyirici;
using kupuydu::telemetri::Cerceve;
using kupuydu::telemetri::cerceveYap;
using kupuydu::telemetri::EN_UZUN_KODLU;
using kupuydu::telemetri::PaketTuru;
using Olay = CerceveAyirici::Olay;
using Baytlar = std::vector<uint8_t>;

namespace
{

Baytlar cerceve(uint64_t sayac)
{
    const Cerceve c = cerceveYap({{PaketTuru::DURUM_ISTE, 1U, sayac}, {}, {}});
    return {c.veri(), c.veri() + c.boyut()};
}

struct Akis
{
    void ver(const Baytlar& baytlar)
    {
        for (const uint8_t bayt : baytlar)
        {
            switch (ayirici.ekle(bayt))
            {
            case Olay::METIN:
                metin += static_cast<char>(bayt);
                break;
            case Olay::PAKET:
                sayaclar.push_back(ayirici.paket().baslik.sayac);
                break;
            case Olay::BOZUK:
                ++bozuk;
                break;
            default:
                break;
            }
        }
    }
    void ver(const std::string& yazi) { ver(Baytlar(yazi.begin(), yazi.end())); }

    CerceveAyirici ayirici;
    std::string metin;
    std::vector<uint64_t> sayaclar;
    uint32_t bozuk = 0U;
};

using Sayaclar = std::vector<uint64_t>;

} // namespace

TEST(CerceveAyirici, MetinVePaketlerAyrilir)
{
    Akis akis;
    akis.ver("hata ");
    akis.ver(cerceve(1U));
    akis.ver("dongu\n");
    akis.ver(cerceve(2U));
    akis.ver(cerceve(3U));
    EXPECT_EQ(akis.metin, "hata dongu\n");
    EXPECT_EQ(akis.sayaclar, (Sayaclar{1U, 2U, 3U}));
    EXPECT_EQ(akis.bozuk, 0U);
}

TEST(CerceveAyirici, BozukCerceveAtilirSonrakiOkunur)
{
    Akis akis;
    Baytlar bozuk = cerceve(1U);
    bozuk[3] ^= 0x10U;
    akis.ver(bozuk);
    akis.ver(cerceve(2U));
    EXPECT_EQ(akis.bozuk, 1U);
    EXPECT_EQ(akis.sayaclar, (Sayaclar{2U}));
}

// Baştaki sınır baytı kaybolursa sondaki, yeni çerçevenin başı sanılır; sonraki paket yine de okunmalı.
TEST(CerceveAyirici, SinirBaytiKaybolursaSonrakiPaketteHizalanir)
{
    Akis akis;
    Baytlar yarim = cerceve(1U);
    yarim.erase(yarim.begin());
    akis.ver(yarim);
    akis.ver(cerceve(2U));
    akis.ver(cerceve(3U));
    EXPECT_EQ(akis.sayaclar, (Sayaclar{2U, 3U}));
}

TEST(CerceveAyirici, FazlaUzunCerceveAtilir)
{
    Akis akis;
    akis.ver(Baytlar{0U});
    akis.ver(Baytlar(EN_UZUN_KODLU + 50U, 0x41U));
    akis.ver(Baytlar{0U});
    akis.ver(cerceve(5U));
    EXPECT_EQ(akis.bozuk, 1U);
    EXPECT_EQ(akis.sayaclar, (Sayaclar{5U}));
}

TEST(CerceveAyirici, YarimCerceveBirakilincaMetinYineOkunur)
{
    Akis akis;
    akis.ver(Baytlar{0U, 0x05U, 0x01U});
    EXPECT_TRUE(akis.ayirici.cerceveIcindeMi());
    EXPECT_TRUE(akis.ayirici.sifirla());
    EXPECT_FALSE(akis.ayirici.sifirla()) << "atilacak bayt kalmadi";
    akis.ver("hata bloke\n");
    EXPECT_EQ(akis.metin, "hata bloke\n");
}
