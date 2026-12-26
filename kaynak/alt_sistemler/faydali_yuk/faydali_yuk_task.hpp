/**
 * @file    faydali_yuk_task.hpp
 * @brief   Faydalı yük: çevre sensörünü periyodik okur, ölçümü telemetri kuyruğuna koyar.
 *
 * @details Yükün açık olup olmadığına GucYonetimi karar verir (komut ve güç modu birlikte). Yük kapalıyken
 *          sensöre dokunulmaz ve kayıt üretilmez, ama görev yaşamayı ve kalp atışı vermeyi sürdürür.
 *
 * @gereksinim G-06
 * @bagimlilik alt_sistemler/guc/guc_yonetimi.hpp, driver/i_sensor.hpp, telemetri/telemetri_kuyrugu.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "driver/i_sensor.hpp"
#include "rtos/task.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

class FaydaliYukTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;

    template <std::size_t KELIME>
    FaydaliYukTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, GucYonetimi& guc,
                   driver::ISensor& sensor, telemetri::TelemetriKuyrugu& kuyruk) noexcept
        : Task("FaydaliYuk", oncelik, yigin), m_guc(guc), m_sensor(sensor), m_kuyruk(kuyruk)
    {
    }

  private:
    void calis() noexcept override;

    GucYonetimi& m_guc;
    driver::ISensor& m_sensor;
    telemetri::TelemetriKuyrugu& m_kuyruk;
};

} // namespace kupuydu::alt_sistemler
