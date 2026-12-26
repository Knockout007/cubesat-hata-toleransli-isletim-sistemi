/**
 * @file    test_hata_enjektoru.cpp
 * @brief   Komutla verilen hataların oluştuğunu ve kurtarıldığını gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details HardFault PC'de üretilemez; yalnızca üreticinin çağrıldığı denetlenir, kendisi kartta denenir.
 */
#include "rtos_test_ortak.hpp"

#include "driver/i_bayt_alici.hpp"
#include "enjeksiyon/hata_enjektoru_task.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"

#include <stream_buffer.h>

#include <atomic>
#include <cstring>

using kupuydu::Sonuc;
using kupuydu::enjeksiyon::HataEnjektoruTask;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::hata_tolerans::ResetNedeni;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

constexpr uint32_t PERIYOT_MS = 50U;
constexpr uint32_t ZAMAN_ASIMI_MS = 200U;
constexpr uint32_t KURTARMA_MS = 600U; // Zaman aşımı, denetim periyodu ve bir görev turundan uzun.
constexpr uint32_t KARARLI_SURE_MS = 60'000U;

class SahteAlici final : public kupuydu::driver::IBaytAlici
{
  public:
    void kur() { m_akis = xStreamBufferCreateStatic(sizeof(m_bellek), 1U, m_bellek, &m_kayit); }

    void komutGonder(const char* komut)
    {
        static_cast<void>(xStreamBufferSend(m_akis, komut, std::strlen(komut), portMAX_DELAY));
    }

    Sonuc al(uint8_t& cikti, uint32_t beklemeMs) noexcept override
    {
        const std::size_t adet = xStreamBufferReceive(m_akis, &cikti, 1U, pdMS_TO_TICKS(beklemeMs));
        return (adet == 1U) ? Sonuc::BASARILI : Sonuc::ZAMAN_ASIMI;
    }

  private:
    uint8_t m_bellek[64] = {};
    StaticStreamBuffer_t m_kayit{};
    StreamBufferHandle_t m_akis = nullptr;
};

class HedefTask final : public Task
{
  public:
    template <std::size_t KELIME>
    HedefTask(UBaseType_t oncelik, TaskYigini<KELIME>& yigin, HataNoktasi& nokta) noexcept
        : Task("Hedef", oncelik, yigin), m_nokta(nokta)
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

std::atomic<uint32_t> s_hardFaultSayisi{0U};

void sahteHardFault() noexcept
{
    s_hardFaultSayisi.fetch_add(1U);
}

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_enjektorYigini;
TaskYigini<YIGIN_KELIME> s_hedefYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
SahteAlici s_alici;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);
HataNoktasi s_nokta(s_log);
HedefTask s_hedef(3U, s_hedefYigini, s_nokta);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);
HataEnjektoruTask
    s_enjektor(1U, s_enjektorYigini, s_alici, s_log,
               {s_nokta, s_denetleyici, s_resetKaydi, {&s_nokta, &s_nokta, &s_nokta}, &sahteHardFault});

void komutVerVeBekle(const char* komut)
{
    s_alici.komutGonder(komut);
    vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
}

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        kilitlenmeleriDene();
        digerKomutlariDene();
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "[enjektor] dongu basladi") == 1U, "Dongu log'a yazildi");
        bekle(gecisSayisi(log, "[enjektor] bloke basladi") == 1U, "Bloke log'a yazildi");
        bekle(gecisSayisi(log, "Hedef gorevi yeniden baslatildi") == 2U, "Iki kurtarma log'a yazildi");
        bekle(gecisSayisi(log, "bilinmeyen komut") == 1U, "Yanlis komut bildirildi");
        rtos_test::programiBitir();
    }

    static void kilitlenmeleriDene()
    {
        komutVerVeBekle("yanlis komut\n");
        bekle(s_hedef.baslatma == 1U, "Yanlis komut hicbir seyi bozmadi");
        komutVerVeBekle("hata dongu\n");
        bekle(s_hedef.baslatma == 2U, "Dongu komutundan sonra gorev bir kez yeniden baslatildi");
        komutVerVeBekle("hata bloke\n");
        bekle(s_hedef.baslatma == 3U, "Bloke komutundan sonra gorev bir kez yeniden baslatildi");
        const uint32_t tur = s_hedef.tur;
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        bekle(s_hedef.tur > tur, "Gorev kurtarmadan sonra calismayi surduruyor");
    }

    static void digerKomutlariDene()
    {
        komutVerVeBekle("sayac sifirla\n");
        bekle(s_resetKaydi.acilisiKaydet(ResetNedeni::DONANIM_WATCHDOG).hizliResetSayisi == 1U,
              "Hizli reset sayaci komutla sifirlandi");
        komutVerVeBekle("hata hardfault\n");
        bekle(s_hardFaultSayisi == 1U, "HardFault ureticisi bir kez cagrildi");
        komutVerVeBekle("hata denetleyici\n");
        const uint32_t besleme = s_watchdog.beslemeSayisi;
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        bekle(s_watchdog.beslemeSayisi == besleme, "Denetleyici durunca besleme kesildi");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    static_cast<void>(s_resetKaydi.acilisiKaydet(ResetNedeni::DONANIM_WATCHDOG));
    s_alici.kur();
    s_log.kuyruguKur();
    bekle(s_denetleyici.izle(s_hedef, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Hedef gorev izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_enjektor.baslat() == Sonuc::BASARILI, "Enjektor basladi");
    bekle(s_hedef.baslat() == Sonuc::BASARILI, "Hedef basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
