/**
 * @file    deneme_tasklari.cpp
 * @brief   LedTask, DurumTask ve TelemetriLogTask sınıflarının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/deneme_tasklari.hpp
 */
#include "platform/stm32f4/deneme_tasklari.hpp"

#include "ortak/satir_yazici.hpp"

namespace kupuydu::stm32f4
{

namespace
{

// İşlemcinin boşta geçirmediği sürenin binde karşılığı.
uint32_t yukBinde(uint32_t gecenUs, uint32_t bostaUs) noexcept
{
    if (bostaUs >= gecenUs)
    {
        return 0U;
    }
    return static_cast<uint32_t>((static_cast<uint64_t>(gecenUs - bostaUs) * 1000U) / gecenUs);
}

} // namespace

void LedTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t tur = 0U;
    // Kurtarmanın bittiği an: D5 hizmete dönüş süresini bu satırdan ölçer.
    static_cast<void>(m_log.yaz(SatirYazici().metin("[led] basladi, zaman ").sayi(simdiMs()).metin(" ms")));
    for (;;)
    {
        ++tur;
        m_led.yaz((tur % 2U) == 1U);
        static_cast<void>(m_log.yaz(SatirYazici().metin("[led] tur ").sayi(tur)));
        kalpAtisi();
        m_hataNoktasi.uygula();
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

void DurumTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t oncekiZaman = portGET_RUN_TIME_COUNTER_VALUE();
    uint32_t oncekiBosta = ulTaskGetIdleRunTimeCounter();
    for (;;)
    {
        periyotBekle(sonUyanma, PERIYOT_MS);

        // Sayaçların farkı alınır: 32 bitlik mikrosaniye sayacı 71 dakikada bir başa döner, fark yine doğru
        // çıkar.
        const uint32_t zaman = portGET_RUN_TIME_COUNTER_VALUE();
        const uint32_t bosta = ulTaskGetIdleRunTimeCounter();
        const uint32_t yuk = yukBinde(zaman - oncekiZaman, bosta - oncekiBosta);
        oncekiZaman = zaman;
        oncekiBosta = bosta;

        static_cast<void>(m_log.yaz(SatirYazici()
                                        .metin("[durum] sure ")
                                        .sayi(simdiMs() / 1000U)
                                        .metin(" s, islemci yuku binde ")
                                        .sayi(yuk)
                                        .metin(", atilan log ")
                                        .sayi(m_log.atilanSayisi())));
        kalpAtisi();
    }
}

void TelemetriLogTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    for (;;)
    {
        gucuYaz();
        telemetri::TelemetriKaydi kayit;
        for (uint32_t i = 0U; (i < telemetri::TelemetriKuyrugu::BOY) && m_kuyruk.al(kayit, 0U); ++i)
        {
            cevreyiYaz(kayit);
        }
        kalpAtisi();
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

void TelemetriLogTask::gucuYaz() noexcept
{
    constexpr int32_t UA_BOLU_ONDA_MA = 100;

    const alt_sistemler::GucDurumu durum = m_guc.durum();
    SatirYazici satir;
    satir.metin("[guc] ")
        .metin(alt_sistemler::gucModuAdi(durum.mod))
        .metin(", batarya binde ")
        .sayi(durum.dolulukBinde);
    if (durum.olcumSonucu == Sonuc::BASARILI)
    {
        satir.metin(", ").isaretliSayi(durum.kanallar[0].gerilimMv).metin(" mV, mA");
        for (const driver::GucOlcumu& kanal : durum.kanallar)
        {
            satir.metin(" ").ondaBirlik(kanal.akimUa / UA_BOLU_ONDA_MA);
        }
    }
    else
    {
        satir.metin(", INA3221 okunamadi, sonuc ").sayi(static_cast<uint32_t>(durum.olcumSonucu));
    }
    static_cast<void>(m_log.yaz(satir));
}

void TelemetriLogTask::cevreyiYaz(const telemetri::TelemetriKaydi& kayit) noexcept
{
    SatirYazici satir;
    satir.metin("[cevre] ");
    if (kayit.sonuc == Sonuc::BASARILI)
    {
        satir.ondaBirlik(kayit.olcum.sicaklikOndaC)
            .metin(" C, ")
            .isaretliSayi(kayit.olcum.basincPa)
            .metin(" Pa");
    }
    else
    {
        satir.metin("BMP180 okunamadi, sonuc ").sayi(static_cast<uint32_t>(kayit.sonuc));
    }
    static_cast<void>(m_log.yaz(satir));
}

} // namespace kupuydu::stm32f4
