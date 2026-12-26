/**
 * @file    paylasilan_uart.cpp
 * @brief   PaylasilanUart sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/paylasilan_uart.hpp
 */
#include "rtos/paylasilan_uart.hpp"

namespace kupuydu::rtos
{

Sonuc PaylasilanUart::gonder(const uint8_t* veri, uint32_t uzunluk) noexcept
{
    if (!portuAl())
    {
        return Sonuc::ZAMAN_ASIMI;
    }
    const Sonuc sonuc = m_uart.gonder(veri, uzunluk);
    m_sahiplik.birak();
    return sonuc;
}

void PaylasilanUart::gondermeyiKurtar() noexcept
{
    if (portuAl())
    {
        m_uart.gondermeyiKurtar();
        m_sahiplik.birak();
    }
}

bool PaylasilanUart::portuAl() noexcept
{
    const KaynakSahipligi::Durum durum = m_sahiplik.al(EN_COK_BEKLEME_MS);
    if (durum == KaynakSahipligi::Durum::YARIM_KALMIS)
    {
        m_uart.gondermeyiKurtar();
    }
    return durum != KaynakSahipligi::Durum::ZAMAN_ASIMI;
}

} // namespace kupuydu::rtos
