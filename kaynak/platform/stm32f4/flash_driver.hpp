/**
 * @file    flash_driver.hpp
 * @brief   IIsaretBellegi arayüzünün, Flash'ın programa ayrılmayan son bölümüyle gerçeklemesi.
 *
 * @details Yeri linker betiğindeki DEFTER bölgesinden gelir (sektör 7, 128 KB). Program yüklemek bu bölgeyi
 *          silmez; bütün çipi silmek siler. Silinirse şifreleme anahtarı da değiştirilmelidir (K-036).
 *
 * @gereksinim G-08
 * @bagimlilik driver/i_isaret_bellegi.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_isaret_bellegi.hpp"

#include <cstdint>

namespace kupuydu::stm32f4
{

class FlashIsaretBellegi final : public driver::IIsaretBellegi
{
  public:
    FlashIsaretBellegi() = default;
    FlashIsaretBellegi(const FlashIsaretBellegi&) = delete;
    FlashIsaretBellegi& operator=(const FlashIsaretBellegi&) = delete;

    [[nodiscard]] uint32_t kelimeSayisi() const noexcept override;
    [[nodiscard]] uint32_t oku(uint32_t sira) const noexcept override;
    [[nodiscard]] Sonuc isaretle(uint32_t sira) noexcept override;
};

} // namespace kupuydu::stm32f4
