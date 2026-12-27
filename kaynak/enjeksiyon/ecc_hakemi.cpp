/**
 * @file    ecc_hakemi.cpp
 * @brief   EccHakemi sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/ecc_hakemi.hpp
 */
#include "enjeksiyon/ecc_hakemi.hpp"

#include "hata_tolerans/koruma.hpp"
#include "ortak/sonuc.hpp"

namespace kupuydu::enjeksiyon
{

void EccHakemi::denetle() noexcept
{
    using hata_tolerans::HammingSecded;
    for (uint32_t sira = 0U; sira < m_kelimeSayisi; ++sira)
    {
        const uint32_t dogru = m_kaynak(sira);
        const KilitKoruyucu koruyucu(m_kilit);
        hata_tolerans::KodKelimesi& kelime = m_bolge[sira];
        uint32_t okunan = kelime.veri;
        const Sonuc sonuc = hata_tolerans::koruma::ECC ? HammingSecded::coz(kelime, okunan) : Sonuc::BASARILI;
        // DUZELTILEMEDI sessiz değildir: sistem hatayı bilir, tarama kelimeyi yeniden yazar.
        if (kullanilabilirMi(sonuc) && (okunan != dogru))
        {
            ++m_sdc;
            kelime = HammingSecded::kodla(dogru);
        }
    }
}

} // namespace kupuydu::enjeksiyon
