/**
 * @file    test_hata_enjektoru.cpp
 * @brief   Komutla verilen hataların oluştuğunu ve kurtarıldığını gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details HardFault PC'de üretilemez; yalnızca üreticinin çağrıldığı denetlenir, kendisi kartta denenir.
 */
#include "rtos_test_ortak.hpp"

#include "driver/i_bayt_alici.hpp"
#include "enjeksiyon/hata_enjektoru_task.hpp"
#include "enjeksiyon/hata_hedefi.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "enjeksiyon/latch_up_taklidi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/kritik_bolge.hpp"

#include <stream_buffer.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <sstream>
#include <vector>

using kupuydu::Sonuc;
using kupuydu::enjeksiyon::EccHedefi;
using kupuydu::enjeksiyon::HataEnjektoruTask;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::enjeksiyon::LatchUpTaklidi;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::HammingSecded;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::hata_tolerans::ResetNedeni;
using kupuydu::masaustu::SahteGpio;
using kupuydu::rtos::KritikBolge;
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
std::atomic<uint32_t> s_kurtarilamayanTasma{0U};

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
KritikBolge s_kritikBolge;
std::array<KodKelimesi, 1024U> s_bolge;
std::array<KodKelimesi, 8U> s_ikinciBolge; // Karttaki kritik değişkenlerin yerini tutar.
EccHedefi s_eccHedefi(s_bolge.data(), 1024U, s_kritikBolge);
EccHedefi s_ikinciHedef(s_ikinciBolge.data(), 8U, s_kritikBolge);
class SahteOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu& cikti) noexcept override
    {
        cikti = {3300, 6000};
        return Sonuc::BASARILI;
    }
};
SahteOlcer s_olcer;
SahteGpio s_yukPinleri[3];
LatchUpTaklidi s_latchUp(s_olcer, {&s_yukPinleri[0], &s_yukPinleri[1], &s_yukPinleri[2]});
HataEnjektoruTask s_enjektor(1U, s_enjektorYigini, s_alici, s_log,
                             {s_nokta,
                              s_denetleyici,
                              s_resetKaydi,
                              {&s_nokta, &s_nokta, &s_nokta},
                              {&s_eccHedefi, &s_ikinciHedef},
                              s_latchUp,
                              &sahteHardFault});

