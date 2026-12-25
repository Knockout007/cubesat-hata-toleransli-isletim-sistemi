/**
 * @file    test_crc16.cpp
 * @brief   ortak/crc16.hpp için birim testleri.
 */
#include "ortak/crc16.hpp"

#include "ortak/bit_islemleri.hpp"

#include <gtest/gtest.h>

#include <random>
#include <vector>

using kupuydu::bitCevir;
using kupuydu::bitOku;
using kupuydu::Crc16;

namespace
{

constexpr uint32_t BAYT_BIT = 8U;
constexpr uint32_t PAKET_BAYT = 64U;

// CRC'si sonuna eklenmiş 64 baytlık örnek paket (üst bayt önce).
std::vector<uint8_t> ornekPaket()
{
    std::mt19937 uretec(20261225U);
    std::vector<uint8_t> paket;
    for (uint32_t i = 0U; i < PAKET_BAYT; ++i)
    {
        paket.push_back(static_cast<uint8_t>(uretec() & 0xFFU));
    }
    const uint16_t crc = Crc16::hesapla(paket.data(), PAKET_BAYT);
    paket.push_back(static_cast<uint8_t>(crc >> BAYT_BIT));
    paket.push_back(static_cast<uint8_t>(crc & 0xFFU));
    return paket;
}

void bitiCevir(std::vector<uint8_t>& paket, uint32_t bit)
{
    paket[bit / BAYT_BIT] = bitCevir(paket[bit / BAYT_BIT], bit % BAYT_BIT);
}

// Bu CRC çeşidinde, kendi CRC'si eklenmiş sağlam verinin CRC'si sıfırdır.
bool saglamMi(const std::vector<uint8_t>& paket)
{
    return Crc16::hesapla(paket.data(), static_cast<uint32_t>(paket.size())) == 0U;
}

} // namespace

// CRC-16/CCITT-FALSE'un yayımlanmış denetim değeri.
TEST(Crc16, BilinenTestVektoruDogrulanir)
{
    const uint8_t veri[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};

    EXPECT_EQ(Crc16::hesapla(veri, sizeof(veri)), 0x29B1U);
}

TEST(Crc16, BosVeriBaslangicDegeriniVerir)
{
    EXPECT_EQ(Crc16::hesapla(nullptr, 0U), 0xFFFFU);
}

TEST(Crc16, ParcaParcaHesapTekParcaylaAynidir)
{
    const std::vector<uint8_t> paket = ornekPaket();
    const uint16_t beklenen = Crc16::hesapla(paket.data(), PAKET_BAYT);

    for (uint32_t kesim = 0U; kesim <= PAKET_BAYT; ++kesim)
    {
        Crc16 crc;
        crc.ekle(paket.data(), kesim);
        crc.ekle(paket.data() + kesim, PAKET_BAYT - kesim);
        EXPECT_EQ(crc.deger(), beklenen) << "kesim: " << kesim;
    }
}

TEST(Crc16, SifirlananHesaplayiciYenidenKullanilir)
{
    Crc16 crc;
    crc.ekle(0x5AU);

    crc.sifirla();

    EXPECT_EQ(crc.deger(), Crc16().deger());
}

TEST(Crc16, BastakiSifirBaytlarFarkEdilir)
{
    const uint8_t veri[] = {0U, 0U, 0x42U};

    EXPECT_NE(Crc16::hesapla(veri, 3U), Crc16::hesapla(veri + 1, 2U));
}

// 66 baytlık pakette 528 tek bit ve 139.128 çift bit hatasının tamamı denenir.
TEST(Crc16, TekVeCiftBitHatalarininTamamiAlgilanir)
{
    std::vector<uint8_t> paket = ornekPaket();
    ASSERT_TRUE(saglamMi(paket));
    const auto bitSayisi = static_cast<uint32_t>(paket.size()) * BAYT_BIT;

    for (uint32_t ilk = 0U; ilk < bitSayisi; ++ilk)
    {
        bitiCevir(paket, ilk);
        ASSERT_FALSE(saglamMi(paket)) << "bit: " << ilk;
        for (uint32_t ikinci = ilk + 1U; ikinci < bitSayisi; ++ikinci)
        {
            bitiCevir(paket, ikinci);
            ASSERT_FALSE(saglamMi(paket)) << "bitler: " << ilk << ", " << ikinci;
            bitiCevir(paket, ikinci);
        }
        bitiCevir(paket, ilk);
    }
}

// Telsiz parazitinde hatalar art arda gelir (burst). 16 bite kadar olan her burst algılanmalı.
TEST(Crc16, OnAltiBiteKadarBurstHatasiAlgilanir)
{
    constexpr uint32_t BURST_BIT = 16U;
    constexpr uint32_t DENEME = 100U;
    const std::vector<uint8_t> saglam = ornekPaket();
    const auto bitSayisi = static_cast<uint32_t>(saglam.size()) * BAYT_BIT;
    std::mt19937 uretec(42U);

    for (uint32_t baslangic = 0U; baslangic + BURST_BIT <= bitSayisi; ++baslangic)
    {
        for (uint32_t deneme = 0U; deneme < DENEME; ++deneme)
        {
            const auto desen = static_cast<uint32_t>(uretec() & 0xFFFFU) | 1U;
            std::vector<uint8_t> bozuk = saglam;
            for (uint32_t bit = 0U; bit < BURST_BIT; ++bit)
            {
                if (bitOku(desen, bit))
                {
                    // CRC her baytın üst bitinden başlar; burst da hattaki bu sırayla ilerlemeli.
                    const uint32_t konum = baslangic + bit;
                    bitiCevir(bozuk, (konum / BAYT_BIT) * BAYT_BIT + (BAYT_BIT - 1U - konum % BAYT_BIT));
                }
            }
            ASSERT_FALSE(saglamMi(bozuk)) << "başlangıç: " << baslangic << ", desen: " << desen;
        }
    }
}
