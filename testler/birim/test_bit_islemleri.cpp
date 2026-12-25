/**
 * @file    test_bit_islemleri.cpp
 * @brief   ortak/bit_islemleri.hpp için birim testleri.
 */
#include "ortak/bit_islemleri.hpp"

#include <gtest/gtest.h>

using kupuydu::bitCevir;
using kupuydu::bitGenisligi;
using kupuydu::bitOku;
using kupuydu::bitSayisi;

// Her tür genişliği ayrı sınanır: uint8_t işlemde int'e, uint64_t ise 32 bitlik maskeye sığmama riski taşır.
template <typename T> class BitIslemleri : public ::testing::Test
{
};

using IsaretsizTurler = ::testing::Types<uint8_t, uint16_t, uint32_t, uint64_t>;
TYPED_TEST_SUITE(BitIslemleri, IsaretsizTurler);

TYPED_TEST(BitIslemleri, HerKonumdaYalnizcaOBitCevrilir)
{
    const auto deger = static_cast<TypeParam>(0xA5A5A5A5A5A5A5A5ULL);

    for (uint32_t konum = 0U; konum < bitGenisligi<TypeParam>(); ++konum)
    {
        const TypeParam bozuk = bitCevir(deger, konum);

        EXPECT_NE(bitOku(bozuk, konum), bitOku(deger, konum)) << "konum: " << konum;
        EXPECT_EQ(bitSayisi(static_cast<TypeParam>(bozuk ^ deger)), 1U) << "konum: " << konum;
    }
}

TYPED_TEST(BitIslemleri, IkiKezCevirmekDegeriGeriGetirir)
{
    const auto deger = static_cast<TypeParam>(0x3CU);
    const uint32_t sonKonum = bitGenisligi<TypeParam>() - 1U;

    EXPECT_EQ(bitCevir(bitCevir(deger, sonKonum), sonKonum), deger);
}

TYPED_TEST(BitIslemleri, TurunDisindakiKonumEtkisizdir)
{
    const auto deger = static_cast<TypeParam>(0xFFU);
    const uint32_t disKonum = bitGenisligi<TypeParam>();

    EXPECT_EQ(bitCevir(deger, disKonum), deger);
    EXPECT_FALSE(bitOku(deger, disKonum));
}

TYPED_TEST(BitIslemleri, BitSayisiUcDegerlerdeDogrudur)
{
    EXPECT_EQ(bitSayisi(TypeParam{0}), 0U);
    EXPECT_EQ(bitSayisi(static_cast<TypeParam>(~TypeParam{0})), bitGenisligi<TypeParam>());
}
