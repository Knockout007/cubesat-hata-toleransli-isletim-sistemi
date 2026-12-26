/**
 * @file    telemetri_kuyrugu.cpp
 * @brief   TelemetriKuyrugu sınıfının gerçeklemesi.
 *
 * @bagimlilik telemetri/telemetri_kuyrugu.hpp, ortak/dogrula.hpp
 */
#include "telemetri/telemetri_kuyrugu.hpp"

#include "ortak/dogrula.hpp"

#include <type_traits>

namespace kupuydu::telemetri
{

// Kuyruk bayt bayt kopyalar.
static_assert(std::is_trivially_copyable_v<TelemetriKaydi>);

void TelemetriKuyrugu::kur() noexcept
{
    m_kuyruk = xQueueCreateStatic(BOY, sizeof(TelemetriKaydi), m_bellek.data(), &m_kuyrukKaydi);
    KUPUYDU_DOGRULA(m_kuyruk != nullptr);
}

void TelemetriKuyrugu::ekle(const TelemetriKaydi& kayit) noexcept
{
    if (xQueueSend(m_kuyruk, &kayit, 0U) == pdPASS)
    {
        return;
    }
    TelemetriKaydi enEski;
    if (xQueueReceive(m_kuyruk, &enEski, 0U) == pdPASS)
    {
        m_atilanSayisi.fetch_add(1U);
    }
    // Açılan yeri araya giren başka bir görev kapmış olabilir; o zaman bu kayıt atılır.
    if (xQueueSend(m_kuyruk, &kayit, 0U) != pdPASS)
    {
        m_atilanSayisi.fetch_add(1U);
    }
}

bool TelemetriKuyrugu::al(TelemetriKaydi& cikti, uint32_t beklemeMs) noexcept
{
    return xQueueReceive(m_kuyruk, &cikti, pdMS_TO_TICKS(beklemeMs)) == pdPASS;
}

} // namespace kupuydu::telemetri
