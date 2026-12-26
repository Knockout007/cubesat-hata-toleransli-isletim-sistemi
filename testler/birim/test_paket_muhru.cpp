/**
 * @file    test_paket_muhru.cpp
 * @brief   Paketlerin şifrelenip açılması ve sahte paketlerin reddi için birim testleri.
 */
#include "guvenlik/paket_muhru.hpp"

#include <gtest/gtest.h>

#include <vector>

using namespace kupuydu::guvenlik;
using namespace kupuydu::telemetri;
using kupuydu::Sonuc;
using Baytlar = std::vector<uint8_t>;

namespace
{

constexpr Anahtar ANAHTAR{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
constexpr Anahtar BASKA_ANAHTAR{1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
constexpr GuvenliKanal KANAL(ANAHTAR);
constexpr GuvenliKanal BASKA_KANAL(BASKA_ANAHTAR);
constexpr PaketMuhru UYDU(KANAL, UYDU_KIMLIGI, YER_KIMLIGI);
constexpr PaketMuhru YER(KANAL, YER_KIMLIGI, UYDU_KIMLIGI);

Paket paketYap(PaketTuru tur, uint64_t sayac, const Baytlar& yuk)
{
    Paket paket{tur, sayac, {}};
    for (const uint8_t bayt : yuk)
    {
        EXPECT_EQ(paket.yuk.ekle(bayt), Sonuc::BASARILI);
    }
    return paket;
}

SifreliPaket muhurle(const PaketMuhru& uc, const Paket& paket)
{
    SifreliPaket sifreli;
    EXPECT_EQ(uc.muhurle(paket, sifreli), Sonuc::BASARILI);
    return sifreli;
}

Baytlar baytlar(const Yuk& yuk)
{
    return {yuk.veri(), yuk.veri() + yuk.boyut()};
}

Baytlar cerceve(const PaketMuhru& uc, const Paket& paket)
{
    const Cerceve c = cerceveYap(muhurle(uc, paket));
    return {c.veri(), c.veri() + c.boyut()};
}

} // namespace

// Beklenen baytlar projenin kodu kullanılmadan, Python'un cryptography kütüphanesiyle hesaplandı. Aynı
// değerler testler/yer_istasyonu/test_muhur.py içindedir: iki taraf aynı biçimi konuşur.
TEST(PaketMuhru, PythonIleAyniCerceveyiUretir)
{
    EXPECT_EQ(cerceve(YER, paketYap(PaketTuru::MOD_SINIRLA, 0x0102030405060708ULL, {7, 0, 0, 0, 2})),
              (Baytlar{0x00, 0x04, 0x02, 0x82, 0x02, 0x01, 0x01, 0x20, 0x08, 0x07, 0x06, 0x05, 0x04, 0x03,
                       0x02, 0x01, 0x4C, 0x01, 0x7A, 0xAB, 0xA5, 0xBB, 0xDF, 0x1A, 0x92, 0xED, 0x87, 0x9A,
                       0x51, 0xA8, 0x27, 0x97, 0x05, 0xD9, 0x19, 0x8F, 0x76, 0x36, 0xD0, 0x00}));
    EXPECT_EQ(
        cerceve(UYDU, paketYap(PaketTuru::CEVAP, 0x0000000700000001ULL, {8, 7, 6, 5, 4, 3, 2, 1, 0x82, 0})),
        (Baytlar{0x00, 0x04, 0x02, 0x03, 0x01, 0x01, 0x01, 0x02, 0x01, 0x01, 0x01, 0x02, 0x07, 0x01, 0x01,
                 0x1D, 0x49, 0x39, 0x53, 0x7B, 0x93, 0xB0, 0xAA, 0xEA, 0x3E, 0x65, 0x72, 0xA7, 0x32, 0xA0,
                 0x8D, 0x4A, 0x92, 0xF6, 0xF5, 0x94, 0x66, 0x49, 0xFE, 0xAB, 0xB1, 0xA0, 0x6C, 0x53, 0x00}));
}

TEST(PaketMuhru, HerYukBoyundaKarsiUcAcar)
{
    for (uint32_t boy = 0U; boy <= EN_UZUN_YUK; ++boy)
    {
        const Paket giden = paketYap(PaketTuru::DURUM, boy + 1U, Baytlar(boy, 0x5AU));
        const SifreliPaket sifreli = muhurle(UYDU, giden);
        Paket gelen;
        ASSERT_EQ(YER.ac(sifreli, gelen), Sonuc::BASARILI);
        EXPECT_EQ(gelen.tur, giden.tur);
        EXPECT_EQ(gelen.sayac, giden.sayac);
        EXPECT_EQ(baytlar(gelen.yuk), baytlar(giden.yuk));
    }
}

TEST(PaketMuhru, YukHattaOkunmaz)
{
    const Baytlar acik(EN_UZUN_YUK, 0x41U);
    EXPECT_NE(baytlar(muhurle(UYDU, paketYap(PaketTuru::DURUM, 1U, acik)).yuk), acik);
}

// Saldırgan CRC'yi yeniden hesaplayabilir; bu yüzden değişiklik CRC'den sonraki hal üzerinde yapılır.
TEST(PaketMuhru, HerhangiBirBitiDegisenPaketReddedilir)
{
    const SifreliPaket saglam = muhurle(UYDU, paketYap(PaketTuru::DURUM, 77U, {1, 2, 3, 4}));
    std::vector<SifreliPaket> degisenler;
    for (uint32_t bit = 0U; bit < 8U; ++bit)
    {
        SifreliPaket p = saglam;
        p.baslik.tur = static_cast<PaketTuru>(static_cast<uint8_t>(p.baslik.tur) ^ (1U << bit));
        degisenler.push_back(p);
    }
    for (uint32_t bit = 0U; bit < 32U; ++bit)
    {
        SifreliPaket p = saglam;
        p.baslik.cihaz ^= 1U << bit;
        degisenler.push_back(p);
        p = saglam;
        p.yuk.temizle();
        for (uint32_t i = 0U; i < saglam.yuk.boyut(); ++i)
        {
            const uint32_t maske = (i == (bit / 8U)) ? (1U << (bit % 8U)) : 0U;
            ASSERT_EQ(p.yuk.ekle(static_cast<uint8_t>(saglam.yuk.veri()[i] ^ maske)), Sonuc::BASARILI);
        }
        degisenler.push_back(p);
    }
    for (uint32_t bit = 0U; bit < 64U; ++bit)
    {
        SifreliPaket p = saglam;
        p.baslik.sayac ^= 1ULL << bit;
        degisenler.push_back(p);
    }
    for (uint32_t bit = 0U; bit < (8U * kupuydu::telemetri::ETIKET_BOYU); ++bit)
    {
        SifreliPaket p = saglam;
        p.etiket[bit / 8U] = static_cast<uint8_t>(p.etiket[bit / 8U] ^ (1U << (bit % 8U)));
        degisenler.push_back(p);
    }
    for (const SifreliPaket& p : degisenler)
    {
        Paket cikti = paketYap(PaketTuru::CEVAP, 99U, {});
        EXPECT_NE(YER.ac(p, cikti), Sonuc::BASARILI);
        EXPECT_EQ(cikti.sayac, 99U) << "hatada cikti degismemeli";
    }
    EXPECT_EQ(degisenler.size(), 264U);
}

TEST(PaketMuhru, YanlisAnahtarlaAcilmaz)
{
    const PaketMuhru yabanci(BASKA_KANAL, YER_KIMLIGI, UYDU_KIMLIGI);
    Paket cikti;
    EXPECT_EQ(yabanci.ac(muhurle(UYDU, paketYap(PaketTuru::DURUM, 1U, {1})), cikti), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(UYDU.ac(muhurle(yabanci, paketYap(PaketTuru::DURUM_ISTE, 1U, {1})), cikti),
              Sonuc::DUZELTILEMEDI);
}

// Uydunun kendi yayını kaydedilip ona geri gönderilirse anahtar doğrudur, ama gönderen yanlıştır.
TEST(PaketMuhru, KendiPaketiGeriYansitilirsaReddedilir)
{
    Paket cikti;
    EXPECT_EQ(UYDU.ac(muhurle(UYDU, paketYap(PaketTuru::DURUM, 1U, {1})), cikti), Sonuc::GECERSIZ_PARAMETRE);
}
