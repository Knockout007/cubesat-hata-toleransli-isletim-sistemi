/**
 * @file    cobs.cpp
 * @brief   Cobs sınıfının gerçeklemesi.
 *
 * @bagimlilik telemetri/cobs.hpp
 */
#include "telemetri/cobs.hpp"

namespace kupuydu::telemetri
{

Sonuc Cobs::kodla(const uint8_t* veri, uint32_t uzunluk, uint8_t* cikti, uint32_t kapasite) noexcept
{
    if ((uzunluk > EN_UZUN_VERI) || (kapasite < (uzunluk + EK_BAYT)))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    uint32_t uzaklikYeri = 0U; // Sıradaki sıfırın uzaklığı buraya yazılacak.
    for (uint32_t i = 0U; i < uzunluk; ++i)
    {
        const uint32_t yer = i + EK_BAYT;
        cikti[yer] = veri[i];
        if (veri[i] == 0U)
        {
            cikti[uzaklikYeri] = static_cast<uint8_t>(yer - uzaklikYeri);
            uzaklikYeri = yer;
        }
    }
    cikti[uzaklikYeri] = static_cast<uint8_t>((uzunluk + EK_BAYT) - uzaklikYeri);
    return Sonuc::BASARILI;
}

Sonuc Cobs::coz(const uint8_t* kodlu, uint32_t uzunluk, uint8_t* cikti, uint32_t kapasite) noexcept
{
    if ((uzunluk < EK_BAYT) || (uzunluk > (EN_UZUN_VERI + EK_BAYT)) || (kapasite < (uzunluk - EK_BAYT)))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    uint32_t sonrakiSifir = kodlu[0];
    for (uint32_t yer = 0U; yer < uzunluk; ++yer)
    {
        if (kodlu[yer] == 0U)
        {
            return Sonuc::GECERSIZ_PARAMETRE;
        }
        if (yer == 0U)
        {
            continue;
        }
        const bool sifirYeri = (yer == sonrakiSifir);
        cikti[yer - EK_BAYT] = sifirYeri ? 0U : kodlu[yer];
        sonrakiSifir += sifirYeri ? kodlu[yer] : 0U;
    }
    // Son uzaklık tam verinin bitişini göstermelidir; göstermiyorsa bayt kaybolmuş veya bozulmuştur.
    return (sonrakiSifir == uzunluk) ? Sonuc::BASARILI : Sonuc::GECERSIZ_PARAMETRE;
}

} // namespace kupuydu::telemetri
