/**
 * @file    denetleyici_task.cpp
 * @brief   DenetleyiciTask sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/denetleyici_task.hpp
 */
#include "hata_tolerans/denetleyici_task.hpp"

#include "hata_tolerans/koruma.hpp"
#include "ortak/satir_yazici.hpp"

namespace kupuydu::hata_tolerans
{

Sonuc DenetleyiciTask::izle(Task& task, uint32_t zamanAsimiMs) noexcept
{
    uint32_t taskNo = 0U;
    const Sonuc sonuc = m_denetleyici.kaydet(zamanAsimiMs, simdiMs(), taskNo);
    if (sonuc == Sonuc::BASARILI)
    {
        m_tasklar[taskNo] = &task;
        task.denetimeBagla(m_denetleyici, taskNo);
    }
    return sonuc;
}

// Dönüş: görevin numarası; görev izlenmiyorsa veya yazılım watchdog'u kapalıysa MAKS_TASK.
uint32_t DenetleyiciTask::kurtarilabilirTask(TaskHandle_t task) const noexcept
{
    for (uint32_t taskNo = 0U; koruma::YAZILIM_WATCHDOG && (taskNo < m_tasklar.size()); ++taskNo)
    {
        if ((m_tasklar[taskNo] != nullptr) && m_tasklar[taskNo]->buMu(task))
        {
            return taskNo;
        }
    }
    return TaskDenetleyici::MAKS_TASK;
}

bool DenetleyiciTask::yiginTasti(TaskHandle_t task) noexcept
{
    const uint32_t taskNo = kurtarilabilirTask(task);
    if ((taskNo >= m_tasklar.size()) || !m_tasklar[taskNo]->tasmaKorumadaKaldiMi())
    {
        return false;
    }
    m_denetleyici.kurtarmaIste(taskNo, KurtarmaNedeni::YIGIN_TASMASI);
    uyandir();
    return true;
}

bool DenetleyiciTask::bellekIhlaliOldu(TaskHandle_t task, const BellekIhlali& ihlal) noexcept
{
    const uint32_t taskNo = kurtarilabilirTask(task);
    if (taskNo >= m_tasklar.size())
    {
        return false;
    }
    m_sonIhlal = ihlal;
    m_denetleyici.kurtarmaIste(taskNo, KurtarmaNedeni::BELLEK_IHLALI);
    uyandir();
    return true;
}

void DenetleyiciTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    TaskDenetleyici::Olaylar olaylar;
    bool resetBildirildi = false;
    m_sonSorunMs = simdiMs();
    m_kararli = false;
    for (;;)
    {
        periyotVeyaUyanmaBekle(sonUyanma, PERIYOT_MS);
        const Sonuc sonuc = m_denetleyici.kontrol(simdiMs(), olaylar);
        olaylariYaz(olaylar);
        kararliligiIzle(sonuc);
        // Bir kez yazılır; yoksa reset gelene kadar her denetimde aynı satır log'u doldururdu.
        if ((sonuc == Sonuc::DUZELTILEMEDI) && !resetBildirildi)
        {
            static_cast<void>(m_log.yaz(
                SatirYazici().metin("[denetim] gorev kurtarilamadi, donanim watchdog'u beslenmiyor")));
            resetBildirildi = true;
        }
    }
}

void DenetleyiciTask::kararliligiIzle(Sonuc sonuc) noexcept
{
    if (sonuc != Sonuc::BASARILI)
    {
        m_sonSorunMs = simdiMs();
        return;
    }
    if (!m_kararli && ((simdiMs() - m_sonSorunMs) >= m_kararliSureMs))
    {
        m_kararli = true;
        m_resetKaydi.kararliCalisiyor();
        static_cast<void>(
            m_log.yaz(SatirYazici().metin("[denetim] sistem kararli, hizli reset sayaci sifirlandi")));
    }
}

Sonuc DenetleyiciTask::yenidenBaslat(uint32_t taskNo) noexcept
{
    if ((taskNo >= m_tasklar.size()) || (m_tasklar[taskNo] == nullptr))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    return m_tasklar[taskNo]->yenidenBaslat();
}

void DenetleyiciTask::nedeniYaz(const KurtarmaOlayi& olay) noexcept
{
    SatirYazici satir;
    satir.metin("[denetim] ").metin(m_tasklar[olay.taskNo]->ad());
    switch (olay.neden)
    {
    case KurtarmaNedeni::YIGIN_TASMASI:
        satir.metin(" yiginini tasirdi");
        break;
    case KurtarmaNedeni::BELLEK_IHLALI:
        satir.metin(" korunan bellege eristi, adres ").onaltilik(m_sonIhlal.adres);
        satir.metin(", komut ").onaltilik(m_sonIhlal.komut);
        break;
    default:
        return; // Susan görevin süresi zaten kurtarma satırında yazar.
    }
    static_cast<void>(m_log.yaz(satir));
}

void DenetleyiciTask::olaylariYaz(const TaskDenetleyici::Olaylar& olaylar) noexcept
{
    for (uint32_t sira = 0U; sira < olaylar.boyut(); ++sira)
    {
        KurtarmaOlayi olay{};
        if ((olaylar.oku(sira, olay) != Sonuc::BASARILI) || (olay.taskNo >= m_tasklar.size()))
        {
            continue;
        }
        nedeniYaz(olay);
        static_cast<void>(m_log.yaz(SatirYazici()
                                        .metin("[denetim] ")
                                        .metin(m_tasklar[olay.taskNo]->ad())
                                        .metin((olay.sonuc == Sonuc::BASARILI) ? " gorevi yeniden baslatildi"
                                                                               : " gorevi baslatilamadi")
                                        .metin(", sessizlik ")
                                        .sayi(olay.sessizlikMs)
                                        .metin(" ms, deneme ")
                                        .sayi(olay.deneme)
                                        .metin(", zaman ")
                                        .sayi(simdiMs())
                                        .metin(" ms")));
    }
}

} // namespace kupuydu::hata_tolerans
