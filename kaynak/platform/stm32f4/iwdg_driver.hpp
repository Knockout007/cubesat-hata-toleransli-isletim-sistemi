/**
 * @file    iwdg_driver.hpp
 * @brief   IWatchdog arayüzünün STM32'nin bağımsız watchdog'u (IWDG) ile gerçeklemesi.
 *
 * @details IWDG kendi saatiyle (LSI) çalışır; işlemcinin saati dursa bile kartı resetler.
 *          CubeMX'in ürettiği MX_IWDG_Init() onu görevlerden önce başlatır; bir kez başlayınca reset'e kadar
 *          durdurulamaz. Süresi yaklaşık 2 s'dir (K-020).
 *
 * @gereksinim G-07
 * @bagimlilik driver/i_watchdog.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_watchdog.hpp"

#include "main.h"

namespace kupuydu::stm32f4
{

class IwdgDriver final : public driver::IWatchdog
{
  public:
    IwdgDriver() = default;
    IwdgDriver(const IwdgDriver&) = delete;
    IwdgDriver& operator=(const IwdgDriver&) = delete;

    void besle() noexcept override { IWDG->KR = IWDG_KEY_RELOAD; }
};

} // namespace kupuydu::stm32f4
