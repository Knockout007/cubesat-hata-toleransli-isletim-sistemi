/**
 * @file    test_guc_modu.cpp
 * @brief   alt_sistemler/guc/guc_modu.hpp için birim testleri.
 */
#include "alt_sistemler/guc/guc_modu.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::alt_sistemler::enKisitli;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::gucModuAdi;
using kupuydu::alt_sistemler::modSec;

namespace
{

constexpr auto BOZUK_MOD = static_cast<GucModu>(0x81U);

} // namespace

TEST(GucModu, EsiginAltinaDusunceKisitliModaGecer)
{
    EXPECT_EQ(modSec(GucModu::NORMAL, 400U), GucModu::NORMAL);
    EXPECT_EQ(modSec(GucModu::NORMAL, 399U), GucModu::DUSUK_GUC);
    EXPECT_EQ(modSec(GucModu::DUSUK_GUC, 200U), GucModu::DUSUK_GUC);
    EXPECT_EQ(modSec(GucModu::DUSUK_GUC, 199U), GucModu::GUVENLI);
}

TEST(GucModu, CikisEsigineKadarKisitliKalir)
{
    EXPECT_EQ(modSec(GucModu::GUVENLI, 299U), GucModu::GUVENLI);
    EXPECT_EQ(modSec(GucModu::GUVENLI, 300U), GucModu::DUSUK_GUC);
    EXPECT_EQ(modSec(GucModu::DUSUK_GUC, 499U), GucModu::DUSUK_GUC);
    EXPECT_EQ(modSec(GucModu::DUSUK_GUC, 500U), GucModu::NORMAL);
}

TEST(GucModu, AniDususteDogrudanGuvenliyeGecer)
{
    EXPECT_EQ(modSec(GucModu::NORMAL, 0U), GucModu::GUVENLI);
}

TEST(GucModu, DoluBataryadaBileYuklerAdimAdimAcilir)
{
    EXPECT_EQ(modSec(GucModu::GUVENLI, 1000U), GucModu::DUSUK_GUC);
}

TEST(GucModu, BozukModGuvenliSayilir)
{
    EXPECT_EQ(modSec(BOZUK_MOD, 1000U), GucModu::GUVENLI);
    EXPECT_EQ(enKisitli(BOZUK_MOD, GucModu::NORMAL), GucModu::GUVENLI);
    EXPECT_EQ(std::string(gucModuAdi(BOZUK_MOD)), "GECERSIZ");
}

TEST(GucModu, EnKisitliModSecilir)
{
    EXPECT_EQ(enKisitli(GucModu::NORMAL, GucModu::DUSUK_GUC), GucModu::DUSUK_GUC);
    EXPECT_EQ(enKisitli(GucModu::GUVENLI, GucModu::DUSUK_GUC), GucModu::GUVENLI);
    EXPECT_EQ(enKisitli(GucModu::NORMAL, GucModu::NORMAL), GucModu::NORMAL);
}
