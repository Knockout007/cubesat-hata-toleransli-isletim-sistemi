/**
 * @file    i_yedek_bellek.hpp
 * @brief   Reset'te silinmeyen küçük belleğin arayüzü.
 *
 * @details Kartta RTC yedek register'larıdır (STM32F446: 20 adet, 32 bit). Reset'e dayanır, güç kesilince
 *          sıfırlanır.
 *
 * @gereksinim G-07
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::driver
{

class IYedekBellek
{
  public:
    static constexpr uint32_t KELIME_SAYISI = 20U;

    // sira KELIME_SAYISI'ndan küçük olmalıdır.
    [[nodiscard]] virtual uint32_t oku(uint32_t sira) const noexcept = 0;
    virtual void yaz(uint32_t sira, uint32_t deger) noexcept = 0;

  protected:
    ~IYedekBellek() = default;
};

} // namespace kupuydu::driver
