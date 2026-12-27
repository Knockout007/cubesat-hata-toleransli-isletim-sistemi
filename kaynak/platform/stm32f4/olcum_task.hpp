/**
 * @file    olcum_task.hpp
 * @brief   D6: koruma işlemlerinin çevrim sayısını ve görev başına işlemci süresini log'a yazan görev.
 *
 * @details Yalnızca ölçüm derlemesinde vardır (KUPUYDU_OLCUM). Önce her işlem 1.000 kez ölçülür. Sonra 30
 *          saniyelik pencerelerde her görevin işlemciyi ne kadar kullandığı sayılır. Bütün sonuçlar her pencereden
 *          sonra yeniden yazılır: bilgisayar karta sonradan bağlansa da hepsini alır.
 *
 *          Görev watchdog ile izlenmez; susarsa yalnızca ölçüm eksik kalır.
 *
 * @gereksinim G-02, G-03, G-07, G-08
 * @bagimlilik olcum/istatistik.hpp, hata_tolerans/bellek_tarayici.hpp, rtos/log_task.hpp, FreeRTOS, CMSIS
 *          (DWT)
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "olcum/istatistik.hpp"
#include "ortak/kilit.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace kupuydu::stm32f4
{

class OlcumTask final : public rtos::Task
{
  public:
    static constexpr uint32_t TEKRAR = 1000U;
    static constexpr uint32_t PENCERE_MS = 30'000U;

    // bolge: taranması ölçülecek ECC bölgesi. kilit, bölgeyi kullanan öteki görevlerinkiyle aynı olmalıdır.
    template <std::size_t KELIME>
    OlcumTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, rtos::LogTask& log,
              hata_tolerans::KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept
        : Task("Olcum", oncelik, yigin), m_log(log), m_bolge(bolge), m_kelimeSayisi(kelimeSayisi),
          m_kilit(kilit)
    {
    }

  private:
    static constexpr uint32_t EN_COK_TASK = 16U;

    struct Islem
    {
        const char* ad;
        olcum::Istatistik cevrim;
    };

    struct Goruntu
    {
        std::array<TaskStatus_t, EN_COK_TASK> tasklar;
        uint32_t adet;
        uint32_t zamanUs;
    };

    void calis() noexcept override;
    void islemleriOlc() noexcept;
    void islemleriYaz() noexcept;
    void yukuYaz() noexcept;
    void yaz(const SatirYazici& satir) noexcept;
    static void goruntuAl(Goruntu& goruntu) noexcept;

    rtos::LogTask& m_log;
    hata_tolerans::KodKelimesi* const m_bolge;
    const uint32_t m_kelimeSayisi;
    IKilit& m_kilit;
    std::array<Islem, 8U> m_islemler{};
    // Yığına sığmayacak kadar büyükler.
    Goruntu m_once{};
    Goruntu m_sonra{};
};

} // namespace kupuydu::stm32f4
