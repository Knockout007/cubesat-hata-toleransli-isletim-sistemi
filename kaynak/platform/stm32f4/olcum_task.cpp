/**
 * @file    olcum_task.cpp
 * @brief   OlcumTask uygulaması.
 *
 * @gereksinim G-02, G-03, G-07, G-08
 * @bagimlilik platform/stm32f4/olcum_task.hpp, guvenlik/guvenli_kanal.hpp, telemetri/paket.hpp
 */
#include "platform/stm32f4/olcum_task.hpp"

#include "guvenlik/guvenli_kanal.hpp"
#include "hata_tolerans/bellek_tarayici.hpp"
#include "hata_tolerans/koruma.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "ortak/satir_yazici.hpp"
#include "telemetri/paket.hpp"

#include "main.h"

namespace kupuydu::stm32f4
{

namespace
{

using hata_tolerans::BellekTarayici;
using hata_tolerans::HammingSecded;
using hata_tolerans::KodKelimesi;
using hata_tolerans::TmrDegisken;
using olcum::Istatistik;

constexpr uint32_t ACILIS_BEKLEMESI_MS = 5'000U; // Açılışın yükü ölçüme karışmasın.
constexpr uint32_t SATIR_ARASI_MS = 50U;         // Log kuyruğu dolup satır atılmasın.

// Derleyici, ölçülen işi çevrim sayacının okunduğu iki noktanın dışına taşıyamaz.
void derleyiciyiDurdur() noexcept
{
    __asm__ volatile("" : : : "memory");
}

void cevrimSayaciniAc() noexcept
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// Kesmeler ölçüm süresince kapalıdır; yoksa araya giren görevlerin süresi de sayılırdı.
template <typename Is> [[gnu::noinline]] Istatistik olc(Is is) noexcept
{
    Istatistik cevrim;
    for (uint32_t i = 0U; i < OlcumTask::TEKRAR; ++i)
    {
        const uint32_t oncekiMaske = __get_PRIMASK();
        __disable_irq();
        const uint32_t bas = DWT->CYCCNT;
        derleyiciyiDurdur();
        is();
        derleyiciyiDurdur();
        const uint32_t son = DWT->CYCCNT;
        __set_PRIMASK(oncekiMaske);
        cevrim.ekle(son - bas);
    }
    return cevrim;
}

} // namespace

void OlcumTask::calis() noexcept
{
    cevrimSayaciniAc();
    vTaskDelay(pdMS_TO_TICKS(ACILIS_BEKLEMESI_MS));
    islemleriOlc();
    for (;;)
    {
        // Log'a yazma pencerenin dışında kalır, ölçülen yükü artırmaz.
        goruntuAl(m_once);
        vTaskDelay(pdMS_TO_TICKS(PENCERE_MS));
        goruntuAl(m_sonra);
        islemleriYaz();
        yukuYaz();
    }
}

void OlcumTask::islemleriOlc() noexcept
{
    const uint32_t veri = m_bolge[0].veri; // Derleyicinin önceden bilemeyeceği bir değer.
    TmrDegisken<uint32_t> degisken(veri);
    KodKelimesi kelime = HammingSecded::kodla(veri);
    uint32_t cikti = 0U;
    BellekTarayici tarayici(m_bolge, m_kelimeSayisi, m_kilit);

    // Gerçek anahtar kullanılmaz: aynı nonce ile ikinci kez şifrelemek onun güvenliğini bozardı.
    static constexpr guvenlik::Anahtar DENEME_ANAHTARI{};
    const guvenlik::GuvenliKanal kanal(DENEME_ANAHTARI);
    const std::array<uint8_t, telemetri::BASLIK_BOYU> baslik{};
    std::array<uint8_t, telemetri::EN_UZUN_YUK> metin{};
    std::array<uint8_t, telemetri::EN_UZUN_YUK> sifreli{};
    guvenlik::Etiket etiket{};
    const guvenlik::Nonce nonce{};
    const guvenlik::Dilim baslikDilimi{baslik.data(), static_cast<uint32_t>(baslik.size())};

    m_islemler = {{
        // Ölçümün kendi maliyeti; bilgisayar ötekilerden çıkarır.
        {"bos", olc([] {})},
        {"tmr_yaz", olc([&] { degisken.yaz(veri); })},
        {"tmr_oku", olc([&] { static_cast<void>(degisken.oku(cikti)); })},
        {"ecc_kodla", olc([&] { kelime = HammingSecded::kodla(veri); })},
        {"ecc_coz", olc([&] { static_cast<void>(HammingSecded::coz(kelime, cikti)); })},
        {"ecc_tara", olc([&] { static_cast<void>(tarayici.adim(m_kelimeSayisi)); })},
        {"aes_sifrele", olc(
                            [&]
                            {
                                static_cast<void>(kanal.sifrele(
                                    nonce, baslikDilimi, {metin.data(), static_cast<uint32_t>(metin.size())},
                                    sifreli.data(), etiket));
                            })},
        {"aes_coz", olc(
                        [&]
                        {
                            static_cast<void>(kanal.coz(
                                nonce, baslikDilimi, {sifreli.data(), static_cast<uint32_t>(sifreli.size())},
                                etiket, metin.data()));
                        })},
    }};
}

void OlcumTask::islemleriYaz() noexcept
{
    namespace koruma = hata_tolerans::koruma;
    yaz(SatirYazici()
            .metin("[olcum] tmr ")
            .sayi(koruma::TMR ? 1U : 0U)
            .metin(", ecc ")
            .sayi(koruma::ECC ? 1U : 0U)
            .metin(", watchdog ")
            .sayi(koruma::YAZILIM_WATCHDOG ? 1U : 0U)
            .metin(", saat ")
            .sayi(SystemCoreClock)
            .metin(" Hz, bolge ")
            .sayi(m_kelimeSayisi)
            .metin(" kelime"));
    for (const Islem& islem : m_islemler)
    {
        yaz(SatirYazici()
                .metin("[cevrim] ")
                .metin(islem.ad)
                .metin(" adet ")
                .sayi(islem.cevrim.adet())
                .metin(", ortalama ")
                .ondaBirlik(islem.cevrim.ortalamaOndaBir())
                .metin(", std ")
                .ondaBirlik(islem.cevrim.standartSapmaOndaBir())
                .metin(", en az ")
                .sayi(islem.cevrim.enAz())
                .metin(", en cok ")
                .sayi(islem.cevrim.enCok()));
    }
}

void OlcumTask::yukuYaz() noexcept
{
    // Sayaç 71 dakikada bir başa döner, fark yine doğru çıkar.
    yaz(SatirYazici()
            .metin("[yuk] pencere ")
            .sayi(m_sonra.zamanUs - m_once.zamanUs)
            .metin(" us, task ")
            .sayi(m_sonra.adet));
    for (uint32_t i = 0U; i < m_sonra.adet; ++i)
    {
        const TaskStatus_t& son = m_sonra.tasklar[i];
        uint32_t bas = 0U; // Pencere içinde başlamış görev.
        for (uint32_t j = 0U; j < m_once.adet; ++j)
        {
            if (m_once.tasklar[j].xTaskNumber == son.xTaskNumber)
            {
                bas = m_once.tasklar[j].ulRunTimeCounter;
            }
        }
        yaz(SatirYazici()
                .metin("[yuk] ")
                .metin(son.pcTaskName)
                .metin(" ")
                .sayi(son.ulRunTimeCounter - bas)
                .metin(" us"));
    }
}

void OlcumTask::yaz(const SatirYazici& satir) noexcept
{
    static_cast<void>(m_log.yaz(satir));
    vTaskDelay(pdMS_TO_TICKS(SATIR_ARASI_MS));
}

void OlcumTask::goruntuAl(Goruntu& goruntu) noexcept
{
    configRUN_TIME_COUNTER_TYPE zaman = 0U;
    goruntu.adet = uxTaskGetSystemState(goruntu.tasklar.data(), EN_COK_TASK, &zaman);
    goruntu.zamanUs = zaman;
}

} // namespace kupuydu::stm32f4
