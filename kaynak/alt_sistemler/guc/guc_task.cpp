/**
 * @file    guc_task.cpp
 * @brief   GucTask sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/guc_task.hpp, ortak/dogrula.hpp
 */
#include "alt_sistemler/guc/guc_task.hpp"

#include "ortak/dogrula.hpp"

namespace kupuydu::alt_sistemler
{

void GucTask::calis() noexcept
{
    KUPUYDU_DOGRULA(m_kopya < KararKanali::KOPYA_SAYISI);
    m_kanal.supheyiKaldir(m_kopya);
    bool durumBozuk = false; // Deney: yalnızca yeniden başlatmanın düzelttiği kalıcı bozulma.
    for (;;)
    {
        KararTuru tur;
        if (m_kanal.girdiAl(m_kopya, tur, GIRDI_BEKLEME_MS))
        {
            const enjeksiyon::Bozulma bozulma = m_hataNoktasi.bozulmaAl();
            durumBozuk = durumBozuk || (bozulma == enjeksiyon::Bozulma::DURUM);
            if (durumBozuk || (bozulma == enjeksiyon::Bozulma::GIRDI))
            {
                tur.girdi.dolulukBinde = 0U; // Kopya bataryayı boş sanır.
            }
            m_kanal.oyVer({tur.tur, m_kopya, kararVer(tur.girdi)});
        }
        if (!m_kanal.supheliMi(m_kopya))
        {
            kalpAtisi();
        }
        m_hataNoktasi.uygula();
    }
}

} // namespace kupuydu::alt_sistemler
