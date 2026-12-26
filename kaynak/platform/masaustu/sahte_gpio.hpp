/**
 * @file    sahte_gpio.hpp
 * @brief   PC testleri için sahte çıkış pini.
 *
 * @bagimlilik driver/i_gpio.hpp
 */
#pragma once

#include "driver/i_gpio.hpp"

#include <atomic>
#include <cstdint>

namespace kupuydu::masaustu
{

class SahteGpio final : public driver::IGpio
{
  public:
    void yaz(bool yuksek) noexcept override
    {
        m_yuksek = yuksek;
        ++m_yazmaSayisi;
    }

    [[nodiscard]] bool oku() const noexcept override { return m_yuksek; }

    [[nodiscard]] uint32_t yazmaSayisi() const noexcept { return m_yazmaSayisi; }

  private:
    // FreeRTOS testlerinde farklı görevler (iş parçacıkları) erişir.
    std::atomic<bool> m_yuksek{false};
    std::atomic<uint32_t> m_yazmaSayisi{0U};
};

} // namespace kupuydu::masaustu
