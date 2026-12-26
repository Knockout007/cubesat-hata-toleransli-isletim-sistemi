/**
 * @file    cerceve_ayirici.cpp
 * @brief   CerceveAyirici sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/haberlesme/cerceve_ayirici.hpp
 */
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"

namespace kupuydu::alt_sistemler
{

CerceveAyirici::Olay CerceveAyirici::ekle(uint8_t bayt) noexcept
{
    if (bayt == telemetri::CERCEVE_SINIRI)
    {
        // Arka arkaya sınır baytları boş çerçeve değildir: birinin sonu, ötekinin başıdır.
        const bool bos = !m_icinde || m_kodlu.bosMu();
        m_icinde = true;
        return bos ? Olay::YOK : cerceveyiBitir();
    }
    if (!m_icinde)
    {
        return Olay::METIN;
    }
    m_tasti = m_tasti || (m_kodlu.ekle(bayt) != Sonuc::BASARILI);
    return Olay::YOK;
}

bool CerceveAyirici::sifirla() noexcept
{
    const bool atildi = !m_kodlu.bosMu();
    m_kodlu.temizle();
    m_tasti = false;
    m_icinde = false;
    return atildi;
}

CerceveAyirici::Olay CerceveAyirici::cerceveyiBitir() noexcept
{
    const bool saglam =
        !m_tasti && (telemetri::cerceveCoz(m_kodlu.veri(), m_kodlu.boyut(), m_paket) == Sonuc::BASARILI);
    static_cast<void>(sifirla());
    m_icinde = !saglam;
    return saglam ? Olay::PAKET : Olay::BOZUK;
}

} // namespace kupuydu::alt_sistemler
