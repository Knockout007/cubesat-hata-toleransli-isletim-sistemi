/**
 * @file    i_bayt_alici.hpp
 * @brief   Dışarıdan bayt bayt veri alan kaynağın arayüzü. Kartta seri port, PC testlerinde sahtesidir.
 *
 * @gereksinim G-05
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

class IBaytAlici
{
  public:
    // Bir bayt gelene kadar, en çok beklemeMs kadar bekler; beklerken diğer görevler çalışır.
    // Dönüş: BASARILI veya ZAMAN_ASIMI (cikti değiştirilmez).
    [[nodiscard]] virtual Sonuc al(uint8_t& cikti, uint32_t beklemeMs) noexcept = 0;

  protected:
    ~IBaytAlici() = default;
};

} // namespace kupuydu::driver
