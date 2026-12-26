/**
 * @file    ina3221_driver.hpp
 * @brief   INA3221 üç kanallı akım ve gerilim sensörünün driver'ı.
 *
 * @details Sensör her kanalda küçük bir direncin (şönt) üzerindeki gerilimi ölçer; akım, bu gerilimin dirence
 *          bölümüdür. Gerilim, kanalın IN- ucunda ölçülür. Sensör sürekli ölçer, driver son sonucu okur.
 *          Sensör ilk okumada tanınıp ayarlanır. Bir hatadan sonra bu yeniden yapılır; böylece gücü kesilip
 *          gelen sensör kendiliğinden devreye girer.
 *
 * @gereksinim G-04
 * @bagimlilik driver/i_guc_olcer.hpp, driver/i_i2c.hpp
 */
#pragma once

#include "driver/i_guc_olcer.hpp"
#include "driver/i_i2c.hpp"
#include "ortak/sonuc.hpp"

#include <atomic>
#include <cstdint>

namespace kupuydu::driver
{

class Ina3221Driver final : public IGucOlcer
{
  public:
    static constexpr uint8_t VARSAYILAN_ADRES = 0x40U; // A0 ucu GND'ye bağlıyken.
    static constexpr uint32_t VARSAYILAN_SONT_MOHM = 100U;

    // sontMohm: modüldeki şönt direncinin değeri (miliohm), sıfır olamaz.
    explicit Ina3221Driver(II2c& hat, uint8_t adres = VARSAYILAN_ADRES,
                           uint32_t sontMohm = VARSAYILAN_SONT_MOHM) noexcept;

    Ina3221Driver(const Ina3221Driver&) = delete;
    Ina3221Driver& operator=(const Ina3221Driver&) = delete;

    // Birden çok görev çağırabilir; hat rtos::PaylasilanI2c ise okumalar sıraya girer.
    [[nodiscard]] Sonuc oku(uint32_t kanal, GucOlcumu& cikti) noexcept override;

  private:
    [[nodiscard]] Sonuc hazirla() noexcept;
    [[nodiscard]] Sonuc olc(uint32_t kanal, GucOlcumu& cikti) noexcept;
    [[nodiscard]] Sonuc registerOku(uint8_t registerNo, uint16_t& cikti) noexcept;

    II2c& m_hat;
    const uint8_t m_adres;
    const int32_t m_sontMohm;
    std::atomic<bool> m_hazir{false};
};

} // namespace kupuydu::driver
