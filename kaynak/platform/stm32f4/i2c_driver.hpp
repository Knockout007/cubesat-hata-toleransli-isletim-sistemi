/**
 * @file    i2c_driver.hpp
 * @brief   II2c arayüzünün STM32 HAL ile gerçeklemesi (I2C1, PB8 = SCL, PB9 = SDA, 100 kHz).
 *
 * @details Aktarım bitene kadar bekler: en uzun okuma (22 bayt) yaklaşık 2,5 ms sürer. Kilitleme yapmaz;
 *          görevler hatta rtos::PaylasilanI2c üzerinden erişir.
 *
 * @gereksinim G-04, G-06
 * @bagimlilik driver/i_i2c.hpp, STM32 HAL
 */
#pragma once

#include "driver/i_i2c.hpp"
#include "ortak/sonuc.hpp"

#include "main.h"

#include <cstdint>

namespace kupuydu::stm32f4
{

class I2cDriver final : public driver::II2c
{
  public:
    explicit I2cDriver(I2C_HandleTypeDef& i2c) noexcept : m_i2c(i2c) {}

    I2cDriver(const I2cDriver&) = delete;
    I2cDriver& operator=(const I2cDriver&) = delete;

    [[nodiscard]] Sonuc oku(uint8_t adres, uint8_t registerNo, uint8_t* veri,
                            uint32_t uzunluk) noexcept override;
    [[nodiscard]] Sonuc yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri,
                            uint32_t uzunluk) noexcept override;

    // Yarım kalan okumada sensör SDA'yı 0'da tutabilir ve hat hiç boşalmaz. Hatta elle saat verilir, sensör
    // elindeki baytı bitirip hattı bırakır; sonra I2C birimi baştan kurulur.
    [[nodiscard]] Sonuc kurtar() noexcept override;

  private:
    [[nodiscard]] Sonuc sonucaCevir(HAL_StatusTypeDef durum) const noexcept;

    I2C_HandleTypeDef& m_i2c;
};

} // namespace kupuydu::stm32f4
