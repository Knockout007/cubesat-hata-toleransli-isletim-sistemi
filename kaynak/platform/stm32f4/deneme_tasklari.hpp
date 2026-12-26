/**
 * @file    deneme_tasklari.hpp
 * @brief   Kartı ve FreeRTOS'u denemek için üç görev. Faz 3'te yerlerini gerçek alt sistemler alacak.
 *
 * @gereksinim G-01
 * @bagimlilik driver/i_gpio.hpp, alt_sistemler/guc/guc_yonetimi.hpp, telemetri/telemetri_kuyrugu.hpp,
 * enjeksiyon/hata_noktasi.hpp, rtos/task.hpp, rtos/log_task.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "driver/i_gpio.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <cstddef>
#include <cstdint>

namespace kupuydu::stm32f4
{

// LED'i yakıp söndürür ve her turda log yazar. Hata enjeksiyonunun hedefidir.
class LedTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 500U;

    template <std::size_t KELIME>
    LedTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, driver::IGpio& led, rtos::LogTask& log,
            enjeksiyon::HataNoktasi& hataNoktasi) noexcept
        : Task("Led", oncelik, yigin), m_led(led), m_log(log), m_hataNoktasi(hataNoktasi)
    {
    }

  private:
    void calis() noexcept override;

    driver::IGpio& m_led;
    rtos::LogTask& m_log;
    enjeksiyon::HataNoktasi& m_hataNoktasi;
};

// Çalışma süresini ve son periyottaki işlemci yükünü log'a yazar.
class DurumTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 2000U;

    template <std::size_t KELIME>
    DurumTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, rtos::LogTask& log) noexcept
        : Task("Durum", oncelik, yigin), m_log(log)
    {
    }

  private:
    void calis() noexcept override;

    rtos::LogTask& m_log;
};

// Güç biriminin durumunu ve telemetri kuyruğundaki ölçümleri log'a yazar. Kuyruğu boşaltan iş 3.6'da
// haberleşme görevine geçecek.
class TelemetriLogTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;

    template <std::size_t KELIME>
    TelemetriLogTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, alt_sistemler::GucYonetimi& guc,
                     telemetri::TelemetriKuyrugu& kuyruk, rtos::LogTask& log) noexcept
        : Task("TelemetriLog", oncelik, yigin), m_guc(guc), m_kuyruk(kuyruk), m_log(log)
    {
    }

  private:
    void calis() noexcept override;
    void gucuYaz() noexcept;
    void cevreyiYaz(const telemetri::TelemetriKaydi& kayit) noexcept;

    alt_sistemler::GucYonetimi& m_guc;
    telemetri::TelemetriKuyrugu& m_kuyruk;
    rtos::LogTask& m_log;
};

} // namespace kupuydu::stm32f4
