/**
 * @file    kritik_bolge.hpp
 * @brief   IKilit arayüzünün FreeRTOS karşılığı: kısa süre görev değişimini ve kesmeleri durdurur.
 *
 * @details Neden mutex değil: K-018.
 *          Dikkat: ISR içinden kullanılmaz. Kilitliyken bekleyen bir işlem (log, UART) yapılmaz.
 *
 * @gereksinim G-01, G-02
 * @bagimlilik ortak/kilit.hpp, FreeRTOS
 */
#pragma once

#include "ortak/kilit.hpp"

#include <FreeRTOS.h>
#include <task.h>

namespace kupuydu::rtos
{

class KritikBolge final : public IKilit
{
  public:
    void kilitle() noexcept override { taskENTER_CRITICAL(); }
    void birak() noexcept override { taskEXIT_CRITICAL(); }
};

} // namespace kupuydu::rtos
