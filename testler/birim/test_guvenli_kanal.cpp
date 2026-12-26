/**
 * @file    test_guvenli_kanal.cpp
 * @brief   guvenlik/guvenli_kanal.hpp için birim testleri; NIST'in resmi AES-GCM vektörleri dahil.
 */
#include "guvenlik/guvenli_kanal.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <map>
#include <string>
#include <vector>

using namespace kupuydu::guvenlik;
using kupuydu::Sonuc;
using Baytlar = std::vector<uint8_t>;

namespace
{

// CTest testleri testler/birim klasöründen çalıştırır.
constexpr const char* NIST_DOSYASI = "veri/nist_gcm_128_96_128.rsp";
constexpr std::size_t NIST_VEKTOR_SAYISI = 375U; // Her yön için.
constexpr uint32_t BAYT_BIT = 8U;

struct Vektor
{
    std::map<std::string, Baytlar> alanlar;
    bool reddedilmeli = false;
};

Baytlar onaltiliktan(const std::string& metin)
{
    Baytlar cikti;
    for (std::size_t i = 0U; i + 1U < metin.size(); i += 2U)
    {
        cikti.push_back(static_cast<uint8_t>(std::stoul(metin.substr(i, 2U), nullptr, 16)));
    }
    return cikti;
}

// Dosyanın "[bolum]" başlığı altındaki vektörlerini okur. Her vektör "Key" satırıyla başlar.
std::vector<Vektor> vektorleriOku(const std::string& bolum)
{
    std::ifstream dosya(NIST_DOSYASI);
    EXPECT_TRUE(dosya.is_open()) << NIST_DOSYASI;
    std::vector<Vektor> vektorler;
    bool bolumde = false;
    for (std::string satir; std::getline(dosya, satir);)
    {
        if (satir.empty() || (satir[0] == '#'))
        {
            continue;
        }
        if (satir[0] == '[')
        {
            bolumde = (satir == ("[" + bolum + "]"));
            continue;
        }
        if (!bolumde)
        {
            continue;
        }
        if (satir.rfind("Key", 0U) == 0U)
        {
            vektorler.emplace_back();
        }
        const std::size_t ayrac = satir.find(" =");
        if (ayrac == std::string::npos)
        {
            vektorler.back().reddedilmeli = (satir == "FAIL");
            continue;
        }
        const std::string deger = (satir.size() > (ayrac + 3U)) ? satir.substr(ayrac + 3U) : "";
        vektorler.back().alanlar[satir.substr(0U, ayrac)] = onaltiliktan(deger);
    }
    return vektorler;
}

template <std::size_t BOY> std::array<uint8_t, BOY> diziye(const Baytlar& baytlar)
{
    std::array<uint8_t, BOY> cikti{};
    EXPECT_EQ(baytlar.size(), BOY);
    std::copy_n(baytlar.begin(), std::min(baytlar.size(), BOY), cikti.begin());
    return cikti;
}

// NIST 12 rastgele bayt verir; aynı baytları üretecek cihaz ve sayaç bulunur.
Nonce nonceYap(const Baytlar& iv)
{
    Nonce nonce;
    for (uint32_t i = 0U; i < 4U; ++i)
    {
        nonce.cihaz |= static_cast<uint32_t>(iv[i]) << (i * BAYT_BIT);
    }
    for (uint32_t i = 4U; i < NONCE_BOYU; ++i)
    {
        nonce.sayac |= static_cast<uint64_t>(iv[i]) << ((i - 4U) * BAYT_BIT);
    }
    return nonce;
}

Dilim dilim(const Baytlar& baytlar)
{
    return {baytlar.data(), static_cast<uint32_t>(baytlar.size())};
}

void bitiCevir(uint8_t* veri, uint32_t bit)
{
    veri[bit / BAYT_BIT] = static_cast<uint8_t>(veri[bit / BAYT_BIT] ^ (1U << (bit % BAYT_BIT)));
}

// Şifrelenmiş örnek bir paket. Testler bir parçasını bozup reddedildiğine bakar.
class GuvenliKanalPaketi : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        m_sifreli.resize(m_metin.size());
        ASSERT_EQ(m_kanal.sifrele(m_nonce, dilim(m_baslik), dilim(m_metin), m_sifreli.data(), m_etiket),
                  Sonuc::BASARILI);
    }

    void reddedilmeli(const GuvenliKanal& kanal)
    {
        Baytlar cikti(m_sifreli.size(), 0xAAU);
        EXPECT_EQ(kanal.coz(m_nonce, dilim(m_baslik), dilim(m_sifreli), m_etiket, cikti.data()),
                  Sonuc::DUZELTILEMEDI);
        EXPECT_EQ(cikti, Baytlar(m_sifreli.size(), 0U)) << "dogrulanmayan veri disari cikmamali";
    }

    const Anahtar m_anahtar{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    const GuvenliKanal m_kanal{m_anahtar};
    Nonce m_nonce{0x53415431U, 42U};
    Baytlar m_baslik{0x02, 0x01, 0x31, 0x54};
    const Baytlar m_metin{'d', 'o', 'l', 'u', 'l', 'u', 'k', 0x00, 0xFF, 0x10};
    Baytlar m_sifreli;
    Etiket m_etiket{};
};

} // namespace

