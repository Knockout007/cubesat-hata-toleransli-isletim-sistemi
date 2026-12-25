/**
 * @file    rastgele_uretec.hpp
 * @brief   Simülasyonlar için tekrarlanabilir rastgele sayı üreteci.
 *
 * @details std::poisson_distribution gibi standart dağılımların algoritması derleyiciden derleyiciye değişir;
 *          aynı seed başka bir bilgisayarda başka sonuç verebilir. Burada yalnızca çıktısı standartla
 *          sabitlenmiş mt19937_64 kullanılır, dağılımlar onun üstüne elle kurulur.
 *
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>
#include <random>

namespace kupuydu::masaustu
{

class RastgeleUretec
{
  public:
    // akis: aynı seed'den bağımsız diziler türetir. Her deney noktası kendi akışını kullanır; böylece bir
    // noktanın ayarı değişince diğer noktaların sonucu değişmez.
    RastgeleUretec(uint64_t seed, uint64_t akis);

    [[nodiscard]] uint32_t kelime();

    // [0, sinir) aralığında eşit olasılıklı tamsayı. sinir sıfır olamaz.
    [[nodiscard]] uint32_t tamsayi(uint32_t sinir);

    // Birim hızlı olaylar arasındaki süre (ortalaması 1 olan üstel dağılım).
    [[nodiscard]] double ustelAralik();

    // Verilen ortalamaya sahip Poisson dağılımından olay sayısı.
    [[nodiscard]] uint32_t poisson(double ortalama);

  private:
    std::mt19937_64 m_motor;
};

} // namespace kupuydu::masaustu
