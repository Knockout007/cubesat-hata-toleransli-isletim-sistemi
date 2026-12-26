/**
 * @file    nonce_sayaci.cpp
 * @brief   NonceSayaci sınıfının gerçeklemesi.
 *
 * @bagimlilik guvenlik/nonce_sayaci.hpp
 */
#include "guvenlik/nonce_sayaci.hpp"

#include <limits>

namespace kupuydu::guvenlik
{

Sonuc NonceSayaci::yeniDonem(uint32_t& donem) noexcept
{
    const Sonuc sonuc = m_defter.yeniDonem(donem);
    if (sonuc == Sonuc::BASARILI)
    {
        m_sonVerilen.yaz(static_cast<uint64_t>(donem) << PAKET_BIT);
    }
    return sonuc;
}

Sonuc NonceSayaci::donem(uint32_t& donem) noexcept
{
    uint64_t son = BASLAMADI;
    const Sonuc sonuc = m_sonVerilen.oku(son);
    if (!kullanilabilirMi(sonuc))
    {
        return sonuc;
    }
    if (son == BASLAMADI)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    donem = static_cast<uint32_t>(son >> PAKET_BIT);
    return sonuc;
}

Sonuc NonceSayaci::sonraki(uint64_t& sayac) noexcept
{
    uint64_t son = BASLAMADI;
    Sonuc sonuc = m_sonVerilen.oku(son);
    // Paket numarası taşarsa bir sonraki açılışın dönemine girilirdi.
    const bool donemBitti = static_cast<uint32_t>(son) == std::numeric_limits<uint32_t>::max();
    if (!kullanilabilirMi(sonuc) || (son == BASLAMADI) || donemBitti)
    {
        uint32_t donem = 0U;
        const Sonuc acma = yeniDonem(donem);
        if (acma != Sonuc::BASARILI)
        {
            return acma;
        }
        son = static_cast<uint64_t>(donem) << PAKET_BIT;
        sonuc = kullanilabilirMi(sonuc) ? sonuc : Sonuc::DUZELTILDI;
    }
    // Değer verilmeden önce kaydedilir: görev arada yeniden başlatılırsa numara atlanır, tekrarlanmaz.
    m_sonVerilen.yaz(son + 1U);
    sayac = son + 1U;
    return sonuc;
}

} // namespace kupuydu::guvenlik
