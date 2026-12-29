/**
 * @file    test_yigin_tasmasi.cpp
 * @brief   Yığınını taşıran görevin fark edilip kurtarıldığını gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details Windows uyarlamasında görevin kodu Windows'un verdiği yığında çalışır, TaskYigini'nde yalnızca
 *          FreeRTOS'un kaydı durur. Taşma bu yüzden doğrudan TaskYigini'ne yazılarak üretilir; FreeRTOS'un
 *          denetimi, kanca ve kurtarma gerçektir. Kodun kendisinin yığını taşırması kartta denenir.
 */
#include "rtos_test_ortak.hpp"

#include "enjeksiyon/hata_noktasi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"
#include "rtos/yigin_izleyici.hpp"

#include <atomic>

using kupuydu::Sonuc;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::enjeksiyon::Kilitlenme;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using kupuydu::rtos::YiginDurumu;
using kupuydu::rtos::YiginIzleyici;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

constexpr uint32_t PERIYOT_MS = 20U;
constexpr uint32_t ZAMAN_ASIMI_MS = 5000U; // Bu testte hiç dolmaz: kurtaran, kalp atışının kesilmesi olamaz.
constexpr uint32_t GOZLEM_MS = 500U;
constexpr uint32_t KARARLI_SURE_MS = 60'000U;
constexpr uint32_t YIGIN_KELIME = 512U;

class HedefTask final : public Task
{
  public:
    template <std::size_t KELIME>
    HedefTask(const char* ad, TaskYigini<KELIME>& yigin, HataNoktasi& nokta) noexcept
        : Task(ad, 3U, yigin), m_nokta(nokta)
    {
    }

    std::atomic<uint32_t> baslatma{0U};
    std::atomic<uint32_t> tur{0U};

  private:
    void calis() noexcept override
    {
        baslatma.fetch_add(1U);
        TickType_t sonUyanma = xTaskGetTickCount();
        for (;;)
        {
            tur.fetch_add(1U);
            kalpAtisi();
            m_nokta.uygula();
            periyotBekle(sonUyanma, PERIYOT_MS);
        }
    }

    HataNoktasi& m_nokta;
};

TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_hedefYigini;
TaskYigini<YIGIN_KELIME> s_izlenmeyenYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);
HataNoktasi s_nokta(s_log);
HataNoktasi s_izlenmeyenNokta(s_log);
HedefTask s_hedef("Hedef", s_hedefYigini, s_nokta);
HedefTask s_izlenmeyen("Izlenmeyen", s_izlenmeyenYigini, s_izlenmeyenNokta);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);
YiginIzleyici s_yiginlar;

std::atomic<uint32_t> s_kurtarilan{0U};
std::atomic<uint32_t> s_resetIstegi{0U}; // Kartta bu durumda program durur ve IWDG resetler.

void tasmayiIsle(TaskHandle_t task) noexcept
{
    (s_denetleyici.yiginTasti(task) ? s_kurtarilan : s_resetIstegi).fetch_add(1U);
}

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        yiginlariOlc();
        kucukTasmayiDene();
        resetGerektirenleriDene();
        rtos_test::programiBitir();
    }

    static void yiginlariOlc()
    {
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        constexpr uint32_t TOPLAM = YIGIN_KELIME * sizeof(StackType_t);
        YiginDurumu ilk;
        YiginDurumu ikinci;
        YiginDurumu basaDonen;
        bekle((s_yiginlar.siradaki(ilk) == Sonuc::BASARILI) &&
                  (s_yiginlar.siradaki(ikinci) == Sonuc::BASARILI) &&
                  (s_yiginlar.siradaki(basaDonen) == Sonuc::BASARILI),
              "Yiginlar olculdu");
        bekle((std::string(ilk.ad) == "Hedef") && (std::string(ikinci.ad) == "Denetleyici") &&
                  (std::string(basaDonen.ad) == "Hedef"),
              "Gorevler sirayla bildiriliyor");
        bekle((ilk.toplamBayt == TOPLAM) && (ilk.kalanBayt > 0U) && (ilk.kalanBayt < TOPLAM),
              "Kalan yigin sifir ile toplam arasinda");

        const StackType_t eski = s_hedefYigini.kelimeler[YIGIN_KELIME / 4U];
        s_hedefYigini.kelimeler[YIGIN_KELIME / 4U] = 0U;
        bekle(s_hedef.yiginDurumu().kalanBayt == TOPLAM / 4U, "Kullanilan yigin kalan yeri azaltiyor");
        s_hedefYigini.kelimeler[YIGIN_KELIME / 4U] = eski;
    }

    static void kucukTasmayiDene()
    {
        bekle((s_kurtarilan == 0U) && (s_resetIstegi == 0U), "Saglikli gorevlerde yanlis alarm yok");
        const uint32_t besleme = s_watchdog.beslemeSayisi;
        s_nokta.iste(Kilitlenme::TASMA);
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle(s_kurtarilan == 1U, "Tasan gorev bir daha calismadan durduruldu");
        bekle((s_hedef.baslatma == 2U) && (s_resetIstegi == 0U), "Yalnizca tasan gorev yeniden baslatildi");
        bekle(s_hedef.tasmaKorumadaKaldiMi() && (s_hedef.yiginDurumu().kalanBayt > 0U),
              "Yeniden baslatilan gorevin yigini ve korumasi temiz");
        const uint32_t tur = s_hedef.tur;
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle(s_hedef.tur > tur, "Gorev kurtarmadan sonra calismayi surduruyor");
        bekle(s_watchdog.beslemeSayisi > besleme, "Watchdog beslenmeye devam ediyor");
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "[enjektor] tasma basladi") == 1U, "Tasma log'a yazildi");
        bekle(gecisSayisi(log, "[denetim] Hedef yiginini tasirdi") == 1U, "Kurtarmanin nedeni log'a yazildi");
        bekle(gecisSayisi(log, "Hedef gorevi yeniden baslatildi") == 1U, "Kurtarma log'a yazildi");
    }

    // Buradan sonra kartta reset gelirdi; PC'de yalnızca kararın doğru olduğu görülür.
    static void resetGerektirenleriDene()
    {
        s_izlenmeyenNokta.iste(Kilitlenme::TASMA);
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle((s_resetIstegi > 0U) && (s_izlenmeyen.baslatma == 1U),
              "Izlenmeyen gorev tasarsa reset isteniyor");
        vTaskSuspend(xTaskGetHandle("Izlenmeyen"));

        const uint32_t once = s_resetIstegi;
        const uint32_t kurtarilan = s_kurtarilan;
        s_hedefYigini.koruma.front() = 0U; // Taşma komşu belleğe geçmiş gibi.
        s_nokta.iste(Kilitlenme::TASMA);
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle((s_resetIstegi > once) && (s_kurtarilan == kurtarilan) && (s_hedef.baslatma == 2U),
              "Korumayi asan tasmada gorev degil kart resetleniyor");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    rtos_test::s_tasmaIsleyici = &tasmayiIsle;
    s_log.kuyruguKur();
    bekle((s_yiginlar.ekle(s_hedef) == Sonuc::BASARILI) &&
              (s_yiginlar.ekle(s_denetleyici) == Sonuc::BASARILI),
          "Yiginlar izleniyor");
    bekle(s_denetleyici.izle(s_hedef, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Hedef gorev izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_hedef.baslat() == Sonuc::BASARILI, "Hedef basladi");
    bekle(s_izlenmeyen.baslat() == Sonuc::BASARILI, "Izlenmeyen gorev basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
