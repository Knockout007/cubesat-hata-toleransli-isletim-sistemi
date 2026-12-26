/**
 * @file    test_denetleyici_task.cpp
 * @brief   Task, LogTask ve DenetleyiciTask'ın gerçek FreeRTOS üzerinde denenmesi (PC).
 *
 * @details FreeRTOS programda bir kez başlar ve durdurulup yeniden başlatılması güvenli değildir. Bu yüzden
 *          GoogleTest yerine tek senaryolu bir program kullanılır; çıkış kodu 0 ise geçmiştir.
 *
 *          Senaryo: "Hasta" görev ilk çalışmasında sonsuz döngüye girer, ikincisinde sonsuza dek bekler
 * (deadlock), üçüncüsünde fonksiyondan döner, dördüncüsünde sağlıklı çalışır. Üst üste üç başlatma hakkı buna
 * yeter. "Saglam" görevin önceliği daha düşüktür; Hasta sonsuz döngüdeyken o da duraklar, ama yeniden
 *          başlatılmamalıdır.
 *
 *          Sınırlama: Windows gerçek zamanlı değildir. Süreler FreeRTOS saatine göre doğrulanır, kartta
 * ayrıca ölçülecektir (D5).
 */
#include "hata_tolerans/denetleyici_task.hpp"
#include "hata_tolerans/paylasilan_tmr.hpp"
#include "rtos/kritik_bolge.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::PaylasilanTmr;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;

namespace
{

constexpr uint32_t PERIYOT_MS = 50U;
constexpr uint32_t HASTA_ZAMAN_ASIMI_MS = 200U;
constexpr uint32_t SAGLAM_ZAMAN_ASIMI_MS = 1000U;
constexpr uint32_t SENARYO_MS = 2500U;
constexpr uint32_t SAGLIKLI_TUR = 3U;

class SahteUart final : public kupuydu::driver::IUart
{
  public:
    Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override
    {
        for (uint32_t i = 0U; (i < uzunluk) && (m_boyut < sizeof(m_metin) - 1U); ++i)
        {
            m_metin[m_boyut] = static_cast<char>(veri[i]);
            ++m_boyut;
        }
        return Sonuc::BASARILI;
    }

    std::string metin() const { return {m_metin, m_boyut}; }

  private:
    char m_metin[4096] = {};
    uint32_t m_boyut = 0U;
};

class SahteWatchdog final : public kupuydu::driver::IWatchdog
{
  public:
    void besle() noexcept override { beslemeSayisi.fetch_add(1U); }

    std::atomic<uint32_t> beslemeSayisi{0U};
};

class HastaTask final : public Task
{
  public:
    template <std::size_t KELIME>
    HastaTask(UBaseType_t oncelik, TaskYigini<KELIME>& yigin, PaylasilanTmr<uint32_t>& sayac) noexcept
        : Task("Hasta", oncelik, yigin), m_sayac(sayac)
    {
    }

    std::atomic<uint32_t> baslatma{0U};
    std::atomic<uint32_t> saglikliTur{0U};

  private:
    void calis() noexcept override
    {
        const uint32_t kacinci = baslatma.fetch_add(1U) + 1U;
        TickType_t sonUyanma = xTaskGetTickCount();
        for (uint32_t tur = 0U; (tur < SAGLIKLI_TUR) || (kacinci > 3U); ++tur)
        {
            m_sayac.yaz(tur);
            kalpAtisi();
            periyotBekle(sonUyanma, PERIYOT_MS);
            saglikliTur.fetch_add((kacinci > 3U) ? 1U : 0U);
        }
        if (kacinci == 1U)
        {
            volatile bool kilitli = true;
            while (kilitli)
            {
            }
        }
        if (kacinci == 2U)
        {
            vTaskDelay(portMAX_DELAY);
        }
    }

    PaylasilanTmr<uint32_t>& m_sayac;
};

class SaglamTask final : public Task
{
  public:
    template <std::size_t KELIME>
    SaglamTask(UBaseType_t oncelik, TaskYigini<KELIME>& yigin, PaylasilanTmr<uint32_t>& sayac) noexcept
        : Task("Saglam", oncelik, yigin), m_sayac(sayac)
    {
    }

    std::atomic<uint32_t> baslatma{0U};
    std::atomic<uint32_t> tur{0U};
    std::atomic<uint32_t> uyusmazlik{0U};

  private:
    void calis() noexcept override
    {
        baslatma.fetch_add(1U);
        TickType_t sonUyanma = xTaskGetTickCount();
        for (;;)
        {
            uint32_t deger = 0U;
            uyusmazlik.fetch_add((m_sayac.oku(deger) != Sonuc::BASARILI) ? 1U : 0U);
            tur.fetch_add(1U);
            kalpAtisi();
            periyotBekle(sonUyanma, PERIYOT_MS);
        }
    }

