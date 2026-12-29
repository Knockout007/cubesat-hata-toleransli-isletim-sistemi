/**
 * @file    test_guc_oylama.cpp
 * @brief   Üç güç görevi ve oylayıcının gerçek FreeRTOS üzerinde denenmesi (PC). D4 deneyinin kartsız hali.
 *
 * @details Senaryo sırayla: her kopyanın girdisi bir turluğuna bozulur; bir kopyanın durumu kalıcı bozulur;
 * bir kopya sonsuz döngüye girer; iki kopya birden bozulur. Güç modu yalnızca sonuncuda değişmelidir.
 * En sonda ısıtıcı aşırı akım çeker; oylama sürerken kesilip yeniden açılmalıdır.
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/guc/guc_oylayici_task.hpp"
#include "alt_sistemler/guc/guc_task.hpp"
#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/guc/karar_kanali.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "enjeksiyon/latch_up_taklidi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/kritik_bolge.hpp"

#include <atomic>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::AsiriAkimKorumasi;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucOylayiciTask;
using kupuydu::alt_sistemler::GucTask;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::KararKanali;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::enjeksiyon::Bozulma;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::enjeksiyon::Kilitlenme;
using kupuydu::enjeksiyon::LatchUpTaklidi;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::masaustu::SahteGpio;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;
using rtos_test::gecisSayisi;

namespace
{

// Karttaki değerler (uygulama.cpp).
constexpr uint32_t OYLAYICI_ZAMAN_ASIMI_MS = 1200U;
constexpr uint32_t GUC_ZAMAN_ASIMI_MS = 1500U;
constexpr uint32_t KARARLI_SURE_MS = 60'000U;

constexpr uint32_t IKI_TUR_MS = 2U * GucOylayiciTask::PERIYOT_MS + 100U;
// Şüphe sınırı, zaman aşımı ve denetim periyodundan uzun.
constexpr uint32_t KURTARMA_MS = 4000U;

class SahteOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu& cikti) noexcept override
    {
        cikti = {3300, 6000};
        return Sonuc::BASARILI;
    }
};

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_gucYiginlari[3];
TaskYigini<YIGIN_KELIME> s_oylayiciYigini;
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
SahteGpio s_faydaliYuk;
YukAnahtarlari s_yukler(s_radyo, s_isitici, s_faydaliYuk);
KritikBolge s_kritikBolge;
LatchUpTaklidi s_latchUp(s_olcer, {&s_radyo, &s_isitici, &s_faydaliYuk});
GucYonetimi s_guc(s_latchUp, s_yukler, s_kritikBolge);

KararKanali s_kanal;
HataNoktasi s_noktalar[3]{HataNoktasi(s_log), HataNoktasi(s_log), HataNoktasi(s_log)};
GucTask s_kopyalar[3]{GucTask("Guc1", 0U, 3U, s_gucYiginlari[0], s_kanal, s_noktalar[0]),
                      GucTask("Guc2", 1U, 3U, s_gucYiginlari[1], s_kanal, s_noktalar[1]),
                      GucTask("Guc3", 2U, 3U, s_gucYiginlari[2], s_kanal, s_noktalar[2])};
GucOylayiciTask s_oylayici(4U, s_oylayiciYigini, s_guc, s_kanal, s_log);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(s_oylayici.uyusmazlikSayisi() == 0U, "Hata yokken uc kopya ayni karari verdi");

        tekTurlukHatalariDene();
        kaliciBozulmayiDene();
        kilitlenmeyiDene();
        // Buraya kadar ısıtıcı hiç kapanmadıysa mod bir an bile değişmemiştir.
        const bool modHepNormal =
            gecisSayisi(s_uart.metin(), "karar NORMAL") == gecisSayisi(s_uart.metin(), "karar ");
        bekle(modHepNormal, "Tek kopya hatalarinin hepsi maskelendi, mod hic degismedi");
        bekle(!s_isitici.oku(), "Isitici hep acik kaldi");

        ikiKopyayiBoz();
        latchUpiDene();
        loguDenetle();
        rtos_test::programiBitir();
    }

    static void tekTurlukHatalariDene()
    {
        for (HataNoktasi& nokta : s_noktalar)
        {
            const uint32_t once = s_oylayici.uyusmazlikSayisi();
            nokta.bozulmaIste(Bozulma::GIRDI);
            vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
            bekle(s_oylayici.uyusmazlikSayisi() == once + 1U, "Bozuk girdi tam bir turda uyusmazlik verdi");
        }
    }

    static void kaliciBozulmayiDene()
    {
        s_noktalar[1].bozulmaIste(Bozulma::DURUM);
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        const uint32_t sonra = s_oylayici.uyusmazlikSayisi();
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(s_oylayici.uyusmazlikSayisi() == sonra, "Durumu bozulan kopya kurtarildiktan sonra uyumlu");
    }

    static void kilitlenmeyiDene()
    {
        const uint32_t once = s_oylayici.uyusmazlikSayisi();
        s_noktalar[2].iste(Kilitlenme::DONGU);
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        const uint32_t sonra = s_oylayici.uyusmazlikSayisi();
        bekle(sonra > once, "Kilitlenen kopyanin sessizligi uyusmazlik sayildi");
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(s_oylayici.uyusmazlikSayisi() == sonra, "Kilitlenen kopya kurtarildiktan sonra oy veriyor");
    }

    // TMR'ın sınırı: iki kopya aynı yanlışı yaparsa çoğunluk yanlıştır. Sonuç yine güvenli yöndedir.
    static void ikiKopyayiBoz()
    {
        s_noktalar[0].bozulmaIste(Bozulma::GIRDI);
        s_noktalar[1].bozulmaIste(Bozulma::GIRDI);
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS + GucOylayiciTask::PERIYOT_MS));
        bekle(gecisSayisi(s_uart.metin(), "karar GUVENLI") > 0U,
              "Iki kopya bozulunca yanlis karar cogunluk oldu");
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(s_guc.mod() == GucModu::NORMAL, "Hata gecince mod kendiliginden NORMAL'e dondu");
    }

    static void latchUpiDene()
    {
        const uint32_t uyusmazlik = s_oylayici.uyusmazlikSayisi();
        bekle(s_latchUp.baslat(1U), "Isitici acikken latch-up basladi");
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(s_isitici.oku() && !s_radyo.oku() && !s_faydaliYuk.oku(),
              "Yalnizca asiri akim ceken yuk kesildi");
        vTaskDelay(pdMS_TO_TICKS(AsiriAkimKorumasi::BEKLEME_MS + GucOylayiciTask::PERIYOT_MS));
        bekle(!s_isitici.oku(), "Kesilen yuk bekledikten sonra yeniden acildi");
        vTaskDelay(pdMS_TO_TICKS(IKI_TUR_MS));
        bekle(!s_isitici.oku() && (s_guc.yukKorumasi()[1].olaySayisi == 1U),
              "Gucu kesilen yukte latch-up gecti");
        bekle((s_guc.mod() == GucModu::NORMAL) && (s_oylayici.uyusmazlikSayisi() == uyusmazlik),
              "Latch-up oylamayi ve modu etkilemedi");
    }

    static void loguDenetle()
    {
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "Guc2 gorevi yeniden baslatildi") == 1U,
              "Durumu bozulan kopya bir kez baslatildi");
        bekle(gecisSayisi(log, "Guc3 gorevi yeniden baslatildi") == 1U,
              "Kilitlenen kopya bir kez baslatildi");
        bekle(gecisSayisi(log, "gorevi yeniden baslatildi") == 2U, "Sucsuz gorev yeniden baslatilmadi");
        bekle((gecisSayisi(log, "[guc] isitici asiri akim 46000 uA, yuk kesildi, olay 1") == 1U) &&
                  (gecisSayisi(log, "[guc] isitici yeniden acildi") == 1U) &&
                  (gecisSayisi(log, "[guc]") == 2U),
              "Yukun kesilmesi ve acilmasi birer kez yazildi");
        bekle(gecisSayisi(log, "cogunluk yok") == 0U, "Cogunluk hicbir turda kaybolmadi");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    s_guc.uygula(GucModu::NORMAL);
    s_log.kuyruguKur();
    s_kanal.kur();
    bekle(s_denetleyici.izle(s_oylayici, OYLAYICI_ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Oylayici izleniyor");
    bekle(s_oylayici.baslat() == Sonuc::BASARILI, "Oylayici basladi");
    for (GucTask& kopya : s_kopyalar)
    {
        bekle(s_denetleyici.izle(kopya, GUC_ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Kopya izleniyor");
        bekle(kopya.baslat() == Sonuc::BASARILI, "Kopya basladi");
    }
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
