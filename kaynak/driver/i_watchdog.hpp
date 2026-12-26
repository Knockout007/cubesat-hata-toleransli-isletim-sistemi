/**
 * @file    i_watchdog.hpp
 * @brief   Donanım watchdog'unun arayüzü.
 *
 * @details Watchdog belli bir süre beslenmezse kartı resetler. Kartta IWDG, PC testlerinde sahtesi takılır.
 *
 * @gereksinim G-07
 * @bagimlilik yok
 */
#pragma once

namespace kupuydu::driver
{

class IWatchdog
{
  public:
    virtual void besle() noexcept = 0;

  protected:
    ~IWatchdog() = default;
};

} // namespace kupuydu::driver
