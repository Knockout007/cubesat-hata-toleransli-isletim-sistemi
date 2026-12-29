/**
 * @file    test_telemetri_paketleri.cpp
 * @brief   Telemetri yüklerinin bayt yerleşimi için birim testleri. Yer istasyonu aynı yerleşimi bekler.
 */
#include "alt_sistemler/haberlesme/telemetri_paketleri.hpp"

#include <gtest/gtest.h>

#include <vector>

using namespace kupuydu::alt_sistemler;
using kupuydu::Sonuc;
using kupuydu::telemetri::PaketTuru;
using kupuydu::telemetri::Yuk;
using Baytlar = std::vector<uint8_t>;

namespace
{

Baytlar baytlar(const Yuk& yuk)
{
    return {yuk.veri(), yuk.veri() + yuk.boyut()};
}

} // namespace

TEST(TelemetriPaketleri, DurumYerlesimi)
{
    DurumBilgisi bilgi;
    bilgi.zamanMs = 0x01020304U;
    bilgi.guc.mod = GucModu::DUSUK_GUC;
    bilgi.guc.guneste = true;
    bilgi.guc.dolulukBinde = 1000U;
    bilgi.guc.olcumSonucu = Sonuc::BASARILI;
    bilgi.guc.kanallar = {{{3300, 6000}, {3301, 0}, {3302, -1}}};
    bilgi.faydaliYukAcik = true;
    bilgi.atilanKayit = 5U;
    bilgi.bozukCerceve = 256U;
    bilgi.reddedilenPaket = 0x0A0B0C0DU;
    EXPECT_EQ(
        baytlar(durumYuku(bilgi)),
        (Baytlar{0x04, 0x03, 0x02, 0x01, 1,    3,    0xE8, 0x03, 0,    5, 0,    0,    0,    0,    1,
                 0,    0,    0x0D, 0x0C, 0x0B, 0x0A, 0xE4, 0x0C, 0,    0, 0x70, 0x17, 0,    0,    0xE5,
                 0x0C, 0,    0,    0,    0,    0,    0,    0xE6, 0x0C, 0, 0,    0xFF, 0xFF, 0xFF, 0xFF}));
}

TEST(TelemetriPaketleri, FaydaliYukYerlesimi)
{
    EXPECT_EQ(baytlar(faydaliYukYuku({1000U, Sonuc::BASARILI, {-15, 101'325}})),
              (Baytlar{0xE8, 0x03, 0, 0, 0, 0xF1, 0xFF, 0xFF, 0xFF, 0xCD, 0x8B, 0x01, 0}));
}

TEST(TelemetriPaketleri, CevapKomutuTanitir)
{
    EXPECT_EQ(
        baytlar(cevapYuku({PaketTuru::MOD_SINIRLA, 0x0102030405060708ULL, {}}, Sonuc::GECERSIZ_PARAMETRE)),
        (Baytlar{8, 7, 6, 5, 4, 3, 2, 1, 0x82, 3}));
}

TEST(TelemetriPaketleri, YiginGorevinAdiniTasir)
{
    EXPECT_EQ(baytlar(yiginYuku(1000U, {"Led", 612U, 1024U})),
              (Baytlar{0xE8, 0x03, 0, 0, 0x64, 0x02, 0x00, 0x04, 'L', 'e', 'd'}));
}

TEST(TelemetriPaketleri, SigmayanYiginBilgisiKesilir)
{
    const Yuk yuk = yiginYuku(0U, {"OnBesHarftenUzunAd", 65'536U, 100'000U});
    EXPECT_EQ(yuk.boyut(), 23U);
    EXPECT_EQ(baytlar(yuk)[4], 0xFF);
    EXPECT_EQ(baytlar(yuk)[7], 0xFF);
}

TEST(TelemetriPaketleri, YukKorumasiYerlesimi)
{
    const YukKorumaDurumlari yukler{{{false, 0U, 0}, {true, 258U, 46'000}, {false, 1U, -2}}};
    EXPECT_EQ(baytlar(yukKorumasiYuku(1000U, yukler)),
              (Baytlar{0xE8, 0x03, 0,    0,                         //
                       0,    0,    0,    0, 0, 0,    0,    0,    0, //
                       1,    0x02, 0x01, 0, 0, 0xB0, 0xB3, 0,    0, //
                       0,    1,    0,    0, 0, 0xFE, 0xFF, 0xFF, 0xFF}));
}
