/**
 * @file    test_sabit_buffer.cpp
 * @brief   ortak/sabit_buffer.hpp için birim testleri.
 */
#include "ortak/sabit_buffer.hpp"

#include <gtest/gtest.h>

#include <cstring>

using kupuydu::SabitBuffer;
using kupuydu::Sonuc;

TEST(SabitBuffer, YeniBufferBostur)
{
    const SabitBuffer<uint8_t, 4> buffer;

    EXPECT_TRUE(buffer.bosMu());
    EXPECT_FALSE(buffer.doluMu());
    EXPECT_EQ(buffer.boyut(), 0U);
    EXPECT_EQ(buffer.kapasite(), 4U);
}

TEST(SabitBuffer, EklenenElemanlarSirasiylaOkunur)
{
    SabitBuffer<uint16_t, 3> buffer;
    ASSERT_EQ(buffer.ekle(100U), Sonuc::BASARILI);
    ASSERT_EQ(buffer.ekle(200U), Sonuc::BASARILI);

    uint16_t ilk = 0U;
    uint16_t ikinci = 0U;
    ASSERT_EQ(buffer.oku(0U, ilk), Sonuc::BASARILI);
    ASSERT_EQ(buffer.oku(1U, ikinci), Sonuc::BASARILI);

    EXPECT_EQ(ilk, 100U);
    EXPECT_EQ(ikinci, 200U);
    EXPECT_EQ(buffer.veri()[1], 200U);
}

TEST(SabitBuffer, DoluykenEklemeReddedilirVeIcerikKorunur)
{
    SabitBuffer<uint8_t, 2> buffer;
    ASSERT_EQ(buffer.ekle(1U), Sonuc::BASARILI);
    ASSERT_EQ(buffer.ekle(2U), Sonuc::BASARILI);

    EXPECT_EQ(buffer.ekle(3U), Sonuc::DOLU);

    EXPECT_TRUE(buffer.doluMu());
    EXPECT_EQ(buffer.boyut(), 2U);
    EXPECT_EQ(buffer.veri()[0], 1U);
    EXPECT_EQ(buffer.veri()[1], 2U);
}

TEST(SabitBuffer, DoluKisminDisiOkunamaz)
{
    SabitBuffer<uint8_t, 4> buffer;
    ASSERT_EQ(buffer.ekle(7U), Sonuc::BASARILI);
    uint8_t cikti = 0xEEU;

    EXPECT_EQ(buffer.oku(1U, cikti), Sonuc::GECERSIZ_PARAMETRE);

    EXPECT_EQ(cikti, 0xEEU);
}

TEST(SabitBuffer, TemizlenenBufferYenidenKullanilir)
{
    SabitBuffer<uint8_t, 1> buffer;
    ASSERT_EQ(buffer.ekle(1U), Sonuc::BASARILI);

    buffer.temizle();

    EXPECT_TRUE(buffer.bosMu());
    EXPECT_EQ(buffer.ekle(9U), Sonuc::BASARILI);
}

// Radyasyon doluluk sayacını bozarsa buffer dizinin dışına okuma veya yazma yapmamalı.
TEST(SabitBuffer, BozulanBoyutKapasiteyiAsamaz)
{
    using Buffer = SabitBuffer<uint8_t, 4>;
    static_assert(std::is_trivially_copyable_v<Buffer>);
    Buffer buffer;

    // Hazırla: nesnenin tüm bitlerini 1 yap; içindeki boyut sayacı da en büyük değere çıkar.
    std::memset(static_cast<void*>(&buffer), 0xFF, sizeof(buffer));

    uint8_t cikti = 0U;
    EXPECT_EQ(buffer.boyut(), 4U);
    EXPECT_EQ(buffer.ekle(1U), Sonuc::DOLU);
    EXPECT_EQ(buffer.oku(4U, cikti), Sonuc::GECERSIZ_PARAMETRE);
}
