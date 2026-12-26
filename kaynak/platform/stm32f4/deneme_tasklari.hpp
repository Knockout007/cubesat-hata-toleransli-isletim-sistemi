/**
 * @file    deneme_tasklari.hpp
 * @brief   Kartı ve FreeRTOS'u denemek için üç görev. Faz 3'te yerlerini gerçek alt sistemler alacak.
 *
 * @gereksinim G-01
 * @bagimlilik driver/i_gpio.hpp, alt_sistemler/guc/guc_yonetimi.hpp, driver/i_sensor.hpp,
 * enjeksiyon/hata_noktasi.hpp, rtos/task.hpp, rtos/log_task.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "driver/i_gpio.hpp"
#include "driver/i_sensor.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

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

// Güç birimini çalıştırır, çevre sensörünü okur ve ikisini log'a yazar. Sensör yoksa veya kablosu çıkarsa
// görev çalışmayı sürdürür.
class SensorTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;

    template <std::size_t KELIME>
    SensorTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, alt_sistemler::GucYonetimi& guc,
               driver::ISensor& sensor, rtos::LogTask& log) noexcept
        : Task("Sensor", oncelik, yigin), m_guc(guc), m_sensor(sensor), m_log(log)
    {
    }

  private:
    void calis() noexcept override;
    void gucuYonet() noexcept;
    void cevreyiYaz() noexcept;

    alt_sistemler::GucYonetimi& m_guc;
    driver::ISensor& m_sensor;
    rtos::LogTask& m_log;
};

} // namespace kupuydu::stm32f4
