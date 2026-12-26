/**
 * @file    hata_noktasi.cpp
 * @brief   HataNoktasi sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/hata_noktasi.hpp
 */
#include "enjeksiyon/hata_noktasi.hpp"

#include "ortak/satir_yazici.hpp"
#include "rtos/task.hpp"

namespace kupuydu::enjeksiyon
{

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
                                    .metin((istek == Kilitlenme::DONGU) ? "dongu" : "bloke")
                                    .metin(" basladi, zaman ")
                                    .sayi(rtos::Task::simdiMs())
                                    .metin(" ms")));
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
