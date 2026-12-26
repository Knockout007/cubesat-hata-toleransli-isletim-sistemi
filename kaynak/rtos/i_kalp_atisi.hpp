/**
 * @file    i_kalp_atisi.hpp
 * @brief   Görevlerin "yaşıyorum" bildirimini alan tarafın arayüzü.
 *
 * @details Task sınıfı alt katmandadır ve üst katmandaki TaskDenetleyici'yi bilmemelidir (MIMARI §1);
 *          yalnızca bu arayüzü bilir.
 *
 * @gereksinim G-07
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::rtos
{

class IKalpAtisiAlici
{
  public:
    virtual void kalpAtisi(uint32_t taskNo, uint32_t simdiMs) noexcept = 0;

  protected:
    ~IKalpAtisiAlici() = default;
};

} // namespace kupuydu::rtos
