/**
 * @file    rastgele_uretec.cpp
 * @brief   RastgeleUretec sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/masaustu/rastgele_uretec.hpp
 */
#include "platform/masaustu/rastgele_uretec.hpp"

#include "ortak/dogrula.hpp"

#include <cmath>

namespace kupuydu::masaustu
{

namespace
{

// SplitMix64: ardışık seed ve akış numaralarını birbirine benzemeyen başlangıç değerlerine dağıtır.
uint64_t karistir(uint64_t deger)
{
    deger += 0x9E3779B97F4A7C15ULL;
    deger = (deger ^ (deger >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    deger = (deger ^ (deger >> 27U)) * 0x94D049BB133111EBULL;
    return deger ^ (deger >> 31U);
}

} // namespace

RastgeleUretec::RastgeleUretec(uint64_t seed, uint64_t akis) : m_motor(karistir(karistir(seed) ^ akis)) {}

uint32_t RastgeleUretec::kelime()
{
    return static_cast<uint32_t>(m_motor() >> 32U);
}

uint32_t RastgeleUretec::tamsayi(uint32_t sinir)
{
    KUPUYDU_DOGRULA(sinir > 0U);

    // 2^32, sinir'a tam bölünmüyorsa artan değerler atılır; yoksa küçük sayılar biraz daha sık çıkardı.
    const uint32_t atilacak = (0U - sinir) % sinir;
    uint32_t deger = kelime();
    while (deger < atilacak)
    {
        deger = kelime();
    }
    return deger % sinir;
}

double RastgeleUretec::ustelAralik()
{
    constexpr double IKI_UZERI_EKSI_53 = 1.0 / 9007199254740992.0;
    const double birimAralikta = static_cast<double>(m_motor() >> 11U) * IKI_UZERI_EKSI_53;
    return -std::log1p(-birimAralikta);
}

uint32_t RastgeleUretec::poisson(double ortalama)
{
    // Üstel aralıklarla gelen olaylardan "ortalama" kadar süreye sığanlar sayılır.
    uint32_t olay = 0U;
    double gecen = ustelAralik();
    while (gecen < ortalama)
    {
        ++olay;
        gecen += ustelAralik();
    }
    return olay;
}

} // namespace kupuydu::masaustu
