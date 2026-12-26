/**
 * @file    uart_driver.cpp
 * @brief   UartDriver sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/uart_driver.hpp
 */
#include "platform/stm32f4/uart_driver.hpp"

#include "ortak/dogrula.hpp"

#include <limits>

namespace
{

// HAL'in kesme fonksiyonları C'dir ve nesneyi bilmez; alan driver bu adresten bulunur.
kupuydu::stm32f4::UartDriver* s_alici = nullptr;

} // namespace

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

void UartDriver::gondermeyiKurtar() noexcept
{
    // Yarım kalan gönderimden sonra HAL portu sonsuza dek meşgul sayar.
    static_cast<void>(HAL_UART_AbortTransmit(&m_uart));
}

void UartDriver::almayiBaslat() noexcept
{
    KUPUYDU_DOGRULA(s_alici == nullptr);
    m_almaKuyrugu = xQueueCreateStatic(ALMA_KUYRUGU_BOYU, 1U, m_almaBellegi.data(), &m_almaKaydi);
    KUPUYDU_DOGRULA(m_almaKuyrugu != nullptr);
    s_alici = this;
    sonrakiBaytiBekle();
}

Sonuc UartDriver::al(uint8_t& cikti, uint32_t beklemeMs) noexcept
{
    if (m_almaKuyrugu == nullptr)
    {
        return Sonuc::DONANIM_HATASI;
    }
    const bool geldi = xQueueReceive(m_almaKuyrugu, &cikti, pdMS_TO_TICKS(beklemeMs)) == pdPASS;
    return geldi ? Sonuc::BASARILI : Sonuc::ZAMAN_ASIMI;
}

void UartDriver::baytGeldi() noexcept
{
    BaseType_t gorevUyandi = pdFALSE;
    // Kuyruk doluysa bayt kaybolur; paketin CRC'si tutmaz, metin komutu "bilinmeyen komut" olarak görülür.
    static_cast<void>(xQueueSendFromISR(m_almaKuyrugu, &m_gelenBayt, &gorevUyandi));
    sonrakiBaytiBekle();
    portYIELD_FROM_ISR(gorevUyandi);
}

void UartDriver::almaHatasi() noexcept
{
    // HAL, bayt kaçırınca almayı kapatır. Yeniden açılmazsa kart bir daha komut alamazdı.
    sonrakiBaytiBekle();
}

void UartDriver::sonrakiBaytiBekle() noexcept
{
    // HAL_BUSY: alma zaten açık (ör. HAL'in almayı kapatmadığı gürültü hatası).
    static_cast<void>(HAL_UART_Receive_IT(&m_uart, &m_gelenBayt, 1U));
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

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef*)
{
    if (s_alici != nullptr)
    {
        s_alici->baytGeldi();
    }
}

extern "C" void HAL_UART_ErrorCallback(UART_HandleTypeDef*)
{
    if (s_alici != nullptr)
    {
        s_alici->almaHatasi();
    }
}
