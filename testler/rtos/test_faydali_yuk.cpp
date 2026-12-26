/**
 * @file    test_faydali_yuk.cpp
 * @brief   Faydalı yük görevinin ve telemetri kuyruğunun gerçek FreeRTOS üzerinde denenmesi (PC).
 *
 * @details Senaryo sırayla: kuyruk taşması, olağan ölçüm, komutla kapatıp açma, güvenli mod, sensör arızası.
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/faydali_yuk/faydali_yuk_task.hpp"
#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/kritik_bolge.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <atomic>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::FaydaliYukTask;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::masaustu::SahteGpio;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using kupuydu::telemetri::TelemetriKaydi;
using kupuydu::telemetri::TelemetriKuyrugu;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

constexpr uint32_t ZAMAN_ASIMI_MS = 1500U; // Karttakinden kısa: kesilen kalp atışı test sürerken görülsün.
constexpr uint32_t KARARLI_SURE_MS = 60'000U;
constexpr uint32_t IKI_TUR_MS = 2U * FaydaliYukTask::PERIYOT_MS;

class SahteOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu&) noexcept override { return Sonuc::DONANIM_HATASI; }
};

// Her okumada sıcaklığı bir artırır; kayıtların sırası böylece görülür.
class SahteSensor final : public kupuydu::driver::ISensor
{
  public:
    Sonuc oku(kupuydu::driver::CevreOlcumu& cikti) noexcept override
    {
        const uint32_t sira = okumaSayisi.fetch_add(1U) + 1U;
        if (arizali)
        {
            return Sonuc::DONANIM_HATASI;
        }
        cikti = {static_cast<int32_t>(sira), 101'325};
        return Sonuc::BASARILI;
    }

    std::atomic<uint32_t> okumaSayisi{0U};
    std::atomic<bool> arizali{false};
};

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_yukYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);

SahteOlcer s_olcer;
SahteGpio s_radyo;
SahteGpio s_isitici;
SahteGpio s_yukPini;
YukAnahtarlari s_yukler(s_radyo, s_isitici, s_yukPini);
KritikBolge s_kritikBolge;
GucYonetimi s_guc(s_olcer, s_yukler, s_kritikBolge);

SahteSensor s_sensor;
TelemetriKuyrugu s_kuyruk;
FaydaliYukTask s_faydaliYuk(2U, s_yukYigini, s_guc, s_sensor, s_kuyruk);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        tasmayiDene(); // İlk sırada: görev henüz hiç çalışmadı, kuyruk boş.
        olcumuDene();
        komutuDene();
        guvenliModuDene();
        arizayiDene();
        bekle(gecisSayisi(s_uart.metin(), "yeniden baslatildi") == 0U, "Yuk kapaliyken de kalp atisi surdu");
        rtos_test::programiBitir();
    }

    static uint32_t kuyruguBosalt()
    {
        uint32_t sayi = 0U;
        TelemetriKaydi kayit;
        while (s_kuyruk.al(kayit, 0U))
        {
            ++sayi;
        }
        return sayi;
    }

    static void tasmayiDene()
    {
        constexpr uint32_t FAZLA = 3U;
        for (uint32_t i = 0U; i < (TelemetriKuyrugu::BOY + FAZLA); ++i)
        {
            s_kuyruk.ekle({i, Sonuc::BASARILI, {}});
        }
        TelemetriKaydi ilk;
        bekle(s_kuyruk.al(ilk, 0U) && (ilk.zamanMs == FAZLA), "Kuyruk dolunca en eski kayitlar atildi");
        bekle(s_kuyruk.atilanSayisi() == FAZLA, "Atilan kayitlar sayildi");
        bekle(kuyruguBosalt() == (TelemetriKuyrugu::BOY - 1U), "Kalan kayitlar kuyrukta");
    }

    static void olcumuDene()
    {
        TelemetriKaydi ilk;
        TelemetriKaydi ikinci;
        bekle(s_kuyruk.al(ilk, IKI_TUR_MS) && s_kuyruk.al(ikinci, IKI_TUR_MS), "Olcumler kuyruga giriyor");
        bekle((ilk.sonuc == Sonuc::BASARILI) && (ilk.olcum.basincPa == 101'325), "Olcum kayda dogru gecti");
        bekle(ikinci.olcum.sicaklikOndaC == (ilk.olcum.sicaklikOndaC + 1), "Kayitlar olcum sirasinda");
        const uint32_t aralik = ikinci.zamanMs - ilk.zamanMs;
        bekle((aralik > 900U) && (aralik < 1100U), "Olcum araligi bir saniye");
    }

    // Yük kapalıyken ne okuma ne kayıt olmalı. Kapatma, sürmekte olan bir ölçümden sonra kontrol edilir.
    static void kapaliligiDogrula(const char* aciklama)
    {
        static_cast<void>(kuyruguBosalt());
        const uint32_t once = s_sensor.okumaSayisi;
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle((s_sensor.okumaSayisi == once) && (kuyruguBosalt() == 0U), aciklama);
        bekle(s_yukPini.oku(), "Yukun anahtari da kapali");
    }

    static void komutuDene()
    {
        s_guc.faydaliYukuAc(false);
        s_guc.uygula(GucModu::NORMAL); // Kartta bunu oylayıcı her turda yapar.
        kapaliligiDogrula("Komutla kapaninca olcum durdu");

        s_guc.faydaliYukuAc(true);
        s_guc.uygula(GucModu::NORMAL);
        TelemetriKaydi kayit;
        bekle(s_kuyruk.al(kayit, IKI_TUR_MS), "Komutla acilinca olcum surdu");
    }

    static void guvenliModuDene()
    {
        s_guc.uygula(GucModu::GUVENLI);
        kapaliligiDogrula("Guvenli modda olcum kendiliginden durdu");
        s_guc.uygula(GucModu::DUSUK_GUC);
        TelemetriKaydi kayit;
        bekle(s_kuyruk.al(kayit, IKI_TUR_MS), "Guvenli mod bitince olcum surdu");
    }

    static void arizayiDene()
    {
        s_sensor.arizali = true;
        static_cast<void>(kuyruguBosalt());
        TelemetriKaydi kayit;
        bekle(s_kuyruk.al(kayit, IKI_TUR_MS) && (kayit.sonuc == Sonuc::DONANIM_HATASI),
              "Sensor arizasi da telemetriye giriyor");
        s_sensor.arizali = false;
        bekle(s_kuyruk.al(kayit, IKI_TUR_MS) && (kayit.sonuc == Sonuc::BASARILI),
              "Sensor duzelince olcum surdu");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    s_guc.uygula(GucModu::NORMAL);
    s_log.kuyruguKur();
    s_kuyruk.kur();
    bekle(s_denetleyici.izle(s_faydaliYuk, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Faydali yuk izleniyor");
    bekle(s_faydaliYuk.baslat() == Sonuc::BASARILI, "Faydali yuk basladi");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
