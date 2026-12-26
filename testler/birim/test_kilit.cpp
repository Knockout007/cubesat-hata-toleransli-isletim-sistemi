/**
 * @file    test_kilit.cpp
 * @brief   ortak/kilit.hpp için birim testleri.
 */
#include "ortak/kilit.hpp"

#include "sahte_kilit.hpp"

#include <gtest/gtest.h>

using kupuydu::KilitKoruyucu;

TEST(KilitKoruyucu, KapsamBoyuncaKilitliTutar)
{
    SahteKilit kilit;
    {
        const KilitKoruyucu koruyucu(kilit);
        EXPECT_EQ(kilit.derinlik, 1U);
    }
    EXPECT_EQ(kilit.derinlik, 0U);
}

TEST(KilitKoruyucu, ErkenReturnKilidiAcikUnutmaz)
{
    SahteKilit kilit;
    const auto erkenCikan = [&kilit](bool erken)
    {
        const KilitKoruyucu koruyucu(kilit);
        if (erken)
        {
            return 1;
        }
        return 2;
    };

    EXPECT_EQ(erkenCikan(true), 1);
    EXPECT_EQ(kilit.derinlik, 0U);
}
