/**
 * @file    rtos_test_ortak.hpp
 * @brief   FreeRTOS senaryolarının ortak parçaları: sahte donanım, sonuç yazımı ve program çıkışı.
 */
#pragma once

#include "driver/i_watchdog.hpp"
#include "driver/i_yedek_bellek.hpp"
#include "ortak/sonuc.hpp"
#include "platform/masaustu/sahte_uart.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <windows.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace rtos_test
{

using kupuydu::masaustu::SahteUart;

class SahteWatchdog final : public kupuydu::driver::IWatchdog
{
  public:
    void besle() noexcept override { beslemeSayisi.fetch_add(1U); }

    std::atomic<uint32_t> beslemeSayisi{0U};
};

class SahteYedekBellek final : public kupuydu::driver::IYedekBellek
{
  public:
    uint32_t oku(uint32_t sira) const noexcept override { return m_kelimeler[sira]; }
    void yaz(uint32_t sira, uint32_t deger) noexcept override { m_kelimeler[sira] = deger; }

  private:
    std::array<std::atomic<uint32_t>, KELIME_SAYISI> m_kelimeler{};
};

// FreeRTOS'un Windows uyarlaması 1 ms'lik tik için sistemden hassas zamanlayıcı ister. Windows 11, penceresi
// görünmeyen programda bu isteği yok sayabilir; tik 15 ms'ye uzar ve senaryo zaman aşımına uğrar. Program
// başlarken bu kısıtlamadan çıkılır. Çıkılamazsa senaryo yine çalışır, yalnızca yavaşlayabilir.
inline const bool s_hassasZaman = []
{
    PROCESS_POWER_THROTTLING_STATE durum{};
    durum.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    durum.ControlMask =
        PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION | PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    durum.StateMask = 0U; // Denetlenen iki kısıtlama da kapalı.
    return SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &durum, sizeof(durum)) != 0;
}();

inline uint32_t s_basarisiz = 0U;

inline void bekle(bool kosul, const char* aciklama)
{
    std::printf("%s: %s\n", kosul ? "GECTI" : "KALDI", aciklama);
    std::fflush(stdout); // Senaryo takılır ve durdurulursa nerede kaldığı görülsün.
    s_basarisiz += kosul ? 0U : 1U;
}

inline uint32_t gecisSayisi(const std::string& metin, const std::string& aranan)
{
    uint32_t sayi = 0U;
    for (std::size_t yer = metin.find(aranan); yer != std::string::npos; yer = metin.find(aranan, yer + 1U))
    {
        ++sayi;
    }
    return sayi;
}

[[noreturn]] inline void programiBitir()
{
    std::fflush(stdout);
    // exit() değil: o, diğer görevlerin iş parçacıkları çalışırken statik nesneleri yıkardı.
    std::_Exit((s_basarisiz == 0U) ? EXIT_SUCCESS : EXIT_FAILURE);
}

// Yığın taşması bekleyen senaryo kendi işleyicisini verir. Ötekilerde taşma testin hatasıdır.
using TasmaIsleyici = void (*)(TaskHandle_t) noexcept;
inline TasmaIsleyici s_tasmaIsleyici = nullptr;

} // namespace rtos_test

// Başlık her senaryo programında tek bir .cpp tarafından içerilir; tanım bu yüzden burada durabilir.
extern "C" void freertosDogrulamaHatasi(const char* dosya, uint32_t satir)
{
    std::printf("configASSERT %s:%u\n", dosya, static_cast<unsigned>(satir));
    rtos_test::bekle(false, "FreeRTOS kendi denetiminde hata buldu");
    rtos_test::programiBitir();
}

extern "C" void vApplicationStackOverflowHook(TaskHandle_t task, char* taskAdi)
{
    if (rtos_test::s_tasmaIsleyici != nullptr)
    {
        rtos_test::s_tasmaIsleyici(task);
        return;
    }
    std::printf("yigin tasmasi: %s\n", taskAdi);
    rtos_test::bekle(false, "Hicbir gorev yiginini tasirmadi");
    rtos_test::programiBitir();
}
