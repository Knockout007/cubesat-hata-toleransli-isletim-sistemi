/**
 * @file    task.cpp
 * @brief   Task sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/task.hpp
 */
#include "rtos/task.hpp"

namespace kupuydu::rtos
{

Sonuc Task::baslat() noexcept
{
    if (m_task != nullptr)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    m_task = xTaskCreateStatic(&Task::giris, m_ad, m_yiginKelime, this, m_oncelik, m_yigin, &m_kayit);
    return (m_task != nullptr) ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
}

Sonuc Task::yenidenBaslat() noexcept
{
    // Çalışan görev kendi yığınını silemez: FreeRTOS silmeyi sonraya bırakır, yığın o arada yeniden
    // kullanılırdı.
    if ((m_task == nullptr) || (m_task == xTaskGetCurrentTaskHandle()))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    vTaskDelete(m_task);
    m_task = nullptr;
    return baslat();
}

void Task::denetimeBagla(IKalpAtisiAlici& alici, uint32_t taskNo) noexcept
{
    m_alici = &alici;
    m_taskNo = taskNo;
}

uint32_t Task::simdiMs() noexcept
{
    static_assert(configTICK_RATE_HZ == 1000, "simdiMs() 1 ms'lik tick varsayar.");
    return xTaskGetTickCount();
}

void Task::kalpAtisi() noexcept
{
    if (m_alici != nullptr)
    {
        m_alici->kalpAtisi(m_taskNo, simdiMs());
    }
}

void Task::periyotBekle(TickType_t& sonUyanma, uint32_t periyotMs) noexcept
{
    vTaskDelayUntil(&sonUyanma, pdMS_TO_TICKS(periyotMs));
}

void Task::giris(void* nesne) noexcept
{
    static_cast<Task*>(nesne)->calis();
    // FreeRTOS'ta görev fonksiyonundan dönmek yasaktır. Askıya alınan görev susar ve denetleyici devreye
    // girer.
    for (;;)
    {
        vTaskSuspend(nullptr);
    }
}

} // namespace kupuydu::rtos
