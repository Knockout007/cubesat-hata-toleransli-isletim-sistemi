/**
 * @file    test_bellek_tarama.cpp
 * @brief   ECC'li belleğin gerçek FreeRTOS üzerinde taranması (PC).
 *
 * @details Bir görev belleğe durmadan yazarken hakem bit hataları üretir. Tarama iki tam tur sürünce bellek
 *          bütünüyle doğru olmalıdır.
 */
#include "rtos_test_ortak.hpp"

#include "hata_tolerans/bellek_tarama_task.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "rtos/kritik_bolge.hpp"

#include <array>
#include <atomic>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::BellekTaramaTask;
using kupuydu::hata_tolerans::BellekTarayici;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::EccBellek;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::masaustu::kodBitiniCevir;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

constexpr uint32_t KELIME_SAYISI = 1024U;
constexpr uint32_t YAZILAN_YER = 1000U; // Yazan görev bu kelimeyi sürekli değiştirir.
constexpr uint32_t ZAMAN_ASIMI_MS = 500U;
constexpr uint32_t KARARLI_SURE_MS = 60'000U;

uint32_t dogruDeger(uint32_t sira) noexcept
{
    return 0xC0DE0000U + (sira * 257U);
}

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_taramaYigini;
TaskYigini<YIGIN_KELIME> s_yazanYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);
KritikBolge s_kritikBolge;
std::array<KodKelimesi, KELIME_SAYISI> s_bolge{};
EccBellek s_bellek(s_bolge.data(), KELIME_SAYISI, s_kritikBolge);
BellekTarayici s_tarayici(s_bolge.data(), KELIME_SAYISI, s_kritikBolge);
BellekTaramaTask s_tarama(1U, s_taramaYigini, s_tarayici, s_bellek, &dogruDeger, s_log);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);

class YazanTask final : public Task
{
  public:
    YazanTask() noexcept : Task("Yazan", 2U, s_yazanYigini) {}

    std::atomic<uint32_t> yanlisOkuma{0U};

  private:
    void calis() noexcept override
    {
        for (uint32_t deger = 0U;; ++deger)
        {
            uint32_t okunan = 0U;
            const bool dogru = (s_bellek.yaz(YAZILAN_YER, deger) == Sonuc::BASARILI) &&
                               (s_bellek.oku(YAZILAN_YER, okunan) == Sonuc::BASARILI) && (okunan == deger);
            yanlisOkuma += dogru ? 0U : 1U;
            vTaskDelay(1U);
        }
    }
};

YazanTask s_yazan;

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        bekle(yanlisKelime() == 0U, "Bellek acilista dogru degerle dolu");
        const uint32_t baslangic = xTaskGetTickCount();
        hatalariUret();
        turBekle(2U);
        const uint32_t sure = xTaskGetTickCount() - baslangic;
        bekle((sure > 10'000U) && (sure <= 21'000U), "Bir tam tarama yaklasik on saniye");
        bekle(s_tarayici.duzeltilenSayisi() == 4U, "Tek bit hatalari duzeltildi");
        bekle(s_tarama.kayipSayisi() == 2U, "Cift bit hatalari kayip sayildi");
        bekle(yanlisKelime() == 0U, "Kayip kelimeler kaynaktan yeniden yazildi");
        bekle(s_yazan.yanlisOkuma == 0U, "Tarama, yazan gorevin verisini bozmadi");
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "[tarama] duzeltilen 4, kayip 2") == 1U, "Toplamlar log'a yazildi");
        bekle(gecisSayisi(log, "yeniden baslatildi") == 0U, "Gorevin kalp atisi surdu");
        rtos_test::programiBitir();
    }

    static uint32_t yanlisKelime()
    {
        uint32_t sayi = 0U;
        for (uint32_t sira = 0U; sira < KELIME_SAYISI; ++sira)
        {
            sayi += ((sira != YAZILAN_YER) && (s_bolge[sira].veri != dogruDeger(sira))) ? 1U : 0U;
        }
        return sayi;
    }

    // Aynı adıma düşen iki kayıp (500 ve 501) da ayrı ayrı onarılmalıdır.
    static void hatalariUret()
    {
        taskENTER_CRITICAL();
        for (const uint32_t sira : {0U, 100U, 700U, 1023U})
        {
            kodBitiniCevir(s_bolge[sira], sira % 32U);
        }
        for (const uint32_t sira : {500U, 501U})
        {
            kodBitiniCevir(s_bolge[sira], 1U);
            kodBitiniCevir(s_bolge[sira], 2U);
        }
        taskEXIT_CRITICAL();
    }

    static void turBekle(uint32_t tur)
    {
        constexpr uint32_t EN_COK_MS = 25'000U;
        const uint32_t hedef = s_tarayici.turSayisi() + tur;
        for (uint32_t gecen = 0U; (s_tarayici.turSayisi() < hedef) && (gecen < EN_COK_MS); gecen += 100U)
        {
            vTaskDelay(pdMS_TO_TICKS(100U));
        }
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    s_tarama.bellegiDoldur();
    s_log.kuyruguKur();
    bekle(s_denetleyici.izle(s_tarama, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Tarama izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_tarama.baslat() == Sonuc::BASARILI, "Tarama basladi");
    bekle(s_yazan.baslat() == Sonuc::BASARILI, "Yazan gorev basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
