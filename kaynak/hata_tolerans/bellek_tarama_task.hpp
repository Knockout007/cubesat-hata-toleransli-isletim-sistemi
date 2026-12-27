/**
 * @file    bellek_tarama_task.hpp
 * @brief   ECC'li belleği 10 saniyede bir baştan sona tarayan görev (scrubbing).
 *
 * @details Aralığın gerekçesi K-017'de. Tarama küçük adımlara bölünür; görev her turda birkaç kelimeye bakar.
 *          Tek bit hatalarını tarayıcı düzeltir. Kurtarılamayan kelimeyi bu görev, verinin kaynağından
 *          yeniden yazar; yoksa kelime sonsuza dek bozuk kalırdı.
 *
 * @gereksinim G-03
 * @bagimlilik hata_tolerans/bellek_tarayici.hpp, hata_tolerans/ecc_bellek.hpp, rtos/task.hpp,
 *          rtos/log_task.hpp
 */
#pragma once

#include "hata_tolerans/bellek_tarayici.hpp"
#include "hata_tolerans/ecc_bellek.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace kupuydu::hata_tolerans
{

class BellekTaramaTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 100U;
    static constexpr uint32_t TARAMA_ARALIGI_MS = 10'000U; // K-017

    // Bir kelimenin doğru değerini verir. Tarayıcı bunu bilemez, verinin sahibi bilir.
    using VeriKaynagi = uint32_t (*)(uint32_t sira) noexcept;

    template <std::size_t KELIME>
    BellekTaramaTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, BellekTarayici& tarayici,
                     EccBellek& bellek, VeriKaynagi kaynak, rtos::LogTask& log) noexcept
        : Task("BellekTarama", oncelik, yigin), m_tarayici(tarayici), m_bellek(bellek), m_kaynak(kaynak),
          m_log(log)
    {
    }

    // Belleği kaynaktan doldurur. Görev başlamadan önce bir kez çağrılır.
    void bellegiDoldur() noexcept;

    // Açılıştan beri kurtarılamayıp yeniden yazılan kelimeler.
    [[nodiscard]] uint32_t kayipSayisi() const noexcept { return m_kayip; }

  private:
    void calis() noexcept override;
    [[nodiscard]] bool adimAt() noexcept;
    void kaybiYenidenYaz() noexcept;

    BellekTarayici& m_tarayici;
    EccBellek& m_bellek;
    const VeriKaynagi m_kaynak;
    rtos::LogTask& m_log;
    std::atomic<uint32_t> m_kayip{0U};
};

} // namespace kupuydu::hata_tolerans
