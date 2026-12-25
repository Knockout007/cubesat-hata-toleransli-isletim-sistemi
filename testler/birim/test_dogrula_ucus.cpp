/**
 * @file    test_dogrula_ucus.cpp
 * @brief   KUPUYDU_DOGRULA makrosunun uçuş derlemesindeki davranışını sınar.
 *
 * @details KUPUYDU_UCUS yalnızca bu dosya için tanımlanır. Bayrak sadece makronun açılımını değiştirdiği
 *          için iki davranış aynı test programında yan yana sınanabilir.
 */
#define KUPUYDU_UCUS
#include "ortak/dogrula.hpp"

#include <gtest/gtest.h>

#include <string>

using kupuydu::DogrulamaKaydi;

namespace
{

std::string sonKosul;
std::string sonDosya;
uint32_t sonSatir = 0U;

void kaydet(const char* kosul, const char* dosya, uint32_t satir)
{
    sonKosul = kosul;
    sonDosya = dosya;
    sonSatir = satir;
}

} // namespace

class DogrulaUcus : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        DogrulamaKaydi::sifirla();
        DogrulamaKaydi::bildiriciAyarla(nullptr);
        sonKosul.clear();
        sonDosya.clear();
        sonSatir = 0U;
    }

    void TearDown() override { SetUp(); }
};

TEST_F(DogrulaUcus, DogruKosulSayaciArtirmaz)
{
    KUPUYDU_DOGRULA(true);

    EXPECT_EQ(DogrulamaKaydi::hataSayisi(), 0U);
}

TEST_F(DogrulaUcus, YanlisKosulSayilirVeCalismaDevamEder)
{
    KUPUYDU_DOGRULA(false);
    KUPUYDU_DOGRULA(false);

    EXPECT_EQ(DogrulamaKaydi::hataSayisi(), 2U);
}

TEST_F(DogrulaUcus, BildiriciKosuluDosyayiVeSatiriAlir)
{
    DogrulamaKaydi::bildiriciAyarla(kaydet);
    const int32_t gerilimMv = 3000;

    const uint32_t beklenenSatir = __LINE__ + 1U;
    KUPUYDU_DOGRULA(gerilimMv > 3300);

    EXPECT_EQ(sonKosul, "gerilimMv > 3300");
    EXPECT_NE(sonDosya.find("test_dogrula_ucus.cpp"), std::string::npos);
    EXPECT_EQ(sonSatir, beklenenSatir);
}

// Koşulun yan etkisi varsa iki kez çalışması hatayı gizleyebilir.
TEST_F(DogrulaUcus, KosulYalnizcaBirKezDegerlendirilir)
{
    uint32_t cagriSayisi = 0U;

    KUPUYDU_DOGRULA(++cagriSayisi == 0U);

    EXPECT_EQ(cagriSayisi, 1U);
}

TEST_F(DogrulaUcus, SifirlamaSayaciBastanBaslatir)
{
    KUPUYDU_DOGRULA(false);

    DogrulamaKaydi::sifirla();

    EXPECT_EQ(DogrulamaKaydi::hataSayisi(), 0U);
}
