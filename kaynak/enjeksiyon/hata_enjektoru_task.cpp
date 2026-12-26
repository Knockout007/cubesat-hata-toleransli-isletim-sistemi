/**
 * @file    hata_enjektoru_task.cpp
 * @brief   HataEnjektoruTask sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/hata_enjektoru_task.hpp
 */
#include "enjeksiyon/hata_enjektoru_task.hpp"

#include "ortak/satir_yazici.hpp"

namespace kupuydu::enjeksiyon
{

void HataEnjektoruTask::calis() noexcept
{
    constexpr uint32_t BEKLEME_MS = 1000U;
    KomutOkuyucu okuyucu;
    for (;;)
    {
        uint8_t bayt = 0U;
        if (m_alici.al(bayt, BEKLEME_MS) == Sonuc::BASARILI)
        {
            uygula(okuyucu.ekle(bayt));
        }
    }
}

void HataEnjektoruTask::uygula(const KomutIstegi& istek) noexcept
{
    switch (istek.komut)
    {
    case Komut::YOK:
        break;
    case Komut::DONGU:
        m_hedefler.gorev.iste(Kilitlenme::DONGU);
        break;
    case Komut::BLOKE:
        m_hedefler.gorev.iste(Kilitlenme::BLOKE);
        break;
    case Komut::HARDFAULT:
        bildirVeBekle("hardfault basladi");
        m_hedefler.hardFaultUret();
        break;
    case Komut::DENETLEYICI:
        denetleyiciyiDurdur();
        break;
    case Komut::SAYAC_SIFIRLA:
        // Kararlı çalışma bildirimiyle aynı iş: 30 denemelik deney güvenli moda takılmadan sürebilsin.
        m_hedefler.resetKaydi.kararliCalisiyor();
        bildirVeBekle("hizli reset sayaci sifirlandi");
        break;
    case Komut::GUC_GIRDI:
        m_hedefler.gucKopyalari[istek.kopya]->bozulmaIste(Bozulma::GIRDI);
        break;
    case Komut::GUC_DURUM:
        m_hedefler.gucKopyalari[istek.kopya]->bozulmaIste(Bozulma::DURUM);
        break;
    case Komut::GUC_DONGU:
        m_hedefler.gucKopyalari[istek.kopya]->iste(Kilitlenme::DONGU);
        break;
    default:
        bildirVeBekle("bilinmeyen komut");
        break;
    }
}

void HataEnjektoruTask::denetleyiciyiDurdur() noexcept
{
    // Denetleyici sınıfına "durdur" kapısı eklenmedi; öyle bir kapı uçuş kodunda da kalırdı.
    const TaskHandle_t denetleyici = xTaskGetHandle(m_hedefler.denetleyici.ad());
    if (denetleyici == nullptr)
    {
        bildirVeBekle("denetleyici bulunamadi");
        return;
    }
    bildirVeBekle("denetleyici durdu");
    vTaskSuspend(denetleyici);
}

void HataEnjektoruTask::bildirVeBekle(const char* olay) noexcept
{
    constexpr uint32_t LOG_SURESI_MS = 50U; // Hata başlamadan satır seri porttan çıkmış olsun.
    static_cast<void>(m_log.yaz(
        SatirYazici().metin("[enjektor] ").metin(olay).metin(", zaman ").sayi(simdiMs()).metin(" ms")));
    vTaskDelay(pdMS_TO_TICKS(LOG_SURESI_MS));
}

} // namespace kupuydu::enjeksiyon
