/**
 * @file    hakem_task.cpp
 * @brief   HakemTask sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/hakem_task.hpp, hata_tolerans/koruma.hpp, ortak/satir_yazici.hpp
 */
#include "enjeksiyon/hakem_task.hpp"

#include "hata_tolerans/koruma.hpp"
#include "ortak/satir_yazici.hpp"

namespace kupuydu::enjeksiyon
{

namespace
{

#if defined(__OPTIMIZE__)
constexpr uint32_t OPTIMIZE = 1U;
#else
constexpr uint32_t OPTIMIZE = 0U;
#endif

} // namespace

void HakemTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t yazilanToplam = 0U;
    uint32_t sessizTur = EN_COK_SESSIZLIK_TURU; // İlk satır hemen yazılır.
    for (;;)
    {
        m_ecc.denetle();
        const TmrEtkisi tmr = m_tmr.etki();
        const uint32_t eccSdc = m_ecc.sdcSayisi();
        // Sayaçlar yalnızca artar; toplam aynıysa hiçbiri değişmemiştir.
        const uint32_t toplam = eccSdc + tmr.sdc + tmr.maskelenen + tmr.kayip;
        if ((toplam != yazilanToplam) || (sessizTur >= EN_COK_SESSIZLIK_TURU))
        {
            yaz(eccSdc, tmr);
            yazilanToplam = toplam;
            sessizTur = 0U;
        }
        ++sessizTur;
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

void HakemTask::yaz(uint32_t eccSdc, const TmrEtkisi& tmr) noexcept
{
    namespace koruma = hata_tolerans::koruma;
    static_cast<void>(m_log.yaz(SatirYazici()
                                    .metin("[hakem] derleme ")
                                    .sayi(koruma::TMR ? 1U : 0U)
                                    .metin(" ")
                                    .sayi(koruma::ECC ? 1U : 0U)
                                    .metin(" ")
                                    .sayi(koruma::YAZILIM_WATCHDOG ? 1U : 0U)
                                    .metin(" ")
                                    .sayi(OPTIMIZE)
                                    .metin(", ecc sdc ")
                                    .sayi(eccSdc)
                                    .metin(", tmr sdc ")
                                    .sayi(tmr.sdc)
                                    .metin(" maske ")
                                    .sayi(tmr.maskelenen)
                                    .metin(" kayip ")
                                    .sayi(tmr.kayip)
                                    .metin(", zaman ")
                                    .sayi(simdiMs())
                                    .metin(" ms")));
}

} // namespace kupuydu::enjeksiyon
