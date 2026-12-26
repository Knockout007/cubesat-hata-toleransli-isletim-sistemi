/**
 * @file    kaynak_sahipligi.cpp
 * @brief   KaynakSahipligi sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/kaynak_sahipligi.hpp, rtos/kritik_bolge.hpp
 */
#include "rtos/kaynak_sahipligi.hpp"

#include "rtos/kritik_bolge.hpp"

namespace kupuydu::rtos
{

KaynakSahipligi::Durum KaynakSahipligi::al(uint32_t enCokMs) noexcept
{
    // Yeniden başlatılan görev aynı statik kaydı kullandığı için tanıtıcısı (handle) değişmez.
    const TaskHandle_t ben = xTaskGetCurrentTaskHandle();
    const TickType_t baslangic = xTaskGetTickCount();
    do
    {
        {
            KritikBolge kilit;
            const KilitKoruyucu koruyucu(kilit);
            if (m_sahip == ben)
            {
                return Durum::YARIM_KALMIS;
            }
            if (m_sahip == nullptr)
            {
                m_sahip = ben;
                return Durum::ALINDI;
            }
        }
        // Uyumak gerekir: kaynağı tutan görevin önceliği düşükse ancak böyle işini bitirebilir.
        vTaskDelay(1U);
    } while ((xTaskGetTickCount() - baslangic) < pdMS_TO_TICKS(enCokMs));
    return Durum::ZAMAN_ASIMI;
}

void KaynakSahipligi::birak() noexcept
{
    KritikBolge kilit;
    const KilitKoruyucu koruyucu(kilit);
    m_sahip = nullptr;
}

} // namespace kupuydu::rtos
