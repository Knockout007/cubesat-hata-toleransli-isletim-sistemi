/**
 * @file    latch_up_taklidi.cpp
 * @brief   LatchUpTaklidi sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/latch_up_taklidi.hpp
 */
#include "enjeksiyon/latch_up_taklidi.hpp"

namespace kupuydu::enjeksiyon
{

bool LatchUpTaklidi::baslat(uint32_t kanal) noexcept
{
    if ((kanal >= KANAL_SAYISI) || !acikMi(kanal))
    {
        return false;
    }
    m_kilitli[kanal].store(true);
    return true;
}

Sonuc LatchUpTaklidi::oku(uint32_t kanal, driver::GucOlcumu& cikti) noexcept
{
    const Sonuc sonuc = m_sensor.oku(kanal, cikti);
    if ((kanal >= KANAL_SAYISI) || !m_kilitli[kanal].load())
    {
        return sonuc;
    }
    if (!acikMi(kanal))
    {
        m_kilitli[kanal].store(false); // Güç kesildi, latch-up geçti.
    }
    else if (sonuc == Sonuc::BASARILI)
    {
        cikti.akimUa += EK_AKIM_UA;
    }
    return sonuc;
}

} // namespace kupuydu::enjeksiyon
