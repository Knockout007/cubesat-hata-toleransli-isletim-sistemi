/**
 * @file    latch_up_taklidi.hpp
 * @brief   Akım sensörü ile güç biriminin arasına girip bir yükün latch-up'a girdiğini taklit eder.
 *
 * @details Seçilen yükün ölçülen akımına fazladan akım eklenir. Gerçek latch-up gibi, yükün gücü kesilene
 * kadar sürer; kesilince kendiliğinden geçer. Güç birimi ölçümün taklit olduğunu bilmez. Uçuş derlemesinde
 * yoktur.
 *
 * @gereksinim G-09
 * @bagimlilik driver/i_guc_olcer.hpp, driver/i_gpio.hpp
 */
#pragma once

#include "driver/i_gpio.hpp"
#include "driver/i_guc_olcer.hpp"

#include <array>
#include <atomic>
#include <cstdint>

namespace kupuydu::enjeksiyon
{

class LatchUpTaklidi final : public driver::IGucOlcer
{
  public:
    using Pinler = std::array<const driver::IGpio*, KANAL_SAYISI>;

    static constexpr int32_t EK_AKIM_UA = 40'000;

    // pinler: kanal sırasıyla yükleri açan pinler. Pin 0 iken yük açıktır (K-027).
    LatchUpTaklidi(driver::IGucOlcer& sensor, const Pinler& pinler) noexcept
        : m_sensor(sensor), m_pinler(pinler)
    {
    }

    LatchUpTaklidi(const LatchUpTaklidi&) = delete;
    LatchUpTaklidi& operator=(const LatchUpTaklidi&) = delete;

    // Yükü latch-up'a sokar. Başka görevden çağrılabilir.
    // Dönüş: false ise yük kapalı; gücü olmayan devrede latch-up oluşmaz.
    [[nodiscard]] bool baslat(uint32_t kanal) noexcept;

    [[nodiscard]] Sonuc oku(uint32_t kanal, driver::GucOlcumu& cikti) noexcept override;

  private:
    [[nodiscard]] bool acikMi(uint32_t kanal) const noexcept { return !m_pinler[kanal]->oku(); }

    driver::IGucOlcer& m_sensor;
    const Pinler m_pinler;
    std::array<std::atomic<bool>, KANAL_SAYISI> m_kilitli{};
};

} // namespace kupuydu::enjeksiyon