    PaylasilanTmr<uint32_t>& m_sayac;
};

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_saglamYigini;
TaskYigini<YIGIN_KELIME> s_hastaYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

KritikBolge s_kilit;
PaylasilanTmr<uint32_t> s_sayac(0U, s_kilit);
SahteUart s_uart;
SahteWatchdog s_watchdog;
LogTask s_log(s_uart, 1U, s_logYigini);
SaglamTask s_saglam(2U, s_saglamYigini, s_sayac);
HastaTask s_hasta(3U, s_hastaYigini, s_sayac);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log);

uint32_t s_basarisiz = 0U;

void bekle(bool kosul, const char* aciklama)
{
    std::printf("%s: %s\n", kosul ? "GECTI" : "KALDI", aciklama);
    s_basarisiz += kosul ? 0U : 1U;
}

uint32_t gecisSayisi(const std::string& metin, const std::string& aranan)
{
    uint32_t sayi = 0U;
    for (std::size_t yer = metin.find(aranan); yer != std::string::npos; yer = metin.find(aranan, yer + 1U))
    {
        ++sayi;
    }
    return sayi;
}

// Log'daki en uzun sessizliği bulur: "sessizlik 240 ms".
uint32_t enUzunSessizlik(const std::string& metin)
{
    const std::string aranan = "sessizlik ";
    uint32_t enUzun = 0U;
    for (std::size_t yer = metin.find(aranan); yer != std::string::npos; yer = metin.find(aranan, yer + 1U))
    {
        const auto sure =
            static_cast<uint32_t>(std::strtoul(metin.c_str() + yer + aranan.size(), nullptr, 10));
        enUzun = (sure > enUzun) ? sure : enUzun;
    }
    return enUzun;
}

void sonuclariDenetle()
{
    const std::string log = s_uart.metin();
    std::printf("--- log ---\n%s-----------\n", log.c_str());

    bekle(s_hasta.baslatma == 4U, "Hasta gorev uc kez yeniden baslatildi");
    bekle(s_hasta.saglikliTur > 0U, "Hasta gorev sonunda saglikli calisti");
    bekle(gecisSayisi(log, "Hasta gorevi yeniden baslatildi") == 3U, "Her kurtarma log'a yazildi");
    bekle(s_saglam.baslatma == 1U, "Saglam gorev hic yeniden baslatilmadi");
    bekle(s_saglam.tur > SENARYO_MS / PERIYOT_MS / 2U, "Saglam gorev calismayi surdurdu");
    bekle(s_saglam.uyusmazlik == 0U, "Paylasilan degiskende uyusmazlik yok");
    bekle(s_watchdog.beslemeSayisi > 0U, "Donanim watchdog'u beslendi");
    bekle(enUzunSessizlik(log) <= HASTA_ZAMAN_ASIMI_MS + DenetleyiciTask::PERIYOT_MS,
          "Algilama suresi zaman asimi + denetim periyodunu asmadi");
}

// Senaryo bitince sonucu denetler ve programı kapatır.
class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        vTaskDelay(pdMS_TO_TICKS(SENARYO_MS));
        vTaskSuspendAll(); // Denetim sırasında kimse değerleri değiştirmesin.
        sonuclariDenetle();
        std::fflush(stdout);
        // exit() değil: o, diğer görevlerin iş parçacıkları çalışırken statik nesneleri yıkardı.
        std::_Exit((s_basarisiz == 0U) ? EXIT_SUCCESS : EXIT_FAILURE);
    }
};

HakemTask s_hakem;

} // namespace

extern "C" void freertosDogrulamaHatasi(const char* dosya, uint32_t satir)
{
    std::printf("KALDI: configASSERT %s:%u\n", dosya, static_cast<unsigned>(satir));
    std::fflush(stdout);
    std::_Exit(EXIT_FAILURE);
}

int main()
{
    s_log.kuyruguKur();
    bekle(s_denetleyici.izle(s_saglam, SAGLAM_ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Saglam gorev izleniyor");
    bekle(s_denetleyici.izle(s_hasta, HASTA_ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Hasta gorev izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_saglam.baslat() == Sonuc::BASARILI, "Saglam basladi");
    bekle(s_hasta.baslat() == Sonuc::BASARILI, "Hasta basladi");
    bekle(s_hasta.baslat() == Sonuc::GECERSIZ_PARAMETRE, "Ayni gorev iki kez baslatilamaz");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
