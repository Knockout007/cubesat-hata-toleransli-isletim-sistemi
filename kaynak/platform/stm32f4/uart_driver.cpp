/**
 * @file    uart_driver.cpp
 * @brief   UartDriver sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/uart_driver.hpp
 */
#include "platform/stm32f4/uart_driver.hpp"

#include <limits>

namespace kupuydu::stm32f4
{

Sonuc UartDriver::gonder(const uint8_t* veri, uint32_t uzunluk) noexcept
{
    constexpr uint32_t ZAMAN_ASIMI_MS = 100U; // En uzun log satırının yaklaşık 12 katı.

    if ((veri == nullptr) || (uzunluk == 0U) || (uzunluk > std::numeric_limits<uint16_t>::max()))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    switch (HAL_UART_Transmit(&m_uart, veri, static_cast<uint16_t>(uzunluk), ZAMAN_ASIMI_MS))
    {
    case HAL_OK:
        return Sonuc::BASARILI;
    case HAL_TIMEOUT:
        return Sonuc::ZAMAN_ASIMI;
    default:
        return Sonuc::DONANIM_HATASI;
    }
}

void UartDriver::acilGonder(const char* yazi) noexcept
{
    constexpr uint32_t EN_UZUN_YAZI = 256U;
    constexpr uint32_t EN_COK_BEKLEME =
        100'000U; // Bir baytın süresinden (87 us) uzun; döngü sınırsız kalmasın.

    for (uint32_t i = 0U; (i < EN_UZUN_YAZI) && (yazi[i] != '\0'); ++i)
    {
        uint32_t bekleme = 0U;
        while (((m_uart.Instance->SR & USART_SR_TXE) == 0U) && (bekleme < EN_COK_BEKLEME))
        {
            ++bekleme;
        }
        m_uart.Instance->DR = static_cast<uint8_t>(yazi[i]);
    }
}

} // namespace kupuydu::stm32f4
