/**
 * @file    paylasilan_tmr.hpp
 * @brief   Birden çok görevin güvenle kullanabildiği TmrDegisken.
 *
 * @details TmrDegisken tek başına kilitleme yapmaz: yarım kalmış bir yaz() sırasında araya giren oku(), yeni
 *          değeri azınlık sanıp eskisiyle ezebilir. Bu sınıf her işlemi kilit altında yapar.
 *          Değişkeni tek görev kullanıyorsa TmrDegisken yeterlidir.
 *
 *          Sınırlama: "oku, değiştir, yaz" zinciri tek işlem sayılmaz. İki görev aynı değeri artırıyorsa
 *          zincirin tamamı tek bir göreve verilmelidir.
 *
 * @gereksinim G-02
 * @bagimlilik hata_tolerans/tmr_degisken.hpp, ortak/kilit.hpp
 */
#pragma once

#include "hata_tolerans/tmr_degisken.hpp"
#include "ortak/kilit.hpp"
#include "ortak/sonuc.hpp"

namespace kupuydu::enjeksiyon
{
class KritikDegiskenler; // Yalnızca deney derlemesinde kullanılır.
}

namespace kupuydu::hata_tolerans
{

template <typename T> class PaylasilanTmr
{
  public:
    PaylasilanTmr(const T& ilkDeger, IKilit& kilit) noexcept : m_degisken(ilkDeger), m_kilit(kilit) {}

    PaylasilanTmr(const PaylasilanTmr&) = delete;
    PaylasilanTmr& operator=(const PaylasilanTmr&) = delete;

    void yaz(const T& deger) noexcept
    {
        const KilitKoruyucu koruyucu(m_kilit);
        m_degisken.yaz(deger);
    }

    // Dönüş kodları TmrDegisken::oku() ile aynıdır.
    [[nodiscard]] Sonuc oku(T& cikti) noexcept
    {
        const KilitKoruyucu koruyucu(m_kilit);
        return m_degisken.oku(cikti);
    }

    [[nodiscard]] Sonuc onar() noexcept
    {
        const KilitKoruyucu koruyucu(m_kilit);
        return m_degisken.onar();
    }

  private:
    friend class enjeksiyon::KritikDegiskenler;

    TmrDegisken<T> m_degisken;
    IKilit& m_kilit;
};

} // namespace kupuydu::hata_tolerans
