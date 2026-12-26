/**
 * @file    uygulama.cpp
 * @brief   Nesneleri ve görevleri kurup FreeRTOS'u başlatan dosya.
 *
 * @details Şimdilik iki deneme görevi var: biri LED'i yakıp söndürür, diğeri işlemci yükünü log'a yazar.
 *          Adım 2.5'te Task sınıfına taşınacaklar.
 *
 * @gereksinim G-01
 * @bagimlilik platform/stm32f4/uart_driver.hpp, rtos/log_task.hpp, FreeRTOS
 */
#include "platform/stm32f4/uygulama.h"

#include "ortak/dogrula.hpp"
#include "ortak/satir_yazici.hpp"
#include "platform/stm32f4/uart_driver.hpp"
#include "rtos/log_task.hpp"

#include "main.h"

#include <FreeRTOS.h>
#include <task.h>

#include <array>
#include <cstdint>

// main.c'de CubeMX'in oluşturduğu donanım nesneleri.
extern "C" UART_HandleTypeDef huart2;
extern "C" TIM_HandleTypeDef htim5;

namespace
{

using kupuydu::DogrulamaKaydi;
using kupuydu::SatirYazici;
using kupuydu::rtos::LogTask;
using kupuydu::stm32f4::UartDriver;

constexpr uint32_t YIGIN_KELIME = 256U;
constexpr uint32_t LED_PERIYOT_MS = 500U;
constexpr uint32_t DURUM_PERIYOT_MS = 2000U;

// Sayı büyüdükçe öncelik artar; 0 boşta görevinindir.
constexpr UBaseType_t LOG_ONCELIGI = 1U;
constexpr UBaseType_t DURUM_ONCELIGI = 2U;
constexpr UBaseType_t LED_ONCELIGI = 3U;

UartDriver s_uart(huart2);
LogTask s_log(s_uart);

StaticTask_t s_ledKaydi;
StaticTask_t s_durumKaydi;
std::array<StackType_t, YIGIN_KELIME> s_ledYigini;
std::array<StackType_t, YIGIN_KELIME> s_durumYigini;

[[noreturn]] void ledTask(void*)
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t tur = 0U;
    for (;;)
    {
        HAL_GPIO_TogglePin(LED_YESIL_GPIO_Port, LED_YESIL_Pin);
        ++tur;
        static_cast<void>(s_log.yaz(SatirYazici().metin("[led] tur ").sayi(tur)));
        vTaskDelayUntil(&sonUyanma, pdMS_TO_TICKS(LED_PERIYOT_MS));
    }
}

// Sayaçların farkı alınır: 32 bitlik mikrosaniye sayacı 71 dakikada bir başa döner, fark yine doğru çıkar.
[[noreturn]] void durumTask(void*)
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t oncekiZaman = portGET_RUN_TIME_COUNTER_VALUE();
    uint32_t oncekiBosta = ulTaskGetIdleRunTimeCounter();
    for (;;)
    {
        vTaskDelayUntil(&sonUyanma, pdMS_TO_TICKS(DURUM_PERIYOT_MS));

        const uint32_t zaman = portGET_RUN_TIME_COUNTER_VALUE();
        const uint32_t bosta = ulTaskGetIdleRunTimeCounter();
        const uint32_t gecenUs = zaman - oncekiZaman;
        const uint32_t bostaUs = bosta - oncekiBosta;
        const uint32_t yukBinde =
            (bostaUs < gecenUs)
                ? static_cast<uint32_t>((static_cast<uint64_t>(gecenUs - bostaUs) * 1000U) / gecenUs)
                : 0U;
        oncekiZaman = zaman;
        oncekiBosta = bosta;

        static_cast<void>(s_log.yaz(SatirYazici()
                                        .metin("[durum] sure ")
                                        .sayi(xTaskGetTickCount() / configTICK_RATE_HZ)
                                        .metin(" s, islemci yuku binde ")
                                        .sayi(yukBinde)
                                        .metin(", atilan log ")
                                        .sayi(s_log.atilanSayisi())));
    }
}

void dogrulamaHatasiniYaz(const char* kosul, const char* dosya, uint32_t satir)
{
    SatirYazici numara;
    numara.sayi(satir);
    s_uart.acilGonder("\r\n[HATA] ");
    s_uart.acilGonder(kosul);
    s_uart.acilGonder(" @ ");
    s_uart.acilGonder(dosya);
    s_uart.acilGonder(":");
    // SatirYazici sonlandırıcı koymaz; boş yerleri sıfır olduğu için kısa bir sayı güvenle metin sayılır.
    s_uart.acilGonder(numara.veri());
    s_uart.acilGonder("\r\n");
}

} // namespace

extern "C" void uygulamayiBaslat(void)
{
    DogrulamaKaydi::bildiriciAyarla(&dogrulamaHatasiniYaz);
    KUPUYDU_DOGRULA(HAL_TIM_Base_Start(&htim5) == HAL_OK);

    // FreeRTOS'un ilk çağrısından önce yazılır: o çağrıdan görevler başlayana kadar kesmeler kapalı kalır ve
    // HAL'in zaman aşımı saati işlemez.
    static constexpr char MERHABA[] = "\r\nmerhaba, kup uydu yazilimi basliyor\r\n";
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(MERHABA), sizeof(MERHABA) - 1U));

    s_log.baslat(LOG_ONCELIGI);
    KUPUYDU_DOGRULA(xTaskCreateStatic(&ledTask, "Led", YIGIN_KELIME, nullptr, LED_ONCELIGI,
                                      s_ledYigini.data(), &s_ledKaydi) != nullptr);
    KUPUYDU_DOGRULA(xTaskCreateStatic(&durumTask, "Durum", YIGIN_KELIME, nullptr, DURUM_ONCELIGI,
                                      s_durumYigini.data(), &s_durumKaydi) != nullptr);

    vTaskStartScheduler();

    KUPUYDU_DOGRULA(false); // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}

// FreeRTOS'un kendi denetimleri (configASSERT) aynı hata kaydına düşer.
extern "C" void freertosDogrulamaHatasi(const char* dosya, uint32_t satir)
{
    DogrulamaKaydi::bildir("configASSERT", dosya, satir);
    DogrulamaKaydi::durdur();
}

extern "C" void vApplicationStackOverflowHook(TaskHandle_t, char* taskAdi)
{
    // Taşan yığın komşu belleği bozmuş olabilir; devam etmek güvenli değil.
    DogrulamaKaydi::bildir("yigin tasmasi", taskAdi, 0U);
    DogrulamaKaydi::durdur();
}

extern "C" uint32_t calismaSuresiUs(void)
{
    return htim5.Instance->CNT;
}
