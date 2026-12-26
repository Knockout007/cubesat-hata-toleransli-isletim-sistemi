/**
 * @file    test_watchdog_besleme.cpp
 * @brief   Donanım watchdog'unun ne zaman beslendiğini gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details Senaryo sırayla: her şey sağlıklı, denetleyici durduruldu, denetleyici sürdü, bir görev
 * kurtarılamaz biçimde kilitlendi. Beslemenin kesilmesi kartta reset demektir; reset'in kendisi ancak kartta
 * denenir.
 */
#include "rtos_test_ortak.hpp"

#include "hata_tolerans/denetleyici_task.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <atomic>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::hata_tolerans::ResetNedeni;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;

namespace
{

constexpr uint32_t PERIYOT_MS = 50U;
constexpr uint32_t ZAMAN_ASIMI_MS = 200U;
constexpr uint32_t GOZLEM_MS = 500U;
constexpr uint32_t KARARLI_SURE_MS = 300U; // Gözlem süresinden kısa.
constexpr uint32_t KURTARMA_MS = 2000U;    // Üç deneme ve sonrası: 4 x (200 + 100) ms'den uzun.

class HastaTask final : public Task
{
  public:
    template <std::size_t KELIME>
    HastaTask(UBaseType_t oncelik, TaskYigini<KELIME>& yigin) noexcept : Task("Hasta", oncelik, yigin)
    {
    }

    std::atomic<bool> kilitlen{false};

  private:
    void calis() noexcept override
    {
        TickType_t sonUyanma = xTaskGetTickCount();
        for (;;)
        {
            while (kilitlen)
            {
            }
            kalpAtisi();
            periyotBekle(sonUyanma, PERIYOT_MS);
        }
    }
};

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_hastaYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);
HastaTask s_hasta(3U, s_hastaYigini);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);

// Gözlem süresince kaç besleme yapıldığını sayar.
uint32_t beslemeyiGozle()
{
    const uint32_t once = s_watchdog.beslemeSayisi;
    vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
    return s_watchdog.beslemeSayisi - once;
}

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        bekle(beslemeyiGozle() > 0U, "Gorevler saglikliyken watchdog besleniyor");
        bekle(s_resetKaydi.acilisiKaydet(ResetNedeni::DONANIM_WATCHDOG).hizliResetSayisi == 1U,
              "Kararli calisinca hizli reset sayaci sifirlandi");

        const TaskHandle_t denetleyici = xTaskGetHandle(s_denetleyici.ad());
        vTaskSuspend(denetleyici);
        bekle(beslemeyiGozle() == 0U, "Denetleyici durunca besleme kesildi");

        vTaskResume(denetleyici);
        bekle(beslemeyiGozle() > 0U, "Denetleyici surunce besleme geri geldi");

        s_hasta.kilitlen = true;
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        bekle(beslemeyiGozle() == 0U, "Kurtarma haklari bitince besleme kesildi");

        // Kilitli görev log görevini aç bırakır; log'un yazılabilmesi için serbest bırakılır.
        s_hasta.kilitlen = false;
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(rtos_test::gecisSayisi(log, "gorevi yeniden baslatildi") == 3U, "Uc kurtarma denendi");
        bekle(rtos_test::gecisSayisi(log, "gorev kurtarilamadi") == 1U, "Son durum log'a bir kez yazildi");
        rtos_test::programiBitir();
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    static_cast<void>(s_resetKaydi.acilisiKaydet(ResetNedeni::DONANIM_WATCHDOG));
    s_log.kuyruguKur();
    bekle(s_denetleyici.izle(s_hasta, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Hasta gorev izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_hasta.baslat() == Sonuc::BASARILI, "Hasta basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
