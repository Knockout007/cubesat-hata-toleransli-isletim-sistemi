/**
 * @file    paylasilan_uart.hpp
 * @brief   Tek seri portu log ve telemetri arasında paylaştıran IUart.
 *
 * @details Bir gonder() çağrısının baytları arasına başka görevin baytları girmez; paketler ve log satırları
 *          böylece karışmaz. Sahiplik I2C'dekiyle aynıdır (K-026).
 *
 * @gereksinim G-01, G-05, G-07
 * @bagimlilik driver/i_uart.hpp, rtos/kaynak_sahipligi.hpp
 */
#pragma once

#include "driver/i_uart.hpp"
#include "rtos/kaynak_sahipligi.hpp"

#include <cstdint>

namespace kupuydu::rtos
{

class PaylasilanUart final : public driver::IUart
{
  public:
    static constexpr uint32_t EN_COK_BEKLEME_MS = 50U; // En uzun log satırı yaklaşık 10 ms sürer.

    explicit PaylasilanUart(driver::IUart& uart) noexcept : m_uart(uart) {}

    PaylasilanUart(const PaylasilanUart&) = delete;
    PaylasilanUart& operator=(const PaylasilanUart&) = delete;

    // Port EN_COK_BEKLEME_MS içinde boşalmazsa ZAMAN_ASIMI döner, veri gönderilmez.
    [[nodiscard]] Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override;
    void gondermeyiKurtar() noexcept override;

  private:
    [[nodiscard]] bool portuAl() noexcept;

    driver::IUart& m_uart;
    KaynakSahipligi m_sahiplik;
};

} // namespace kupuydu::rtos
