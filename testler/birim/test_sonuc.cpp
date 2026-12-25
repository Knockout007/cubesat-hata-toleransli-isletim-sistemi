/**
 * @file    test_sonuc.cpp
 * @brief   ortak/sonuc.hpp için birim testleri.
 *
 * @details Faz 0'ın amacı derleme ve test zincirinin çalıştığını göstermektir; bu dosya
 *          aynı zamanda test yazım kalıbına (Hazırla → Çalıştır → Doğrula) örnektir.
 *
 * @yazar   Olcaytuğ Kapucu
 */
#include "ortak/sonuc.hpp"

#include <gtest/gtest.h>

using kupuydu::Sonuc;
using kupuydu::kullanilabilirMi;

// Başarılı sonuç kullanılabilir sayılmalı.
TEST(Sonuc, BasariliKullanilabilir)
{
    EXPECT_TRUE(kullanilabilirMi(Sonuc::BASARILI));
}

// Düzeltilmiş hata da kullanılabilir sayılmalı: ECC/TMR işini yaptı demektir.
TEST(Sonuc, DuzeltilenHataKullanilabilir)
{
    EXPECT_TRUE(kullanilabilirMi(Sonuc::DUZELTILDI));
}

// Düzeltilemeyen hata ve diğer tüm hatalar kullanılamaz sayılmalı.
TEST(Sonuc, HatalarKullanilamaz)
{
    EXPECT_FALSE(kullanilabilirMi(Sonuc::DUZELTILEMEDI));
    EXPECT_FALSE(kullanilabilirMi(Sonuc::ZAMAN_ASIMI));
    EXPECT_FALSE(kullanilabilirMi(Sonuc::DONANIM_HATASI));
}

// Bit hatasıyla oluşmuş tanımsız bir değer güvenli tarafta kalmalı (kullanılamaz).
TEST(Sonuc, TanimsizDegerKullanilamaz)
{
    // Hazırla: enum'da olmayan bir değer üret (bit hatasını taklit eder).
    const auto bozukSonuc = static_cast<Sonuc>(0xA5);

    // Çalıştır + Doğrula
    EXPECT_FALSE(kullanilabilirMi(bozukSonuc));
}

// Derleme zamanında da çalıştığını kontrol et: constexpr fonksiyon static_assert içinde kullanılabilir.
static_assert(kullanilabilirMi(Sonuc::BASARILI), "constexpr olarak calismali");
