/**
 * @file    uart_driver.hpp
 * @brief   IUart ve IBaytAlici arayüzlerinin STM32 HAL ile gerçeklemesi.
 *
 * @details Gönderme bekleyerek, alma kesmeyle yapılır: 115200 baud'da baytlar 87 us arayla gelir, bir görev
 * bu hıza yetişemezdi. Kesme baytı FreeRTOS stream buffer'ına koyar, görev oradan okur.
 *
 * @gereksinim G-05
 * @bagimlilik driver/i_uart.hpp, driver/i_bayt_alici.hpp, FreeRTOS, STM32 HAL
 */
#pragma once

#include "driver/i_bayt_alici.hpp"
#include "driver/i_uart.hpp"
#include "ortak/sonuc.hpp"

#include "main.h"

#include <FreeRTOS.h>
#include <stream_buffer.h>

#include <array>
#include <cstdint>

namespace kupuydu::stm32f4
{

class UartDriver final : public driver::IUart, public driver::IBaytAlici
{
  public:
    explicit UartDriver(UART_HandleTypeDef& uart) noexcept : m_uart(uart) {}

    UartDriver(const UartDriver&) = delete;
    UartDriver& operator=(const UartDriver&) = delete;

    // Dikkat: aynı anda tek görev çağırabilir.
    [[nodiscard]] Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override;

    // Almayı açar. FreeRTOS başlamadan önce bir kez çağrılır; çağrılmazsa al() kullanılamaz.
    void almayiBaslat() noexcept;

    [[nodiscard]] Sonuc al(uint8_t& cikti, uint32_t beklemeMs) noexcept override;

    // Yalnızca HAL'in kesme fonksiyonları çağırır.
    void baytGeldi() noexcept;
    void almaHatasi() noexcept;

    // Program durmadan önceki son mesaj için. HAL'i ve kesmeleri kullanmaz, bu yüzden sistem bozukken de
    // çalışır. Yarım kalmış bir satırın arasına yazabilir.
    void acilGonder(const char* yazi) noexcept;

  private:
    static constexpr uint32_t ALMA_BUFFER_BOYU = 64U; // En uzun komutun iki katı.

    void sonrakiBaytiBekle() noexcept;

    UART_HandleTypeDef& m_uart;
    uint8_t m_gelenBayt = 0U;
    // FreeRTOS bir baytı boş tuttuğu için bellek bir fazladır.
    std::array<uint8_t, ALMA_BUFFER_BOYU + 1U> m_almaBellegi{};
    StaticStreamBuffer_t m_almaKaydi{};
    StreamBufferHandle_t m_almaBufferi = nullptr;
};

} // namespace kupuydu::stm32f4
