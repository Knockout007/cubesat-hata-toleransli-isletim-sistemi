/**
 * @file    korunan_bellek_kilidi.hpp
 * @brief   Kilitliyken korunan belleği yazmaya açan, bırakılınca yeniden kapatan kilit.
 *
 * @details Kritik verinin sahibi olan sınıf değişmez: verisini zaten kilit altında yazıyordu, ona bu kilit
 * verilir. Kilidi almadan yazan kod (bozuk pointer, taşan dizi) bellek koruma hatasına düşer (K-052).
 *
 * @gereksinim G-02
 * @bagimlilik ortak/kilit.hpp, driver/i_yazma_korumasi.hpp
 */
#pragma once

#include "driver/i_yazma_korumasi.hpp"
#include "ortak/kilit.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

class KorunanBellekKilidi final : public IKilit
{
  public:
    // kilit: araya başka görevin girmesini önler. Bellek yalnızca o kilit tutulurken açıktır.
    KorunanBellekKilidi(IKilit& kilit, const driver::IYazmaKorumasi& koruma) noexcept
        : m_kilit(kilit), m_koruma(koruma)
    {
    }

    KorunanBellekKilidi(const KorunanBellekKilidi&) = delete;
    KorunanBellekKilidi& operator=(const KorunanBellekKilidi&) = delete;

    void kilitle() noexcept override
    {
        m_kilit.kilitle();
        if (m_derinlik == 0U)
        {
            m_koruma.ac();
        }
        ++m_derinlik;
    }

    // İç içe kilitlemede bellek ancak en dıştaki kilit bırakılınca kapanır.
    void birak() noexcept override
    {
        --m_derinlik;
        if (m_derinlik == 0U)
        {
            m_koruma.kapat();
        }
        m_kilit.birak();
    }

  private:
    IKilit& m_kilit;
    const driver::IYazmaKorumasi& m_koruma;
    uint32_t m_derinlik = 0U; // Yalnızca m_kilit tutulurken değişir.
};

} // namespace kupuydu::hata_tolerans
