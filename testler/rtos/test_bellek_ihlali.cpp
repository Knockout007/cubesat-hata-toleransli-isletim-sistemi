/**
 * @file    test_bellek_ihlali.cpp
 * @brief   Korunan belleğe yazan görevin durdurulup kurtarıldığını gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details MPU'nun yerini Windows'un sayfa koruması, MemManage işleyicisinin yerini Windows'un hata
 * işleyicisi tutar. Yazmayı donanım gerçekten durdurur; hata, ihlal eden görevin içinde oluşur. Güç birimi
 * karttaki gibi korunan bellekte durur: üyelerinden birini kilitsiz yazan metot da burada hataya düşer.
 *          MPU'nun kendi ayarları ve karttaki işleyici ancak kartta denenir.
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "enjeksiyon/hata_hedefi.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "hata_tolerans/korunan_bellek_kilidi.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/kritik_bolge.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <atomic>
#include <new>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::driver::GucOlcumu;
using kupuydu::driver::IGucOlcer;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::enjeksiyon::Kilitlenme;
using kupuydu::enjeksiyon::KritikDegiskenler;
using kupuydu::enjeksiyon::YasakBolge;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::KorunanBellekKilidi;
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

constexpr uint32_t PERIYOT_MS = 20U;
constexpr uint32_t ZAMAN_ASIMI_MS = 5000U; // Bu testte hiç dolmaz: kurtaran, kalp atışının kesilmesi olamaz.
constexpr uint32_t GOZLEM_MS = 500U;
constexpr uint32_t KARARLI_SURE_MS = 60'000U;
constexpr uint32_t YIGIN_KELIME = 512U;
constexpr std::size_t SAYFA_BOYU = 4096U;

struct alignas(SAYFA_BOYU) Sayfa
{
    std::array<std::byte, SAYFA_BOYU> baytlar;
};
Sayfa s_kritikSayfa; // Karttaki kritik veri bölgesi.
Sayfa s_kodSayfasi;  // Karttaki Flash.

class SayfaKorumasi final : public kupuydu::driver::IYazmaKorumasi
{
  public:
    explicit SayfaKorumasi(Sayfa& sayfa) noexcept : m_sayfa(sayfa) {}

    void ac() const noexcept override { ayarla(PAGE_READWRITE); }
    void kapat() const noexcept override { ayarla(PAGE_READONLY); }

  private:
    void ayarla(DWORD izin) const noexcept
    {
        DWORD eski = 0U;
        if (VirtualProtect(&m_sayfa, sizeof(m_sayfa), izin, &eski) == 0)
        {
            std::abort();
        }
    }

    Sayfa& m_sayfa;
};

class SahteOlcer final : public IGucOlcer
{
  public:
    Sonuc oku(uint32_t /*kanal*/, GucOlcumu& cikti) noexcept override
    {
        cikti = {3300, 6000};
        return Sonuc::BASARILI;
    }
};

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

SahteOlcer s_olcer;
SahteGpio s_radyo;
SahteGpio s_isitici;
SahteGpio s_faydaliYuk;
YukAnahtarlari s_yukler(s_radyo, s_isitici, s_faydaliYuk);
KritikBolge s_kritikBolge;
const SayfaKorumasi s_kritikKoruma(s_kritikSayfa);
const SayfaKorumasi s_kodKorumasi(s_kodSayfasi);
KorunanBellekKilidi s_kilit(s_kritikBolge, s_kritikKoruma);
static_assert(sizeof(GucYonetimi) <= SAYFA_BOYU);
GucYonetimi& s_guc = *new (&s_kritikSayfa) GucYonetimi(s_olcer, s_yukler, s_kilit);
KritikDegiskenler s_kritikDegiskenler(s_guc, s_kilit);

void yasakYaz(YasakBolge bolge) noexcept
{
    Sayfa& sayfa = (bolge == YasakBolge::KOD) ? s_kodSayfasi : s_kritikSayfa;
    auto* const bayt = reinterpret_cast<volatile uint8_t*>(&sayfa);
    *bayt = static_cast<uint8_t>(*bayt + 1U);
}

