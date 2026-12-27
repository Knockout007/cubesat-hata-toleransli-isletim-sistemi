/**
 * @file    bellek_tarama_task.cpp
 * @brief   BellekTaramaTask sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/bellek_tarama_task.hpp
 */
#include "hata_tolerans/bellek_tarama_task.hpp"

#include "hata_tolerans/koruma.hpp"
#include "ortak/satir_yazici.hpp"

namespace kupuydu::hata_tolerans
{

void BellekTaramaTask::bellegiDoldur() noexcept
{
    for (uint32_t sira = 0U; sira < m_bellek.kelimeSayisi(); ++sira)
    {
        static_cast<void>(m_bellek.yaz(sira, m_kaynak(sira))); // Sıra hep bölgenin içindedir.
    }
}

void BellekTaramaTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    for (;;)
    {
        if (koruma::ECC && adimAt())
        {
            // Hata başına değil adım başına bir satır: hızlandırılmış deneyde log kuyruğu dolmasın.
            static_cast<void>(m_log.yaz(SatirYazici()
                                            .metin("[tarama] duzeltilen ")
                                            .sayi(m_tarayici.duzeltilenSayisi())
                                            .metin(", kayip ")
                                            .sayi(m_kayip)
                                            .metin(", zaman ")
                                            .sayi(simdiMs())
                                            .metin(" ms")));
        }
        kalpAtisi();
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

// Dönüş: adımda hata bulunduysa true.
bool BellekTaramaTask::adimAt() noexcept
{
    constexpr uint32_t ADIM_SAYISI = TARAMA_ARALIGI_MS / PERIYOT_MS;
    const uint32_t adet = (m_bellek.kelimeSayisi() + ADIM_SAYISI - 1U) / ADIM_SAYISI;
    bool hataVar = false;
    for (uint32_t i = 0U; i < adet; ++i)
    {
        // Kelimeler tek tek taranır: tarayıcı yalnızca son bozuk kelimenin yerini saklar.
        const Sonuc sonuc = m_tarayici.adim(1U);
        hataVar = hataVar || (sonuc != Sonuc::BASARILI);
        if (sonuc == Sonuc::DUZELTILEMEDI)
        {
            kaybiYenidenYaz();
        }
    }
    return hataVar;
}

void BellekTaramaTask::kaybiYenidenYaz() noexcept
{
    uint32_t sira = 0U;
    if ((m_tarayici.sonBozukKelime(sira) == Sonuc::BASARILI) &&
        (m_bellek.yaz(sira, m_kaynak(sira)) == Sonuc::BASARILI))
    {
        ++m_kayip;
    }
}

} // namespace kupuydu::hata_tolerans
