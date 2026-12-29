/**
 * @file    task.cpp
 * @brief   Task sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/task.hpp
 */
#include "rtos/task.hpp"

#include <algorithm>

namespace kupuydu::rtos
{

namespace
{

constexpr StackType_t KORUMA_DESENI = 0x5AFE5AFEU;
// Korumanın en altı. Buraya yazıldıysa taşma dışarı çıkmış sayılır.
constexpr std::ptrdiff_t SINIR_KELIME = 4;

} // namespace

Sonuc Task::baslat() noexcept
{
    if (m_task != nullptr)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    m_koruma.fill(KORUMA_DESENI);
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

bool Task::tasmaKorumadaKaldiMi() const noexcept
{
    return std::all_of(m_koruma.begin(), m_koruma.begin() + SINIR_KELIME,
                       [](StackType_t kelime) { return kelime == KORUMA_DESENI; });
}

YiginDurumu Task::yiginDurumu() const noexcept
{
    // nullptr FreeRTOS'ta "çağıran görev" demektir; başlamamış görev yerine çağıranın yığını ölçülürdü.
    const uint32_t kalanKelime =
        (m_task != nullptr) ? static_cast<uint32_t>(uxTaskGetStackHighWaterMark(m_task)) : m_yiginKelime;
    constexpr auto KELIME_BAYT = static_cast<uint32_t>(sizeof(StackType_t));
    return {m_ad, kalanKelime * KELIME_BAYT, m_yiginKelime * KELIME_BAYT};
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

void Task::periyotVeyaUyanmaBekle(TickType_t& sonUyanma, uint32_t periyotMs) noexcept
{
    const TickType_t periyot = pdMS_TO_TICKS(periyotMs);
    const TickType_t gecen = xTaskGetTickCount() - sonUyanma;
    if (ulTaskNotifyTake(pdTRUE, (gecen < periyot) ? (periyot - gecen) : 0U) == 0U)
    {
        sonUyanma += periyot;
    }
}

void Task::uyandir() noexcept
{
    vTaskNotifyGiveFromISR(m_task, nullptr);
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
