/**
 * @file    denetleyici_task.hpp
 * @brief   TaskDenetleyici'yi düzenli çalıştıran, en yüksek öncelikli görev.
 *
 * @details Karar mantığı TaskDenetleyici'dedir ve PC'de test edilir. Bu sınıf onu FreeRTOS'a bağlar: saati
 * verir, susan görevi siler ve yeniden kurar, olanı log'a yazar.
 *
 *          Önceliği en yüksek olmalıdır. Sonsuz döngüye giren bir görev kendinden düşük öncelikli herkesi
 * durdurur; denetleyici de onların arasında olsaydı kilidi kimse çözemezdi.
 *
 * @gereksinim G-07
 * @bagimlilik hata_tolerans/task_denetleyici.hpp, rtos/task.hpp, rtos/log_task.hpp
 */
#pragma once

#include "driver/i_watchdog.hpp"
#include "hata_tolerans/task_denetleyici.hpp"
#include "ortak/sonuc.hpp"
#include "rtos/i_task_baslatici.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace kupuydu::hata_tolerans
{

class DenetleyiciTask final : public rtos::Task, private rtos::ITaskBaslatici
{
  public:
    static constexpr uint32_t PERIYOT_MS = 100U;

    template <std::size_t KELIME>
    DenetleyiciTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, driver::IWatchdog& watchdog,
                    rtos::LogTask& log) noexcept
        : Task("Denetleyici", oncelik, yigin), m_log(log), m_denetleyici(*this, watchdog)
    {
    }

    // Görevi izlemeye alır. Görev ve denetleyici başlamadan önce çağrılır.
    // zamanAsimiMs: yüksek öncelikli görevlere daha kısa süre verilmelidir. Kilitlenen görev düşük öncelikli
    // görevleri de susturur; önce suçlu fark edilirse diğerleri kendiliğinden düzelir (K-022).
    // Dönüş: TaskDenetleyici::kaydet() ile aynı.
    [[nodiscard]] Sonuc izle(Task& task, uint32_t zamanAsimiMs) noexcept;

  private:
    void calis() noexcept override;
    [[nodiscard]] Sonuc yenidenBaslat(uint32_t taskNo) noexcept override;
    void olaylariYaz(const TaskDenetleyici::Olaylar& olaylar) noexcept;

    rtos::LogTask& m_log;
    TaskDenetleyici m_denetleyici;
    std::array<Task*, TaskDenetleyici::MAKS_TASK> m_tasklar{};
};

} // namespace kupuydu::hata_tolerans
