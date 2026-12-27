/**
 * @file    hakem_task.hpp
 * @brief   D9: sessiz veri bozulmalarını sayıp log'a yazan görev. Uçuş derlemesinde yoktur.
 *
 * @details Sayılar açılıştan beri toplamdır; bir log satırı kaybolsa da sonraki satır eksiği kapatır. Satırın
 *          başında programın hangi korumalarla ve optimizasyonla derlendiği yazar.
 *
 *          Görev watchdog ile izlenmez: susması deneyi eksik bırakır, uyduyu etkilemez.
 *
 * @gereksinim G-09
 * @bagimlilik enjeksiyon/ecc_hakemi.hpp, enjeksiyon/hata_hedefi.hpp, rtos/task.hpp, rtos/log_task.hpp
 */
#pragma once

#include "enjeksiyon/ecc_hakemi.hpp"
#include "enjeksiyon/hata_hedefi.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <cstddef>
#include <cstdint>

namespace kupuydu::enjeksiyon
{

class HakemTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;
    static constexpr uint32_t EN_COK_SESSIZLIK_TURU = 10U; // Değişiklik olmasa da bu kadar turda bir yazılır.

    template <std::size_t KELIME>
    HakemTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, EccHakemi& ecc,
              const KritikDegiskenler& tmr, rtos::LogTask& log) noexcept
        : Task("Hakem", oncelik, yigin), m_ecc(ecc), m_tmr(tmr), m_log(log)
    {
    }

  private:
    void calis() noexcept override;
    void yaz(uint32_t eccSdc, const TmrEtkisi& tmr) noexcept;

    EccHakemi& m_ecc;
    const KritikDegiskenler& m_tmr;
    rtos::LogTask& m_log;
};

} // namespace kupuydu::enjeksiyon
