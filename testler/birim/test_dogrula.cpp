/**
 * @file    test_dogrula.cpp
 * @brief   KUPUYDU_DOGRULA makrosunun geliştirme derlemesindeki davranışını sınar.
 */
#include "ortak/dogrula.hpp"

#include <gtest/gtest.h>

#include <cstdio>

using kupuydu::DogrulamaKaydi;

namespace
{

void ekranaYaz(const char* kosul, const char*, uint32_t)
{
    std::fprintf(stderr, "dogrulama hatasi: %s\n", kosul);
}

} // namespace

TEST(DogrulaGelistirme, DogruKosulProgramiDurdurmaz)
{
    DogrulamaKaydi::sifirla();

    KUPUYDU_DOGRULA(1 + 1 == 2);

    EXPECT_EQ(DogrulamaKaydi::hataSayisi(), 0U);
}

// Program ayrı bir süreçte durdurulur (death test); durmadan önce koşulun metni bildirilmiş olmalı.
TEST(DogrulaGelistirmeDeathTest, YanlisKosulBildiripDurdurur)
{
    EXPECT_DEATH(
        {
            DogrulamaKaydi::bildiriciAyarla(ekranaYaz);
            KUPUYDU_DOGRULA(1 + 1 == 3);
        },
        "dogrulama hatasi: 1 \\+ 1 == 3");
}
