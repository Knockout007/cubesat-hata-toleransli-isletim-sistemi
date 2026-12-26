/**
 * @file    i_gecikme.hpp
 * @brief   Belirli bir süre bekleme arayüzü. Kartta görev uyur, PC testlerinde süre yalnızca kaydedilir.
 *
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::driver
{

class IGecikme
{
  public:
    // En az sureMs kadar bekler.
    virtual void bekle(uint32_t sureMs) noexcept = 0;

  protected:
    ~IGecikme() = default;
};

} // namespace kupuydu::driver
