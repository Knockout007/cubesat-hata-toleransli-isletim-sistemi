/**
 * @file    gpio_driver.hpp
 * @brief   IGpio arayüzünün STM32 HAL ile gerçeklemesi.
 *
 * @details Pini çıkış olarak CubeMX'in ürettiği MX_GPIO_Init() ayarlar.
 *
 * @gereksinim G-04
 * @bagimlilik driver/i_gpio.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_gpio.hpp"

#include "main.h"

#include <cstdint>

namespace kupuydu::stm32f4
{

class GpioDriver final : public driver::IGpio
{
  public:
    // port ve pin: main.h'deki adlar (ör. LED_YESIL_GPIO_Port, LED_YESIL_Pin).
    GpioDriver(GPIO_TypeDef* port, uint16_t pin) noexcept : m_port(port), m_pin(pin) {}

    GpioDriver(const GpioDriver&) = delete;
    GpioDriver& operator=(const GpioDriver&) = delete;

    void yaz(bool yuksek) noexcept override
    {
        HAL_GPIO_WritePin(m_port, m_pin, yuksek ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

    [[nodiscard]] bool oku() const noexcept override
    {
        return HAL_GPIO_ReadPin(m_port, m_pin) == GPIO_PIN_SET;
    }

  private:
    GPIO_TypeDef* const m_port;
    const uint16_t m_pin;
};

} // namespace kupuydu::stm32f4
