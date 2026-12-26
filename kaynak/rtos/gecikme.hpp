/**
 * @file    gecikme.hpp
 * @brief   IGecikme arayüzünün FreeRTOS karşılığı: görevi uyutur, işlemci diğer görevlere kalır.
 *
 * @gereksinim G-01
 * @bagimlilik driver/i_gecikme.hpp, FreeRTOS
 */
#pragma once

#include "driver/i_gecikme.hpp"

#include <FreeRTOS.h>
#include <task.h>

namespace kupuydu::rtos
{

class Gecikme final : public driver::IGecikme
{
  public:
    // Bir tick fazlası: vTaskDelay içinde bulunulan yarım tick'i de saydığı için süre kısa kalabilirdi.
    void bekle(uint32_t sureMs) noexcept override { vTaskDelay(pdMS_TO_TICKS(sureMs) + 1U); }
};

} // namespace kupuydu::rtos