rtos_test::SahteUart s_uart;
rtos_test::SahteWatchdog s_watchdog;
rtos_test::SahteYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
LogTask s_log(s_uart, 1U, s_logYigini);
HataNoktasi s_nokta(s_log, &yasakYaz);
HataNoktasi s_korumasizNokta(s_log); // Yazıcısı yok: yazma engellenmemiş gibi geri döner.
HedefTask s_hedef("Hedef", s_hedefYigini, s_nokta);
HedefTask s_izlenmeyen("Izlenmeyen", s_izlenmeyenYigini, s_korumasizNokta);
DenetleyiciTask s_denetleyici(5U, s_denetleyiciYigini, s_watchdog, s_log, s_resetKaydi, KARARLI_SURE_MS);

std::atomic<uint32_t> s_ihlal{0U};
std::atomic<uint32_t> s_devamEden{0U}; // İhlalden sonra çalışmayı sürdüren görev.

bool sayfadaMi(ULONG_PTR adres, const Sayfa& sayfa) noexcept
{
    const auto bas = reinterpret_cast<ULONG_PTR>(&sayfa);
    return (adres >= bas) && (adres < (bas + SAYFA_BOYU));
}

// Karttaki MemManage işleyicisinin karşılığı. Hatayı oluşturan görevin iş parçacığında çalışır.
LONG CALLBACK ihlaliIsle(EXCEPTION_POINTERS* bilgi)
{
    const EXCEPTION_RECORD& kayit = *bilgi->ExceptionRecord;
    if (kayit.ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
    {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const ULONG_PTR adres = kayit.ExceptionInformation[1];
    const TaskHandle_t task = xTaskGetCurrentTaskHandle();
    const auto komut = reinterpret_cast<ULONG_PTR>(kayit.ExceptionAddress);
    s_ihlal.fetch_add(1U);
    if ((!sayfadaMi(adres, s_kritikSayfa) && !sayfadaMi(adres, s_kodSayfasi)) ||
        !s_denetleyici.bellekIhlaliOldu(task, {static_cast<uint32_t>(adres), static_cast<uint32_t>(komut)}))
    {
        std::printf("beklenmeyen ihlal: gorev %s\n", pcTaskGetName(task));
        bekle(false, "Yalnizca hedef gorev korunan bellege yazdi");
        rtos_test::programiBitir();
    }
    taskYIELD();
    s_devamEden.fetch_add(1U);
    vTaskSuspend(nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        kilitliYazmalariDene();
        const uint8_t onceKod = std::to_integer<uint8_t>(s_kodSayfasi.baytlar[0]);
        const uint8_t onceKritik = std::to_integer<uint8_t>(s_kritikSayfa.baytlar[0]);
        yasakYazmayiDene(Kilitlenme::YAZMA_KRITIK, 1U);
        yasakYazmayiDene(Kilitlenme::YAZMA_KOD, 2U);
        bekle((std::to_integer<uint8_t>(s_kodSayfasi.baytlar[0]) == onceKod) &&
                  (std::to_integer<uint8_t>(s_kritikSayfa.baytlar[0]) == onceKritik),
              "Yasak yazmalar bellegi degistirmedi");
        kilitliYazmalariDene();
        bekle(s_ihlal == 2U, "Kilitle yazan kod kurtarmadan sonra da engellenmiyor");
        engellenmeyenYazmayiDene();
        bekle(!s_denetleyici.bellekIhlaliOldu(xTaskGetHandle("Izlenmeyen"), {0U, 0U}),
              "Izlenmeyen gorevin ihlalinde reset isteniyor");
        loguDenetle();
        rtos_test::programiBitir();
    }

    // Güç biriminin ve enjektörün her yazması buradan geçer.
    static void kilitliYazmalariDene()
    {
        const uint32_t once = s_ihlal;
        s_guc.guneseAl(false);
        const bool olculdu = s_guc.olc(1000U) == Sonuc::BASARILI;
        s_guc.faydaliYukuAc(false);
        s_guc.sinirla(GucModu::DUSUK_GUC);
        s_guc.uygula(kararVer(s_guc.girdi()));
        bekle(olculdu && (s_guc.mod() == GucModu::DUSUK_GUC) && !s_guc.durum().guneste &&
                  !s_guc.faydaliYukAcikMi(),
              "Guc birimi korunan bellekte calisiyor");
        static_cast<void>(s_guc.yukKorumasi());
        for (uint32_t bit = 0U; bit < s_kritikDegiskenler.bitSayisi(); ++bit)
        {
            static_cast<void>(s_kritikDegiskenler.cevir(bit, 1U));
            static_cast<void>(s_guc.durum()); // Okuma bozuk kopyayı onarır, bu da bir yazmadır.
            static_cast<void>(s_guc.girdi());
            static_cast<void>(s_guc.faydaliYukAcikMi());
        }
        bekle(s_ihlal == once, "Kilit altindaki hicbir yazma engellenmedi");
        s_guc.guneseAl(true);
        s_guc.faydaliYukuAc(true);
        s_guc.sinirla(GucModu::NORMAL);
    }

    static void yasakYazmayiDene(Kilitlenme tur, uint32_t kacinci)
    {
        const uint32_t besleme = s_watchdog.beslemeSayisi;
        s_nokta.iste(tur);
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle((s_ihlal == kacinci) && (s_devamEden == 0U), "Yasak yazma bir kez denendi ve durduruldu");
        bekle((s_hedef.baslatma == (kacinci + 1U)) && (s_izlenmeyen.baslatma == 1U),
              "Yalnizca ihlal eden gorev yeniden baslatildi");
        const uint32_t tur2 = s_hedef.tur;
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle(s_hedef.tur > tur2, "Gorev kurtarmadan sonra calismayi surduruyor");
        bekle(s_watchdog.beslemeSayisi > besleme, "Watchdog beslenmeye devam ediyor");
    }

    static void engellenmeyenYazmayiDene()
    {
        const uint32_t tur = s_izlenmeyen.tur;
        s_korumasizNokta.iste(Kilitlenme::YAZMA_KRITIK);
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle(gecisSayisi(s_uart.metin(), "yasak yazma engellenmedi") == 1U,
              "Durdurulmayan yazma log'a yazildi");
        bekle(s_izlenmeyen.tur > (tur + 2U), "Durdurulmayan yazmadan sonra gorev suruyor");
    }

    static void loguDenetle()
    {
        const std::string log = s_uart.metin();
        std::printf("--- log ---\n%s-----------\n", log.c_str());
        kupuydu::SatirYazici satir;
        satir.metin("[denetim] Hedef korunan bellege eristi, adres ")
            .onaltilik(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&s_kritikSayfa)))
            .metin(", komut 0x");
        bekle(gecisSayisi(log, std::string(satir.veri(), satir.uzunluk())) == 1U,
              "Erisilen adres log'a dogru yazildi");
        bekle(gecisSayisi(log, "Hedef korunan bellege eristi") == 2U, "Iki ihlal log'a yazildi");
        bekle(gecisSayisi(log, "Hedef gorevi yeniden baslatildi") == 2U, "Iki kurtarma log'a yazildi");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    constexpr ULONG ILK_SIRADA = 1U;
    bekle(AddVectoredExceptionHandler(ILK_SIRADA, &ihlaliIsle) != nullptr, "Hata isleyicisi kuruldu");
    s_kritikKoruma.kapat();
    s_kodKorumasi.kapat();
    s_log.kuyruguKur();
    bekle(s_denetleyici.izle(s_hedef, ZAMAN_ASIMI_MS) == Sonuc::BASARILI, "Hedef gorev izleniyor");
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_hedef.baslat() == Sonuc::BASARILI, "Hedef basladi");
    bekle(s_izlenmeyen.baslat() == Sonuc::BASARILI, "Izlenmeyen gorev basladi");
    bekle(s_denetleyici.baslat() == Sonuc::BASARILI, "Denetleyici basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
