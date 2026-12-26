/**
 * @file    i_guc_olcer.hpp
 * @brief   Yüklerin akımını ve gerilimini ölçen sensörün arayüzü.
 *
 * @gereksinim G-04
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

struct GucOlcumu
{
    int32_t gerilimMv = 0;
    int32_t akimUa = 0; // Mikroamper: bir ölçüm adımı 1 mA'den küçük olduğu için mA yetmez.
};

class IGucOlcer
{
  public:
    static constexpr uint32_t KANAL_SAYISI = 3U;

    // Bir kanalın son ölçümünü okur. kanal: 0, 1 veya 2.
    // Dönüş: BASARILI, GECERSIZ_PARAMETRE, DONANIM_HATASI veya ZAMAN_ASIMI. BASARILI değilse cikti değişmez.
    [[nodiscard]] virtual Sonuc oku(uint32_t kanal, GucOlcumu& cikti) noexcept = 0;

  protected:
    ~IGucOlcer() = default;
};

} // namespace kupuydu::driver
