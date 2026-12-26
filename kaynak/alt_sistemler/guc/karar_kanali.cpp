/**
 * @file    karar_kanali.cpp
 * @brief   KararKanali sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/karar_kanali.hpp, ortak/dogrula.hpp
 */
#include "alt_sistemler/guc/karar_kanali.hpp"

#include "ortak/dogrula.hpp"

#include <type_traits>

namespace kupuydu::alt_sistemler
{

// Kuyruk bayt bayt kopyalar.
static_assert(std::is_trivially_copyable_v<KararTuru> && std::is_trivially_copyable_v<KararOyu>);

void KararKanali::kur() noexcept
{
    for (GirdiKuyrugu& girdi : m_girdiler)
    {
        girdi.kuyruk = xQueueCreateStatic(1U, sizeof(KararTuru), girdi.bellek.data(), &girdi.kayit);
        KUPUYDU_DOGRULA(girdi.kuyruk != nullptr);
    }
    m_oylar = xQueueCreateStatic(OY_KUYRUGU_BOYU, sizeof(KararOyu), m_oyBellegi.data(), &m_oyKaydi);
    KUPUYDU_DOGRULA(m_oylar != nullptr);
}

void KararKanali::dagit(const KararTuru& tur) noexcept
{
    for (const GirdiKuyrugu& girdi : m_girdiler)
    {
        static_cast<void>(xQueueOverwrite(girdi.kuyruk, &tur));
    }
}

bool KararKanali::oyAl(KararOyu& cikti, uint32_t beklemeMs) noexcept
{
    return xQueueReceive(m_oylar, &cikti, pdMS_TO_TICKS(beklemeMs)) == pdPASS;
}

bool KararKanali::girdiAl(uint32_t kopya, KararTuru& cikti, uint32_t beklemeMs) noexcept
{
    return xQueueReceive(m_girdiler[kopya].kuyruk, &cikti, pdMS_TO_TICKS(beklemeMs)) == pdPASS;
}

void KararKanali::oyVer(const KararOyu& oy) noexcept
{
    static_cast<void>(xQueueSend(m_oylar, &oy, 0U));
}

} // namespace kupuydu::alt_sistemler
