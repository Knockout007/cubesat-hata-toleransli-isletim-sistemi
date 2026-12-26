/**
 * @file    reset_driver.hpp
 * @brief   Reset nedenini okur ve RTC yedek register'larını IYedekBellek olarak sunar.
 *
 * @gereksinim G-07
 * @bagimlilik driver/i_yedek_bellek.hpp, platform/stm32f4/reset_bayraklari.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_yedek_bellek.hpp"
#include "hata_tolerans/reset_kaydi.hpp"

#include <cstdint>

namespace kupuydu::stm32f4
{

// Kullanılmadan önce RTC'nin saati açılmış olmalıdır; MX_RTC_Init() açar.
class RtcYedekBellek final : public driver::IYedekBellek
{
  public:
    RtcYedekBellek() = default;
    RtcYedekBellek(const RtcYedekBellek&) = delete;
    RtcYedekBellek& operator=(const RtcYedekBellek&) = delete;

    [[nodiscard]] uint32_t oku(uint32_t sira) const noexcept override;
    void yaz(uint32_t sira, uint32_t deger) noexcept override;
};

// Son reset'in nedenini döndürür ve bayrakları siler. Silinmezse bir sonraki reset'te eski neden okunurdu;
// bu yüzden açılışta bir kez çağrılır.
[[nodiscard]] hata_tolerans::ResetNedeni resetNedeniniAl() noexcept;

} // namespace kupuydu::stm32f4
