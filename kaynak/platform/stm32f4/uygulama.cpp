/**
 * @file    uygulama.cpp
 * @brief   Nesneleri ve görevleri kurup FreeRTOS'u başlatan dosya.
 *
 * @details Tüm görevlerin öncelikleri, yığın boyları ve zaman aşımları burada, tek yerde görünür.
 *
 * @gereksinim G-01, G-07
 * @bagimlilik platform/stm32f4, hata_tolerans/denetleyici_task.hpp, rtos/log_task.hpp, FreeRTOS
 */
#include "platform/stm32f4/uygulama.h"

#include "hata_tolerans/denetleyici_task.hpp"
#include "ortak/dogrula.hpp"
#include "ortak/satir_yazici.hpp"
#include "platform/stm32f4/deneme_tasklari.hpp"
#include "platform/stm32f4/iwdg_driver.hpp"
#include "platform/stm32f4/uart_driver.hpp"
#include "rtos/log_task.hpp"

#include "main.h"

#include <FreeRTOS.h>
#include <task.h>

#include <cstdint>

// main.c'de CubeMX'in oluşturduğu donanım nesneleri.
extern "C" UART_HandleTypeDef huart2;
extern "C" TIM_HandleTypeDef htim5;

namespace
{

using kupuydu::DogrulamaKaydi;
using kupuydu::SatirYazici;
using kupuydu::Sonuc;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::TaskYigini;
using kupuydu::stm32f4::DurumTask;
using kupuydu::stm32f4::IwdgDriver;
using kupuydu::stm32f4::LedTask;
using kupuydu::stm32f4::UartDriver;

// Sayı büyüdükçe öncelik artar; 0 boşta görevinindir.
constexpr UBaseType_t LOG_ONCELIGI = 1U;
constexpr UBaseType_t DURUM_ONCELIGI = 2U;
constexpr UBaseType_t LED_ONCELIGI = 3U;
constexpr UBaseType_t DENETLEYICI_ONCELIGI = configMAX_PRIORITIES - 1U;

// Üç periyot: tek bir gecikme yanlış alarm vermesin. LED'in önceliği yüksek olduğu için süresi daha kısadır
// (K-022).
constexpr uint32_t LED_ZAMAN_ASIMI_MS = 3U * LedTask::PERIYOT_MS;
constexpr uint32_t DURUM_ZAMAN_ASIMI_MS = 3U * DurumTask::PERIYOT_MS;
static_assert(LED_ZAMAN_ASIMI_MS < DURUM_ZAMAN_ASIMI_MS);

constexpr uint32_t YIGIN_KELIME = 256U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_durumYigini;
TaskYigini<YIGIN_KELIME> s_ledYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;

UartDriver s_uart(huart2);
IwdgDriver s_iwdg;
LogTask s_log(s_uart, LOG_ONCELIGI, s_logYigini);
DurumTask s_durum(DURUM_ONCELIGI, s_durumYigini, s_log);
LedTask s_led(LED_ONCELIGI, s_ledYigini, s_log);
DenetleyiciTask s_denetleyici(DENETLEYICI_ONCELIGI, s_denetleyiciYigini, s_iwdg, s_log);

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

    s_log.kuyruguKur();
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_durum, DURUM_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_led, LED_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);

    KUPUYDU_DOGRULA(s_log.baslat() == Sonuc::BASARILI);
    KUPUYDU_DOGRULA(s_durum.baslat() == Sonuc::BASARILI);
    KUPUYDU_DOGRULA(s_led.baslat() == Sonuc::BASARILI);
    KUPUYDU_DOGRULA(s_denetleyici.baslat() == Sonuc::BASARILI);

    vTaskStartScheduler();

    KUPUYDU_DOGRULA(false); // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}

// Standart kütüphanenin abort()'unun yerini alır. O, yalnızca çağıran görevi döngüye sokar; denetleyici
// çalışmayı ve IWDG'yi beslemeyi sürdürürdü. Kesmeler kapanınca her şey durur ve IWDG kartı resetler.
extern "C" [[noreturn]] void abort(void)
{
    __disable_irq();
    for (;;)
    {
    }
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
