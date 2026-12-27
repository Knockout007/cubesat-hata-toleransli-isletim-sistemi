/**
 * @file    ecc_bellek.cpp
 * @brief   EccBellek sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/ecc_bellek.hpp
 */
#include "hata_tolerans/ecc_bellek.hpp"

#include "hata_tolerans/koruma.hpp"

namespace kupuydu::hata_tolerans
{

EccBellek::EccBellek(KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept
    : m_bolge(bolge), m_kelimeSayisi((bolge != nullptr) ? kelimeSayisi : 0U), m_kilit(kilit)
{
}

Sonuc EccBellek::yaz(uint32_t sira, uint32_t veri) noexcept
{
    if (sira >= m_kelimeSayisi)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    const KodKelimesi kelime = koruma::ECC
                                   ? HammingSecded::kodla(veri)
                                   : KodKelimesi{veri, 0U}; // Kilit dışında: kesmeler daha kısa bekler.
    const KilitKoruyucu koruyucu(m_kilit);
    m_bolge[sira] = kelime;
    return Sonuc::BASARILI;
}

Sonuc EccBellek::oku(uint32_t sira, uint32_t& veri) noexcept
{
    if (sira >= m_kelimeSayisi)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    const KilitKoruyucu koruyucu(m_kilit);
    const Sonuc sonuc = koruma::ECC ? HammingSecded::onar(m_bolge[sira]) : Sonuc::BASARILI;
    if (kullanilabilirMi(sonuc))
    {
        veri = m_bolge[sira].veri;
    }
    return sonuc;
}

} // namespace kupuydu::hata_tolerans
