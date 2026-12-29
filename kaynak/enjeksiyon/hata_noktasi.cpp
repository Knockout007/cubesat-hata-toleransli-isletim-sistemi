/**
 * @file    hata_noktasi.cpp
 * @brief   HataNoktasi sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/hata_noktasi.hpp
 */
#include "enjeksiyon/hata_noktasi.hpp"

#include "ortak/satir_yazici.hpp"
#include "rtos/task.hpp"

#include <cstddef>

namespace kupuydu::enjeksiyon
{

#if defined(KUPUYDU_HATA_ENJEKSIYONU)
namespace
{

const char* kilitlenmeAdi(Kilitlenme tur) noexcept
{
    switch (tur)
    {
    case Kilitlenme::DONGU:
        return "dongu";
    case Kilitlenme::BLOKE:
        return "bloke";
    case Kilitlenme::TASMA:
        return "tasma";
    case Kilitlenme::YAZMA_KOD:
        return "yazma_kod";
    case Kilitlenme::YAZMA_KRITIK:
        return "yazma_kritik";
    default:
        return "bilinmeyen";
    }
}

// Çağıran görevin yığınını koruma bölgesinin ortasına kadar taşırır. Fazla derin çağrı zinciri de aynı
// yerlere yazardı; derinlik burada bellidir, böylece deney her seferinde aynı taşmayı üretir.
void yiginiTasir() noexcept
{
    constexpr auto TASMA_KELIME = static_cast<std::ptrdiff_t>(rtos::YIGIN_KORUMA_KELIME / 2U);
    constexpr std::ptrdiff_t DENETLENEN_KELIME = 4; // FreeRTOS yığının en altındaki 16 bayta bakar.
    TaskStatus_t durum{};
    vTaskGetInfo(nullptr, &durum, pdFALSE, eRunning);
    volatile StackType_t* const taban = durum.pxStackBase; // volatile: derleyici yazmaları silmesin.
    for (std::ptrdiff_t i = DENETLENEN_KELIME - 1; i >= -TASMA_KELIME; --i)
    {
        taban[i] = 0U;
    }
    taskYIELD(); // Denetim görev değişiminde yapılır.
}

} // namespace
#endif

Bozulma HataNoktasi::bozulmaAl() noexcept
{
#if defined(KUPUYDU_HATA_ENJEKSIYONU)
    const Bozulma istek = m_bozulma.exchange(Bozulma::YOK);
    if (istek != Bozulma::YOK)
    {
        static_cast<void>(m_log.yaz(SatirYazici()
                                        .metin("[enjektor] ")
                                        .metin(pcTaskGetName(nullptr))
                                        .metin((istek == Bozulma::GIRDI) ? " girdisi" : " durumu")
                                        .metin(" bozuldu, zaman ")
                                        .sayi(rtos::Task::simdiMs())
                                        .metin(" ms")));
    }
    return istek;
#else
    return Bozulma::YOK;
#endif
}

void HataNoktasi::yasakYaz(YasakBolge bolge) noexcept
{
    if (m_yasakYazici != nullptr)
    {
        m_yasakYazici(bolge);
    }
    // Buraya gelindiyse yazma durdurulmamıştır: deney başarısız sayılmalı, sessizce geçmemelidir.
    static_cast<void>(m_log.yaz(SatirYazici().metin("[enjektor] yasak yazma engellenmedi")));
}

void HataNoktasi::uygula() noexcept
{
#if defined(KUPUYDU_HATA_ENJEKSIYONU)
    // İstek okunurken silinir; yoksa yeniden başlatılan görev aynı hataya tekrar düşerdi.
    const Kilitlenme istek = m_istek.exchange(Kilitlenme::YOK);
    if (istek == Kilitlenme::YOK)
    {
        return;
    }
    // Zaman burada yazılır: D5'te algılama süresi komutun geldiği andan değil, hatanın başladığı andan
    // ölçülür.
    static_cast<void>(m_log.yaz(SatirYazici()
                                    .metin("[enjektor] ")
                                    .metin(kilitlenmeAdi(istek))
                                    .metin(" basladi, zaman ")
                                    .sayi(rtos::Task::simdiMs())
                                    .metin(" ms")));
    if ((istek == Kilitlenme::YAZMA_KOD) || (istek == Kilitlenme::YAZMA_KRITIK))
    {
        yasakYaz((istek == Kilitlenme::YAZMA_KOD) ? YasakBolge::KOD : YasakBolge::KRITIK_VERI);
        return;
    }
    if (istek == Kilitlenme::TASMA)
    {
        yiginiTasir();
    }
    volatile bool kilitli = true; // volatile: derleyici boş döngüyü silmesin.
    while (kilitli)
    {
        if (istek == Kilitlenme::BLOKE)
        {
            vTaskDelay(portMAX_DELAY);
        }
    }
#else
    static_cast<void>(m_log);
#endif
}

} // namespace kupuydu::enjeksiyon
