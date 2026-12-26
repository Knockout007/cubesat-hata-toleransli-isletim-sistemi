/**
 * @file    deneme_tasklari.cpp
 * @brief   LedTask ve DurumTask sınıflarının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/deneme_tasklari.hpp
 */
#include "platform/stm32f4/deneme_tasklari.hpp"

#include "ortak/satir_yazici.hpp"

#include "main.h"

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
        HAL_GPIO_TogglePin(LED_YESIL_GPIO_Port, LED_YESIL_Pin);
        ++tur;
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

} // namespace kupuydu::stm32f4
