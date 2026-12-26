/**
 * @file    paylasilan_i2c.hpp
 * @brief   Tek I2C hattını görevler arasında paylaştıran II2c.
 *
 * @details Hattı aynı anda tek görev kullanır, diğerleri uyuyarak sıra bekler. Mutex kullanılmaz: watchdog
 * bir görevi aktarımın ortasında silerse mutex sonsuza dek kilitli kalırdı (K-026). Burada hattın sahibi
 *          kayıtlıdır; yeniden başlatılan görev kendini hâlâ sahip görürse hattı kurtarıp kullanmaya devam
 * eder.
 *
 * @gereksinim G-01, G-04, G-07
 * @bagimlilik driver/i_i2c.hpp, FreeRTOS
 */
#pragma once

#include "driver/i_i2c.hpp"
#include "ortak/sonuc.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <cstdint>

namespace kupuydu::rtos
{

// Dikkat: Yalnızca görevlerden çağrılır, ISR'dan veya kritik bölgeden çağrılmaz.
class PaylasilanI2c final : public driver::II2c
{
  public:
    // Takılı bir hattın bırakılmasından (en çok yaklaşık 35 ms) uzun, görev periyotlarından kısa.
    static constexpr uint32_t EN_COK_BEKLEME_MS = 50U;

    explicit PaylasilanI2c(driver::II2c& hat) noexcept : m_hat(hat) {}

    PaylasilanI2c(const PaylasilanI2c&) = delete;
    PaylasilanI2c& operator=(const PaylasilanI2c&) = delete;

    // Hat EN_COK_BEKLEME_MS içinde boşalmazsa ZAMAN_ASIMI döner.
    [[nodiscard]] Sonuc oku(uint8_t adres, uint8_t registerNo, uint8_t* veri,
                            uint32_t uzunluk) noexcept override;
    [[nodiscard]] Sonuc yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri,
                            uint32_t uzunluk) noexcept override;
    [[nodiscard]] Sonuc kurtar() noexcept override;

  private:
    enum class Istek : uint8_t
    {
        ALINDI,
        MESGUL,
        YARIM_KALMIS, // Hat zaten bu görevin: önceki çalışması aktarımın ortasında silinmiş.
    };

    [[nodiscard]] Istek sahiplen() noexcept;
    [[nodiscard]] Sonuc hattiAl() noexcept;
    // Aktarımın sonucuna göre hattı gerekiyorsa kurtarır ve bırakır; sonucu olduğu gibi döndürür.
    [[nodiscard]] Sonuc hattiBirak(Sonuc sonuc) noexcept;

    driver::II2c& m_hat;
    TaskHandle_t m_sahip = nullptr;
};

} // namespace kupuydu::rtos
