/**
 * @file    donem_defteri.cpp
 * @brief   DonemDefteri sınıfının gerçeklemesi.
 *
 * @bagimlilik guvenlik/donem_defteri.hpp
 */
#include "guvenlik/donem_defteri.hpp"

#include "ortak/bit_islemleri.hpp"

namespace kupuydu::guvenlik
{

Sonuc DonemDefteri::yeniDonem(uint32_t& donem) noexcept
{
    // Sondan başa aranır: aradaki bir işaret bozulsa bile kullanılmış numaralara geri dönülmez.
    uint32_t kullanilan = m_bellek.kelimeSayisi();
    while ((kullanilan > 0U) && !isaretliMi(kullanilan - 1U))
    {
        --kullanilan;
    }
    if (kullanilan >= m_bellek.kelimeSayisi())
    {
        return Sonuc::DOLU;
    }
    // İşaret geri okunmadan numara verilmez: yazılamayan numarayı sonraki açılış da kullanırdı.
    if ((m_bellek.isaretle(kullanilan) != Sonuc::BASARILI) || !isaretliMi(kullanilan))
    {
        return Sonuc::DONANIM_HATASI;
    }
    donem = kullanilan + 1U;
    return Sonuc::BASARILI;
}

bool DonemDefteri::isaretliMi(uint32_t sira) const noexcept
{
    const uint32_t kelime = m_bellek.oku(sira);
    // Defterin çoğu boştur; bitleri tek tek saymak açılışı uzatırdı.
    return (kelime != driver::IIsaretBellegi::BOS_KELIME) &&
           (bitSayisi(kelime) < (bitGenisligi<uint32_t>() / 2U));
}

} // namespace kupuydu::guvenlik
