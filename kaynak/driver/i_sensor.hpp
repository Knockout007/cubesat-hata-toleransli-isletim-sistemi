/**
 * @file    i_sensor.hpp
 * @brief   Faydalı yük sensörünün arayüzü: sıcaklık ve basınç.
 *
 * @gereksinim G-06
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

struct CevreOlcumu
{
    int32_t sicaklikOndaC = 0; // 0,1 derece: 253 = 25,3 C
    int32_t basincPa = 0;
};

class ISensor
{
  public:
    // Yeni bir ölçüm yapar; ölçüm bitene kadar görevi uyutur.
    // Dönüş: BASARILI, DONANIM_HATASI veya ZAMAN_ASIMI. BASARILI değilse cikti değişmez.
    [[nodiscard]] virtual Sonuc oku(CevreOlcumu& cikti) noexcept = 0;

  protected:
    ~ISensor() = default;
};

} // namespace kupuydu::driver
