/**
 * @file    uart_driver.hpp
 * @brief   IUart arayüzünün STM32 HAL ile gerçeklemesi.
 *
 * @gereksinim G-05
 * @bagimlilik driver/i_uart.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_uart.hpp"
#include "ortak/sonuc.hpp"

#include "main.h"

#include <cstdint>

namespace kupuydu::stm32f4
{

class UartDriver final : public driver::IUart
{
  public:
    explicit UartDriver(UART_HandleTypeDef& uart) noexcept : m_uart(uart) {}

    UartDriver(const UartDriver&) = delete;
    UartDriver& operator=(const UartDriver&) = delete;

    // Dikkat: aynı anda tek görev çağırabilir.
    [[nodiscard]] Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override;

    // Program durmadan önceki son mesaj için. HAL'i ve kesmeleri kullanmaz, bu yüzden sistem bozukken de
    // çalışır. Yarım kalmış bir satırın arasına yazabilir.
    void acilGonder(const char* yazi) noexcept;

  private:
    UART_HandleTypeDef& m_uart;
};

} // namespace kupuydu::stm32f4