void tasmayiIsle(TaskHandle_t task) noexcept
{
    if (!s_denetleyici.yiginTasti(task))
    {
        s_kurtarilamayanTasma.fetch_add(1U);
    }
}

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
        bitHatalariniDene();
        digerKomutlariDene();
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        bekle(gecisSayisi(log, "[enjektor] dongu basladi") == 1U, "Dongu log'a yazildi");
        bekle(gecisSayisi(log, "[enjektor] bloke basladi") == 1U, "Bloke log'a yazildi");
        bekle(gecisSayisi(log, "Hedef gorevi yeniden baslatildi") == 3U, "Uc kurtarma log'a yazildi");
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
        komutVerVeBekle("hata tasma\n");
        bekle((s_hedef.baslatma == 4U) && (s_kurtarilamayanTasma == 0U),
              "Tasma komutundan sonra gorev bir kez yeniden baslatildi");
        // Bu testte bellek koruması yok; durdurulması test_bellek_ihlali'nde.
        komutVerVeBekle("hata yaz kod\n");
        komutVerVeBekle("hata yaz kritik\n");
        const std::string log = s_uart.metin();
        bekle((gecisSayisi(log, "yazma_kod basladi") == 1U) &&
                  (gecisSayisi(log, "yazma_kritik basladi") == 1U) &&
                  (gecisSayisi(log, "yasak yazma engellenmedi") == 2U) && (s_hedef.baslatma == 4U),
              "Yasak yazma komutlari hedef goreve ulasti");
        const uint32_t tur = s_hedef.tur;
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        bekle(s_hedef.tur > tur, "Gorev kurtarmadan sonra calismayi surduruyor");
    }

    // Log'daki "[seu] ecc no 1, kelime 2, bit 3" satırlarının zamandan önceki kısmı.
    static std::vector<std::string> hatalar(const std::string& log, const std::string& bas)
    {
        std::vector<std::string> sonuc;
        std::istringstream satirlar(log);
        for (std::string satir; std::getline(satirlar, satir);)
        {
            if (satir.rfind(bas, 0U) == 0U)
            {
                sonuc.push_back(satir.substr(0U, satir.find(", zaman")));
            }
        }
        return sonuc;
    }

    // Kampanyayı baştan oynatır ve log'a düşen hataları döndürür.
    static std::vector<std::string> kampanya(const char* komut, const char* durdur, const std::string& bas)
    {
        constexpr uint32_t SURE_MS = 2000U;
        s_bolge.fill(HammingSecded::kodla(0U));
        s_ikinciBolge.fill(HammingSecded::kodla(0U));
        const std::size_t once = s_uart.metin().size();
        s_alici.komutGonder(komut);
        vTaskDelay(pdMS_TO_TICKS(SURE_MS));
        komutVerVeBekle(durdur);
        return hatalar(s_uart.metin().substr(once), bas);
    }

    static uint32_t bozukKelime(Sonuc beklenen)
    {
        uint32_t veri = 0U;
        return static_cast<uint32_t>(std::count_if(s_bolge.begin(), s_bolge.end(),
                                                   [&](const KodKelimesi& kelime)
                                                   { return HammingSecded::coz(kelime, veri) == beklenen; }));
    }

    static void bitHatalariniDene()
    {
        const auto ilk = kampanya("seu ecc 1200 42\n", "seu ecc 0\n", "[seu] ecc");
        bekle(ilk.size() > 15U, "Saniyede yirmi oraniyla hatalar uretildi");
        bekle(bozukKelime(Sonuc::DUZELTILDI) == ilk.size(), "Log'daki her hata bellekte bir kelimeyi bozdu");
        vTaskDelay(pdMS_TO_TICKS(KURTARMA_MS));
        bekle(bozukKelime(Sonuc::DUZELTILDI) == ilk.size(), "Sifir orani hatalari durdurdu");

        const auto ikinci = kampanya("seu ecc 1200 42\n", "seu ecc 0\n", "[seu] ecc");
        const std::size_t ortak = std::min(ilk.size(), ikinci.size());
        bekle((ortak > 15U) &&
                  std::equal(ilk.begin(), ilk.begin() + static_cast<std::ptrdiff_t>(ortak), ikinci.begin()),
              "Ayni seed ile ikinci kosu ayni hatalari uretti");

        const auto mbu = kampanya("mbu ecc 1200 42\n", "mbu ecc 0\n", "[mbu] ecc");
        bekle((mbu.size() > 15U) && (bozukKelime(Sonuc::DUZELTILEMEDI) == mbu.size()),
              "MBU ayni kelimede iki bit bozdu");

        komutVerVeBekle("seu ecc 1201 1\n");
        bekle(gecisSayisi(s_uart.metin(), "oran cok yuksek") == 1U, "Cok yuksek oran reddedildi");
    }

    static void digerKomutlariDene()
    {
        komutVerVeBekle("sayac sifirla\n");
        bekle(s_resetKaydi.acilisiKaydet(ResetNedeni::DONANIM_WATCHDOG).hizliResetSayisi == 1U,
              "Hizli reset sayaci komutla sifirlandi");
        s_yukPinleri[0].yaz(true); // Radyo kapalı.
        komutVerVeBekle("hata akim 1\n");
        komutVerVeBekle("hata akim 2\n");
        kupuydu::driver::GucOlcumu radyo;
        kupuydu::driver::GucOlcumu isitici;
        const bool okundu =
            (s_latchUp.oku(0U, radyo) == Sonuc::BASARILI) && (s_latchUp.oku(1U, isitici) == Sonuc::BASARILI);
        bekle(okundu && (radyo.akimUa == 6000) && (isitici.akimUa > 40'000),
              "Asiri akim yalnizca acik olan yukte basladi");
        bekle((gecisSayisi(s_uart.metin(), "asiri_akim basladi") == 1U) &&
                  (gecisSayisi(s_uart.metin(), "yuk kapali, asiri akim olusmadi") == 1U),
              "Asiri akim komutlarinin sonucu log'a yazildi");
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
    rtos_test::s_tasmaIsleyici = &tasmayiIsle;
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