TEST(GuvenliKanal, NistSifrelemeVektorleriAyniSonucuVerir)
{
    const std::vector<Vektor> vektorler = vektorleriOku("SIFRELE");
    ASSERT_EQ(vektorler.size(), NIST_VEKTOR_SAYISI);
    for (std::size_t i = 0U; i < vektorler.size(); ++i)
    {
        const auto& alan = vektorler[i].alanlar;
        const Anahtar anahtar = diziye<ANAHTAR_BOYU>(alan.at("Key"));
        Baytlar sifreli(alan.at("PT").size());
        Etiket etiket{};
        ASSERT_EQ(GuvenliKanal(anahtar).sifrele(nonceYap(alan.at("IV")), dilim(alan.at("AAD")),
                                                dilim(alan.at("PT")), sifreli.data(), etiket),
                  Sonuc::BASARILI);
        EXPECT_EQ(sifreli, alan.at("CT")) << "vektor " << i;
        EXPECT_EQ(etiket, diziye<ETIKET_BOYU>(alan.at("Tag"))) << "vektor " << i;
    }
}

// Vektörlerin bir bölümünün etiketi bilerek yanlıştır (FAIL); onlar reddedilmelidir.
TEST(GuvenliKanal, NistCozmeVektorleriAyniSonucuVerir)
{
    const std::vector<Vektor> vektorler = vektorleriOku("COZ");
    ASSERT_EQ(vektorler.size(), NIST_VEKTOR_SAYISI);
    std::size_t reddedilen = 0U;
    for (std::size_t i = 0U; i < vektorler.size(); ++i)
    {
        const auto& alan = vektorler[i].alanlar;
        const Anahtar anahtar = diziye<ANAHTAR_BOYU>(alan.at("Key"));
        Baytlar metin(alan.at("CT").size());
        const Sonuc sonuc =
            GuvenliKanal(anahtar).coz(nonceYap(alan.at("IV")), dilim(alan.at("AAD")), dilim(alan.at("CT")),
                                      diziye<ETIKET_BOYU>(alan.at("Tag")), metin.data());
        if (vektorler[i].reddedilmeli)
        {
            ++reddedilen;
            EXPECT_EQ(sonuc, Sonuc::DUZELTILEMEDI) << "vektor " << i;
            continue;
        }
        EXPECT_EQ(sonuc, Sonuc::BASARILI) << "vektor " << i;
        EXPECT_EQ(metin, alan.at("PT")) << "vektor " << i;
    }
    EXPECT_GT(reddedilen, 0U);
    EXPECT_LT(reddedilen, vektorler.size());
}

TEST(Nonce, CihazVeSayacKucukBaytOnceYazilir)
{
    const Nonce nonce{0x04030201U, 0x0C0B0A0908070605U};
    EXPECT_EQ(nonce.baytlar(), (std::array<uint8_t, NONCE_BOYU>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
}

TEST_F(GuvenliKanalPaketi, SaglamPaketCozulur)
{
    Baytlar cikti(m_sifreli.size());
    EXPECT_EQ(m_kanal.coz(m_nonce, dilim(m_baslik), dilim(m_sifreli), m_etiket, cikti.data()),
              Sonuc::BASARILI);
    EXPECT_EQ(cikti, m_metin);
    EXPECT_NE(m_sifreli, m_metin);
}

TEST_F(GuvenliKanalPaketi, TekBitiDegisenHerParcaReddedilir)
{
    const auto dene = [this](uint8_t* veri, std::size_t boy)
    {
        for (uint32_t bit = 0U; bit < (boy * BAYT_BIT); ++bit)
        {
            bitiCevir(veri, bit);
            reddedilmeli(m_kanal);
            bitiCevir(veri, bit);
        }
    };
    dene(m_baslik.data(), m_baslik.size());
    dene(m_sifreli.data(), m_sifreli.size());
    dene(m_etiket.data(), m_etiket.size());
}

TEST_F(GuvenliKanalPaketi, BaskaSayacVeyaCihazlaCozulmez)
{
    const Nonce asil = m_nonce;
    m_nonce.sayac = asil.sayac + 1U;
    reddedilmeli(m_kanal);
    m_nonce = {asil.cihaz + 1U, asil.sayac};
    reddedilmeli(m_kanal);
}

TEST_F(GuvenliKanalPaketi, AnahtarinTekBitiFarkliysaCozulmez)
{
    for (uint32_t bit = 0U; bit < (ANAHTAR_BOYU * BAYT_BIT); ++bit)
    {
        Anahtar yanlis = m_anahtar;
        bitiCevir(yanlis.data(), bit);
        reddedilmeli(GuvenliKanal(yanlis));
    }
}

TEST_F(GuvenliKanalPaketi, AyniMetinHerSayactaFarkliSifrelenir)
{
    Baytlar sonraki(m_metin.size());
    Etiket etiket{};
    ASSERT_EQ(m_kanal.sifrele({m_nonce.cihaz, m_nonce.sayac + 1U}, dilim(m_baslik), dilim(m_metin),
                              sonraki.data(), etiket),
              Sonuc::BASARILI);
    EXPECT_NE(sonraki, m_sifreli);
    EXPECT_NE(etiket, m_etiket);
}
