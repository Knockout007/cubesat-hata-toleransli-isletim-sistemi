/**
 * @file    hata_hedefi.cpp
 * @brief   EccHedefi ve KritikDegiskenler sınıflarının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/hata_hedefi.hpp, alt_sistemler/guc/guc_yonetimi.hpp, ortak/bit_islemleri.hpp
 */
#include "enjeksiyon/hata_hedefi.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "ortak/bit_islemleri.hpp"

namespace kupuydu::enjeksiyon
{

namespace
{

constexpr uint32_t BAYT_BIT = 8U;

// adet bit, genişliği verilen kelimeye sığacak biçimde ilk bitin yerini kaydırır.
uint32_t sigdir(uint32_t bit, uint32_t adet, uint32_t genislik) noexcept
{
    return ((bit + adet) > genislik) ? (genislik - adet) : bit;
}

} // namespace

uint32_t EccHedefi::bitSayisi() const noexcept
{
    return m_kelimeSayisi * hata_tolerans::HammingSecded::KOD_BIT;
}

HataYeri EccHedefi::cevir(uint32_t sira, uint32_t adet) noexcept
{
    using hata_tolerans::HammingSecded;
    const HataYeri yer{sira / HammingSecded::KOD_BIT,
                       sigdir(sira % HammingSecded::KOD_BIT, adet, HammingSecded::KOD_BIT)};
    const KilitKoruyucu koruyucu(m_kilit);
    hata_tolerans::KodKelimesi& kelime = m_bolge[yer.kelime];
    for (uint32_t bit = yer.bit; bit < (yer.bit + adet); ++bit)
    {
        if (bit < HammingSecded::VERI_BIT)
        {
            kelime.veri = bitCevir(kelime.veri, bit);
        }
        else
        {
            kelime.kontrol = bitCevir(kelime.kontrol, bit - HammingSecded::VERI_BIT);
        }
    }
    return yer;
}

KritikDegiskenler::KritikDegiskenler(alt_sistemler::GucYonetimi& guc, IKilit& kilit) noexcept : m_kilit(kilit)
{
    ekle(guc.m_mod);
    ekle(guc.m_sinir);
    ekle(guc.m_faydaliYukIstegi);
    ekle(guc.m_batarya.m_enerjiUj);
}

template <typename T> void KritikDegiskenler::ekle(hata_tolerans::PaylasilanTmr<T>& degisken) noexcept
{
    using Tmr = hata_tolerans::TmrDegisken<T>;
    static_assert(Tmr::KOPYA_SAYISI == KOPYA_SAYISI);
    constexpr std::size_t ARALIK = sizeof(Tmr) / KOPYA_SAYISI; // Kopyalar eşit aralıkla dizilidir.
    constexpr uint32_t DEGER_BITI = static_cast<uint32_t>(sizeof(T)) * BAYT_BIT;
    auto* baytlar = reinterpret_cast<uint8_t*>(&degisken.m_degisken);
    for (std::size_t kopya = 0U; kopya < KOPYA_SAYISI; ++kopya)
    {
        m_kopyalar[m_kopyaSayisi] = {&baytlar[kopya * ARALIK], DEGER_BITI, &degisken.m_degisken,
                                     &degeriOku<T>};
        ++m_kopyaSayisi;
        m_bitSayisi += DEGER_BITI;
    }
}

HataYeri KritikDegiskenler::cevir(uint32_t sira, uint32_t adet) noexcept
{
    uint32_t no = 0U;
    while (((no + 1U) < m_kopyaSayisi) && (sira >= m_kopyalar[no].bit))
    {
        sira -= m_kopyalar[no].bit;
        ++no;
    }
    const Kopya& kopya = m_kopyalar[no];
    const uint32_t ilkBit = sigdir(sira, adet, kopya.bit);
    const KilitKoruyucu koruyucu(m_kilit);
    const Okuma once = kopya.oku(kopya.degisken);
    for (uint32_t bit = ilkBit; bit < (ilkBit + adet); ++bit)
    {
        uint8_t& bayt = kopya.baytlar[bit / BAYT_BIT];
        bayt = bitCevir(bayt, bit % BAYT_BIT);
    }
    etkiyiSay(once, kopya.oku(kopya.degisken));
    return {no, ilkBit};
}

template <typename T> KritikDegiskenler::Okuma KritikDegiskenler::degeriOku(const void* degisken) noexcept
{
    static_assert(sizeof(T) <= sizeof(uint32_t));
    T deger{};
    // oku() değil: hakem bozuk kopyayı onarıp korumaya yardım etmemeli.
    const Sonuc sonuc = static_cast<const hata_tolerans::TmrDegisken<T>*>(degisken)->oyla(deger);
    return {sonuc, static_cast<uint32_t>(deger)};
}

void KritikDegiskenler::etkiyiSay(const Okuma& once, const Okuma& sonra) noexcept
{
    if (!kullanilabilirMi(once.sonuc))
    {
        return; // Değer zaten kayıptı ve sayılmıştı.
    }
    if (!kullanilabilirMi(sonra.sonuc))
    {
        ++m_kayip;
    }
    else if (sonra.deger != once.deger)
    {
        ++m_sdc;
    }
    else if (sonra.sonuc == Sonuc::DUZELTILDI)
    {
        ++m_maskelenen;
    }
}

} // namespace kupuydu::enjeksiyon
