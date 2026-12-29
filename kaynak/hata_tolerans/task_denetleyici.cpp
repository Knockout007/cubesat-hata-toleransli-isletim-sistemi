/**
 * @file    task_denetleyici.cpp
 * @brief   TaskDenetleyici sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/task_denetleyici.hpp
 */
#include "hata_tolerans/task_denetleyici.hpp"

#include "hata_tolerans/koruma.hpp"

namespace kupuydu::hata_tolerans
{

Sonuc TaskDenetleyici::kaydet(uint32_t zamanAsimiMs, uint32_t simdiMs, uint32_t& taskNo) noexcept
{
    if ((zamanAsimiMs == 0U) || (zamanAsimiMs > MAKS_ZAMAN_ASIMI_MS))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    if (m_taskSayisi >= MAKS_TASK)
    {
        return Sonuc::DOLU;
    }

    Kayit& kayit = m_kayitlar[m_taskSayisi];
    kayit.sonAtisMs.store(simdiMs);
    kayit.zamanAsimiMs = zamanAsimiMs;
    kayit.sonBaslatmaMs = simdiMs;
    taskNo = m_taskSayisi;
    ++m_taskSayisi;
    return Sonuc::BASARILI;
}

void TaskDenetleyici::kalpAtisi(uint32_t taskNo, uint32_t simdiMs) noexcept
{
    if (taskNo < MAKS_TASK)
    {
        m_kayitlar[taskNo].sonAtisMs.store(simdiMs);
    }
}

void TaskDenetleyici::kurtarmaIste(uint32_t taskNo, KurtarmaNedeni neden) noexcept
{
    if (taskNo < MAKS_TASK)
    {
        m_kayitlar[taskNo].istek.store(neden);
    }
}

Sonuc TaskDenetleyici::kontrol(uint32_t simdiMs, Olaylar& olaylar) noexcept
{
    olaylar.temizle();
    // Sayı RAM'de bozulup büyürse dizinin dışına çıkılmasın.
    const uint32_t taskSayisi = (m_taskSayisi < MAKS_TASK) ? m_taskSayisi : MAKS_TASK;

    Sonuc enKotu = Sonuc::BASARILI;
    for (uint32_t taskNo = 0U; taskNo < taskSayisi; ++taskNo)
    {
        const Sonuc sonuc = taskKontrol(taskNo, simdiMs, olaylar);
        if ((sonuc == Sonuc::DUZELTILEMEDI) || (enKotu == Sonuc::BASARILI))
        {
            enKotu = sonuc;
        }
    }

    // DUZELTILDI'de beslenmez: yeniden başlatılan görevin sağlıklı olduğu henüz görülmedi. Görev yeni bir
    // zaman aşımı süresi kazandığı için besleme bir sonraki denetimde kendiliğinden sürer.
    if (enKotu == Sonuc::BASARILI)
    {
        m_watchdog.besle();
    }
    return enKotu;
}

Sonuc TaskDenetleyici::taskKontrol(uint32_t taskNo, uint32_t simdiMs, Olaylar& olaylar) noexcept
{
    Kayit& kayit = m_kayitlar[taskNo];
    const uint32_t sessizlikMs = sessizlik(kayit, simdiMs);
    const KurtarmaNedeni istek = kayit.istek.load();
    if ((istek == KurtarmaNedeni::SESSIZLIK) && (sessizlikMs <= kayit.zamanAsimiMs))
    {
        if ((simdiMs - kayit.sonBaslatmaMs) > (kayit.zamanAsimiMs * IYILESME_KATI))
        {
            kayit.deneme.yaz(0U);
        }
        return Sonuc::BASARILI;
    }

    const uint32_t oncekiDeneme = denemeOku(kayit);
    if (!koruma::YAZILIM_WATCHDOG || (oncekiDeneme >= MAKS_DENEME))
    {
        return Sonuc::DUZELTILEMEDI;
    }

    const Sonuc baslatma = m_baslatici.yenidenBaslat(taskNo);
    kayit.deneme.yaz(oncekiDeneme + 1U);
    // Buffer her görev için bir olay alır ve denetimin başında boşaltılır; dolması mümkün değildir.
    static_cast<void>(olaylar.ekle({taskNo, sessizlikMs, oncekiDeneme + 1U, baslatma, istek}));
    if (baslatma != Sonuc::BASARILI)
    {
        return Sonuc::DUZELTILEMEDI;
    }
    kayit.istek.store(KurtarmaNedeni::SESSIZLIK);
    kayit.sonAtisMs.store(simdiMs);
    kayit.sonBaslatmaMs = simdiMs;
    return Sonuc::DUZELTILDI;
}

uint32_t TaskDenetleyici::sessizlik(const Kayit& kayit, uint32_t simdiMs) noexcept
{
    const uint32_t sonAtisMs = kayit.sonAtisMs.load();
    // Atış, denetleyici saati okuduktan sonra gelmiş olabilir. Çıkarma o zaman sıfırın altına inip dev bir
    // sayıya döner ve sağlıklı görev boşuna yeniden başlatılırdı. Pay zaman aşımıyla sınırlı: bit hatası
    // atışı uzak geleceğe taşırsa görev susmuş sayılır.
    if ((sonAtisMs - simdiMs) <= kayit.zamanAsimiMs)
    {
        return 0U;
    }
    return simdiMs - sonAtisMs;
}

uint32_t TaskDenetleyici::denemeOku(Kayit& kayit) noexcept
{
    uint32_t deneme = 0U;
    // Sayaç kurtarılamıyorsa hak bitmiş sayılır: kaç kez denendiği bilinmiyorsa tüm kartı resetlemek
    // güvenlidir.
    return kullanilabilirMi(kayit.deneme.oku(deneme)) ? deneme : MAKS_DENEME;
}

} // namespace kupuydu::hata_tolerans
