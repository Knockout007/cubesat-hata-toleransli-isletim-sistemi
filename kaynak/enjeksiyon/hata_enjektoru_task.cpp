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

namespace
{

constexpr std::array<const char*, HATA_TURU_SAYISI> TUR_ADLARI{"seu", "mbu"};
constexpr std::array<const char*, HATA_BOLGESI_SAYISI> BOLGE_ADLARI{"ecc", "tmr"};

} // namespace

void HataEnjektoruTask::calis() noexcept
{
    constexpr uint32_t BEKLEME_MS = 1000U;
    constexpr uint32_t HATA_ADIMI_MS = 20U; // En yüksek oranda hatalar ortalama 50 ms arayla düşer.
    KomutOkuyucu okuyucu;
    uint32_t sonZaman = simdiMs();
    for (;;)
    {
        uint8_t bayt = 0U;
        const bool geldi =
            m_alici.al(bayt, bitHatasiSuruyorMu() ? HATA_ADIMI_MS : BEKLEME_MS) == Sonuc::BASARILI;
        // Geçen süre komuttan önce işlenir; yeni oran geçmiş süreye uygulanmasın.
        const uint32_t zaman = simdiMs();
        bitHatalariniUret(zaman - sonZaman);
        sonZaman = zaman;
        if (geldi)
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
    case Komut::TASMA:
        m_hedefler.gorev.iste(Kilitlenme::TASMA);
        break;
    case Komut::YAZMA_KOD:
        m_hedefler.gorev.iste(Kilitlenme::YAZMA_KOD);
        break;
    case Komut::YAZMA_KRITIK:
        m_hedefler.gorev.iste(Kilitlenme::YAZMA_KRITIK);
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
    case Komut::ASIRI_AKIM:
        bildirVeBekle(m_hedefler.latchUp.baslat(istek.kopya) ? "asiri_akim basladi"
                                                             : "yuk kapali, asiri akim olusmadi");
        break;
    case Komut::BIT_HATASI:
        bitHatasiniAyarla(istek.bitHatasi);
        break;
    default:
        bildirVeBekle("bilinmeyen komut");
        break;
    }
}

void HataEnjektoruTask::bitHatasiniAyarla(const BitHatasiIstegi& istek) noexcept
{
    const auto tur = static_cast<uint32_t>(istek.tur);
    const auto bolge = static_cast<uint32_t>(istek.bolge);
    BitHatasiUreteci& uretec = m_ureticiler[tur][bolge];
    if (istek.oran > BitHatasiUreteci::EN_COK_ORAN)
    {
        bildirVeBekle("oran cok yuksek");
        return;
    }
    SatirYazici satir;
    satir.metin("[enjektor] ").metin(TUR_ADLARI[tur]).metin(" ").metin(BOLGE_ADLARI[bolge]);
    satir.metin(" oran ").sayi(istek.oran);
    if (istek.seedVar)
    {
        uretec.baslat(istek.seed, (tur * HATA_BOLGESI_SAYISI) + bolge, istek.oran);
        satir.metin(", seed ").sayi(istek.seed);
    }
    else
    {
        uretec.oranAyarla(istek.oran);
    }
    static_cast<void>(m_log.yaz(satir.metin(", zaman ").sayi(simdiMs()).metin(" ms")));
}

void HataEnjektoruTask::bitHatalariniUret(uint32_t gecenMs) noexcept
{
    for (uint32_t tur = 0U; tur < HATA_TURU_SAYISI; ++tur)
    {
        for (uint32_t bolge = 0U; bolge < HATA_BOLGESI_SAYISI; ++bolge)
        {
            BitHatasiUreteci& uretec = m_ureticiler[tur][bolge];
            uretec.ilerlet(gecenMs);
            uint32_t sira = 0U;
            while (uretec.olayAl(m_hedefler.bellekler[bolge]->bitSayisi(), sira))
            {
                bitCevir(tur, bolge, sira);
            }
        }
    }
}

void HataEnjektoruTask::bitCevir(uint32_t tur, uint32_t bolge, uint32_t sira) noexcept
{
    const uint32_t adet = tur + 1U; // SEU bir, MBU iki bit çevirir.
    const HataYeri yer = m_hedefler.bellekler[bolge]->cevir(sira, adet);
    static_cast<void>(m_log.yaz(SatirYazici()
                                    .metin("[")
                                    .metin(TUR_ADLARI[tur])
                                    .metin("] ")
                                    .metin(BOLGE_ADLARI[bolge])
                                    .metin(" no ")
                                    .sayi(m_ureticiler[tur][bolge].olaySayisi())
                                    .metin(", kelime ")
                                    .sayi(yer.kelime)
                                    .metin(", bit ")
                                    .sayi(yer.bit)
                                    .metin(", zaman ")
                                    .sayi(simdiMs())
                                    .metin(" ms")));
}

bool HataEnjektoruTask::bitHatasiSuruyorMu() const noexcept
{
    for (const auto& turdekiler : m_ureticiler)
    {
        for (const BitHatasiUreteci& uretec : turdekiler)
        {
            if (uretec.calisiyorMu())
            {
                return true;
            }
        }
    }
    return false;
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
