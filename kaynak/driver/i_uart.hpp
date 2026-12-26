/**
 * @file    i_uart.hpp
 * @brief   Seri port (UART) arayüzü.
 *
 * @gereksinim G-05
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

class IUart
{
  public:
    // Veriyi gönderir ve gönderim bitene kadar bekler.
    // Dönüş: BASARILI, ZAMAN_ASIMI veya DONANIM_HATASI.
    [[nodiscard]] virtual Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept = 0;

    // Görev gönderimin ortasında silindiyse portu yeniden kullanılır hale getirir. Yarım kalan veri kaybolur.
    virtual void gondermeyiKurtar() noexcept = 0;

  protected:
    ~IUart() = default;
};

} // namespace kupuydu::driver
