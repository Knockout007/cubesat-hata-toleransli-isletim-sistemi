/**
 * @file    test_mpu_bolgesi.cpp
 * @brief   MPU bölge değerlerinin doğru hesaplandığını denetler.
 *
 * @details Beklenen değerler PM0214 programlama kılavuzundaki bit yerlerinden elle çıkarılmıştır.
 */
#include "platform/stm32f4/mpu_bolgesi.hpp"

#include <gtest/gtest.h>

#include <array>

using kupuydu::stm32f4::mpuBolgesiGecerliMi;
using kupuydu::stm32f4::mpuBoyu;
using kupuydu::stm32f4::MpuHizali;
using kupuydu::stm32f4::MpuIcerigi;
using kupuydu::stm32f4::saltOkunurBolge;

TEST(MpuBolgesi, BoyIkininKuvvetineYuvarlanir)
{
    EXPECT_EQ(mpuBoyu(1U), 32U); // Donanımın izin verdiği en küçük bölge.
    EXPECT_EQ(mpuBoyu(32U), 32U);
    EXPECT_EQ(mpuBoyu(33U), 64U);
    EXPECT_EQ(mpuBoyu(104U), 128U);
}

TEST(MpuBolgesi, HizasizVeyaBoyuYanlisBolgeReddedilir)
{
    EXPECT_TRUE(mpuBolgesiGecerliMi(0x20000080U, 128U));
    EXPECT_FALSE(mpuBolgesiGecerliMi(0x20000040U, 128U));
    EXPECT_FALSE(mpuBolgesiGecerliMi(0x20000000U, 96U));
    EXPECT_FALSE(mpuBolgesiGecerliMi(0x20000000U, 16U));
    EXPECT_FALSE(mpuBolgesiGecerliMi(0x20000000U, 0U));
}

TEST(MpuBolgesi, KodBolgesiSaltOkunurVeCalistirilabilir)
{
    const auto bolge = saltOkunurBolge(0x08000000U, 512U * 1024U, MpuIcerigi::KOD, 0xC0U);
    EXPECT_EQ(bolge.taban, 0x08000000U);
    EXPECT_EQ(bolge.ayar, 0x0602C025U); // AP=6, C=1, SRD=C0, SIZE=18, ENABLE
}

TEST(MpuBolgesi, VeriBolgesindenKomutCalistirilamaz)
{
    const auto bolge = saltOkunurBolge(0x20000080U, 128U, MpuIcerigi::VERI);
    EXPECT_EQ(bolge.taban, 0x20000080U);
    EXPECT_EQ(bolge.ayar, 0x1602000DU); // XN=1, AP=6, C=1, SIZE=6, ENABLE
}

// Bölgeye komşu bir değişken girseydi, ona yazan suçsuz görev hataya düşerdi.
TEST(MpuBolgesi, HizaliNesneBolgeyiTekBasinaDoldurur)
{
    using Korunan = MpuHizali<std::array<uint8_t, 104U>>;
    static_assert(sizeof(Korunan) == 128U);
    static_assert(alignof(Korunan) == 128U);
    static Korunan s_iki[2];
    EXPECT_TRUE(mpuBolgesiGecerliMi(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&s_iki[1])),
                                    static_cast<uint32_t>(sizeof(Korunan))));
}
