/**
 * @file    bellek_tarayici.cpp
 * @brief   BellekTarayici sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/bellek_tarayici.hpp, ortak/dogrula.hpp
 */
#include "hata_tolerans/bellek_tarayici.hpp"

#include "ortak/dogrula.hpp"

namespace kupuydu::hata_tolerans
{

BellekTarayici::BellekTarayici(KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept
    : m_bolge(bolge), m_kelimeSayisi((bolge != nullptr) ? kelimeSayisi : 0U), m_kilit(kilit)
{
    KUPUYDU_DOGRULA(m_kelimeSayisi > 0U);
}

Sonuc BellekTarayici::adim(uint32_t adet) noexcept
{
    if (m_kelimeSayisi == 0U)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }

    const uint32_t taranacak = (adet < m_kelimeSayisi) ? adet : m_kelimeSayisi;
    Sonuc enKotu = Sonuc::BASARILI;
    for (uint32_t i = 0U; i < taranacak; ++i)
    {
        const Sonuc sonuc = siradakiniTara();
        if ((sonuc == Sonuc::DUZELTILEMEDI) || (enKotu == Sonuc::BASARILI))
        {
            enKotu = sonuc;
        }
    }
    return enKotu;
}

Sonuc BellekTarayici::sonBozukKelime(uint32_t& sira) const noexcept
{
    if (!m_bozukBulundu)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    sira = m_sonBozukSira;
    return Sonuc::BASARILI;
}

Sonuc BellekTarayici::siradakiniTara() noexcept
{
    // Sıra numarası da RAM'dedir ve bozulabilir. Denetlenmezse tarayıcı bölge dışına yazardı.
    if (m_siradaki >= m_kelimeSayisi)
    {
        m_siradaki = 0U;
        m_buTurdakiBozuk = 0U;
    }

    const Sonuc sonuc = kilitliOnar(m_bolge[m_siradaki]);
    if (sonuc == Sonuc::DUZELTILDI)
    {
        ++m_duzeltilenSayisi;
    }
    else if (sonuc == Sonuc::DUZELTILEMEDI)
    {
        ++m_buTurdakiBozuk;
        m_sonBozukSira = m_siradaki;
        m_bozukBulundu = true;
    }
    ilerle();
    return sonuc;
}

Sonuc BellekTarayici::kilitliOnar(KodKelimesi& kelime) noexcept
{
    const KilitKoruyucu koruyucu(m_kilit);
    return HammingSecded::onar(kelime);
}

void BellekTarayici::ilerle() noexcept
{
    ++m_siradaki;
    if (m_siradaki == m_kelimeSayisi)
    {
        m_siradaki = 0U;
        ++m_turSayisi;
        m_sonTurdakiBozuk = m_buTurdakiBozuk;
        m_buTurdakiBozuk = 0U;
    }
}

} // namespace kupuydu::hata_tolerans
