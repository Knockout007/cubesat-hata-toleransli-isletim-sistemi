/**
 * @file    test_hakem.cpp
 * @brief   HakemTask'ın saydıklarını log'a yazdığını gerçek FreeRTOS üzerinde dener (PC).
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "enjeksiyon/hakem_task.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/kritik_bolge.hpp"

#include <array>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::enjeksiyon::EccHakemi;
using kupuydu::enjeksiyon::HakemTask;
using kupuydu::enjeksiyon::KritikDegiskenler;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

class BosOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu&) noexcept override { return Sonuc::DONANIM_HATASI; }
};

uint32_t desen(uint32_t sira) noexcept
{
    return 7U * sira;
}

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;
TaskYigini<YIGIN_KELIME> s_testYigini;

rtos_test::SahteUart s_uart;
LogTask s_log(s_uart, 1U, s_logYigini);
kupuydu::rtos::KritikBolge s_kritikBolge;
std::array<KodKelimesi, 64U> s_bolge;
EccHakemi s_eccHakemi(s_bolge.data(), 64U, &desen, s_kritikBolge);
BosOlcer s_olcer;
std::array<kupuydu::masaustu::SahteGpio, 3U> s_pinler;
YukAnahtarlari s_yukler(s_pinler[0], s_pinler[1], s_pinler[2]);
GucYonetimi s_guc(s_olcer, s_yukler, s_kritikBolge);
KritikDegiskenler s_tmr(s_guc, s_kritikBolge);
HakemTask s_hakem(1U, s_hakemYigini, s_eccHakemi, s_tmr, s_log);

class TestTask final : public Task
{
  public:
    TestTask() noexcept : Task("Test", 4U, s_testYigini) {}

  private:
    void calis() noexcept override
    {
        constexpr uint32_t IKI_TUR_MS = 2U * HakemTask::PERIYOT_MS;
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS + 500U));
        bekle(gecisSayisi(s_uart.metin(), "[hakem]") == 1U, "Degisiklik yokken satir tekrarlanmadi");

        s_bolge[5] = HammingSecded::kodla(desen(5U) + 1U); // ECC'nin göremeyeceği yanlış değer.
        static_cast<void>(s_tmr.cevir(0U, 1U));
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "[hakem] derleme 1 1 1 ") == 2U, "Derlemenin korumalari yazildi");
        bekle(gecisSayisi(log, ", ecc sdc 1, tmr sdc 0 maske 1 kayip 0, zaman ") == 1U,
              "Yanlis kelime ve maskelenen hata bir kez sayildi");
        rtos_test::programiBitir();
    }
};

TestTask s_test;

} // namespace

int main()
{
    for (uint32_t i = 0U; i < s_bolge.size(); ++i)
    {
        s_bolge[i] = HammingSecded::kodla(desen(i));
    }
    s_log.kuyruguKur();
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");
    bekle(s_test.baslat() == Sonuc::BASARILI, "Test basladi");
    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
