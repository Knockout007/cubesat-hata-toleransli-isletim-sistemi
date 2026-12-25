/**
 * @file    test_hamming_secded.cpp
 * @brief   hata_tolerans/hamming_secded.hpp için birim testleri.
 *
 * @details Örnekleme yapılmaz: 39 bitlik kelimedeki bütün tek, çift ve üçlü hata yerleri denenir.
 */
#include "hata_tolerans/hamming_secded.hpp"

#include "ortak/bit_islemleri.hpp"

#include <gtest/gtest.h>

#include <cstdio>
#include <random>
#include <vector>

using kupuydu::bitCevir;
using kupuydu::Sonuc;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;

namespace
{

constexpr uint32_t CIKTI_DOKUNULMADI = 0xEEEEEEEEU;

// Uç değerler ve sabit seed ile üretilmiş rastgele kelimeler.
std::vector<uint32_t> ornekVeriler()
{
    std::vector<uint32_t> veriler = {0x00000000U, 0xFFFFFFFFU, 0xA5A5A5A5U, 0x00000001U, 0x80000000U};
    std::mt19937 uretec(20261225U);
    for (uint32_t i = 0U; i < 100U; ++i)
    {
        veriler.push_back(static_cast<uint32_t>(uretec()));
    }
    return veriler;
}

// Kod kelimesinin 0-38 arası bitini çevirir: önce 32 veri biti, sonra 7 kontrol biti.
KodKelimesi bozulmus(KodKelimesi kelime, uint32_t bit)
{
    if (bit < HammingSecded::VERI_BIT)
    {
        kelime.veri = bitCevir(kelime.veri, bit);
    }
    else
    {
        kelime.kontrol = bitCevir(kelime.kontrol, bit - HammingSecded::VERI_BIT);
    }
    return kelime;
}

} // namespace

TEST(HammingSecded, HatasizKelimeAynenOkunur)
{
    for (const uint32_t veri : ornekVeriler())
    {
        uint32_t cikti = ~veri;
        ASSERT_EQ(HammingSecded::coz(HammingSecded::kodla(veri), cikti), Sonuc::BASARILI);
        ASSERT_EQ(cikti, veri);
    }
}

TEST(HammingSecded, OtuzDokuzTekBitHatasininTamamiDuzeltilir)
{
    for (const uint32_t veri : ornekVeriler())
    {
        uint32_t duzeltilen = 0U;
        for (uint32_t bit = 0U; bit < HammingSecded::KOD_BIT; ++bit)
        {
            uint32_t cikti = CIKTI_DOKUNULMADI;
            const Sonuc sonuc = HammingSecded::coz(bozulmus(HammingSecded::kodla(veri), bit), cikti);
            duzeltilen += ((sonuc == Sonuc::DUZELTILDI) && (cikti == veri)) ? 1U : 0U;
        }
        ASSERT_EQ(duzeltilen, 39U) << "veri: " << veri;
    }
}

TEST(HammingSecded, YediYuzKirkBirCiftBitHatasininTamamiAlgilanir)
{
    for (const uint32_t veri : ornekVeriler())
    {
        uint32_t algilanan = 0U;
        for (uint32_t ilk = 0U; ilk < HammingSecded::KOD_BIT; ++ilk)
        {
            for (uint32_t ikinci = ilk + 1U; ikinci < HammingSecded::KOD_BIT; ++ikinci)
            {
                uint32_t cikti = CIKTI_DOKUNULMADI;
                const KodKelimesi bozuk = bozulmus(bozulmus(HammingSecded::kodla(veri), ilk), ikinci);
                const Sonuc sonuc = HammingSecded::coz(bozuk, cikti);
                algilanan += ((sonuc == Sonuc::DUZELTILEMEDI) && (cikti == CIKTI_DOKUNULMADI)) ? 1U : 0U;
            }
        }
        ASSERT_EQ(algilanan, 741U) << "veri: " << veri;
    }
}

// Üçlü hata garanti dışıdır, ama hiçbiri "hatasız" görünmemeli. Yanlış düzeltme sayısı raporda verilecek
// sınırdır.
TEST(HammingSecded, UcluHataHicbirZamanHatasizGorunmez)
{
    const KodKelimesi saglam = HammingSecded::kodla(0xA5A5A5A5U);
    uint32_t toplam = 0U;
    uint32_t hatasizGorunen = 0U;
    uint32_t yanlisDuzeltilen = 0U;

    for (uint32_t a = 0U; a < HammingSecded::KOD_BIT; ++a)
    {
        for (uint32_t b = a + 1U; b < HammingSecded::KOD_BIT; ++b)
        {
            for (uint32_t c = b + 1U; c < HammingSecded::KOD_BIT; ++c)
            {
                uint32_t cikti = 0U;
                const Sonuc sonuc = HammingSecded::coz(bozulmus(bozulmus(bozulmus(saglam, a), b), c), cikti);
                ++toplam;
                hatasizGorunen += (sonuc == Sonuc::BASARILI) ? 1U : 0U;
                yanlisDuzeltilen += (sonuc == Sonuc::DUZELTILDI) ? 1U : 0U;
            }
        }
    }

    EXPECT_EQ(toplam, 9139U);
    EXPECT_EQ(hatasizGorunen, 0U);
    RecordProperty("yanlis_duzeltilen", static_cast<int>(yanlisDuzeltilen));
    std::printf("Uclu hata: %u / %u yanlis duzeltildi\n", static_cast<unsigned>(yanlisDuzeltilen),
                static_cast<unsigned>(toplam));
}

TEST(HammingSecded, OnarBellektekiKelimeyiIlkHalineDondurur)
{
    const KodKelimesi saglam = HammingSecded::kodla(0xCAFE1234U);

    for (uint32_t bit = 0U; bit < HammingSecded::KOD_BIT; ++bit)
    {
        KodKelimesi kelime = bozulmus(saglam, bit);

        EXPECT_EQ(HammingSecded::onar(kelime), Sonuc::DUZELTILDI) << "bit: " << bit;
        EXPECT_EQ(kelime.veri, saglam.veri) << "bit: " << bit;
        EXPECT_EQ(kelime.kontrol, saglam.kontrol) << "bit: " << bit;
        EXPECT_EQ(HammingSecded::onar(kelime), Sonuc::BASARILI) << "bit: " << bit;
    }
}

TEST(HammingSecded, OnarDuzeltemedigiKelimeyeDokunmaz)
{
    KodKelimesi kelime = bozulmus(bozulmus(HammingSecded::kodla(0xCAFE1234U), 4U), 35U);
    const KodKelimesi onceki = kelime;

    EXPECT_EQ(HammingSecded::onar(kelime), Sonuc::DUZELTILEMEDI);

    EXPECT_EQ(kelime.veri, onceki.veri);
    EXPECT_EQ(kelime.kontrol, onceki.kontrol);
}

// 7 kontrol biti 8 bitlik alanda durur; boştaki bitin bozulması veriyi etkilemez ve hata sayılmaz.
TEST(HammingSecded, KullanilmayanBitinBozulmasiHataSayilmaz)
{
    KodKelimesi kelime = HammingSecded::kodla(0xCAFE1234U);
    kelime.kontrol = bitCevir(kelime.kontrol, 7U);
    uint32_t cikti = 0U;

    EXPECT_EQ(HammingSecded::coz(kelime, cikti), Sonuc::BASARILI);
    EXPECT_EQ(cikti, 0xCAFE1234U);
}
