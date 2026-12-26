/**
 * @file    i_task_baslatici.hpp
 * @brief   Bir görevi silip baştan başlatan tarafın arayüzü.
 *
 * @details TaskDenetleyici hangi görevin sustuğunu bilir, görevin nasıl silinip kurulduğunu bilmez. O iş
 *          FreeRTOS'a bağlıdır ve bu arayüzün arkasında kalır.
 *
 * @gereksinim G-07
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::rtos
{

class ITaskBaslatici
{
  public:
    // Dönüş: BASARILI veya görev yeniden kurulamadıysa başka bir kod.
    [[nodiscard]] virtual Sonuc yenidenBaslat(uint32_t taskNo) noexcept = 0;

  protected:
    ~ITaskBaslatici() = default;
};

} // namespace kupuydu::rtos
