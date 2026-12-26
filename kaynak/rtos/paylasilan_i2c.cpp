/**
 * @file    paylasilan_i2c.cpp
 * @brief   PaylasilanI2c sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/paylasilan_i2c.hpp
 */
#include "rtos/paylasilan_i2c.hpp"

namespace kupuydu::rtos
{

Sonuc PaylasilanI2c::oku(uint8_t adres, uint8_t registerNo, uint8_t* veri, uint32_t uzunluk) noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.oku(adres, registerNo, veri, uzunluk)) : alma;
}

Sonuc PaylasilanI2c::yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.yaz(adres, registerNo, veri, uzunluk)) : alma;
}

Sonuc PaylasilanI2c::kurtar() noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.kurtar()) : alma;
}

Sonuc PaylasilanI2c::hattiAl() noexcept
{
    switch (m_sahiplik.al(EN_COK_BEKLEME_MS))
    {
    case KaynakSahipligi::Durum::ALINDI:
        return Sonuc::BASARILI;
    case KaynakSahipligi::Durum::YARIM_KALMIS:
    {
        const Sonuc kurtarma = m_hat.kurtar();
        return (kurtarma == Sonuc::BASARILI) ? kurtarma : hattiBirak(kurtarma);
    }
    default:
        return Sonuc::ZAMAN_ASIMI;
    }
}

Sonuc PaylasilanI2c::hattiBirak(Sonuc sonuc) noexcept
{
    if (sonuc == Sonuc::ZAMAN_ASIMI)
    {
        // Kurtarma da başarısız olursa sonraki aktarım yine ZAMAN_ASIMI alır ve burası yeniden denenir.
        static_cast<void>(m_hat.kurtar());
    }
    m_sahiplik.birak();
    return sonuc;
}

} // namespace kupuydu::rtos
