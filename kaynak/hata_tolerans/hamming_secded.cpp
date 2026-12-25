/**
 * @file    hamming_secded.cpp
 * @brief   HammingSecded sınıfının gerçeklemesi.
 *
 * @details Klasik Hamming yerleşimi: kod bitleri 1'den 38'e numaralanır. Numarası 2'nin kuvveti olanlar
 *          (1, 2, 4, 8, 16, 32) kontrol biti, kalan 32'si veri bitidir. Bir veri biti, numarasındaki
 *          1'lerin gösterdiği kontrol bitlerine katılır; bu yüzden sendrom doğrudan bozuk bitin numarasıdır.
 *
 * @bagimlilik hata_tolerans/hamming_secded.hpp
 */
#include "hata_tolerans/hamming_secded.hpp"

#include "ortak/bit_islemleri.hpp"

#include <array>

namespace kupuydu::hata_tolerans
{

namespace
{

constexpr uint32_t HAMMING_BIT = HammingSecded::KONTROL_BIT - 1U;
constexpr uint32_t GENEL_PARITE_KONUMU = HAMMING_BIT;
constexpr uint32_t HAMMING_MASKESI = (1U << HAMMING_BIT) - 1U;

constexpr bool ikininKuvvetiMi(uint32_t deger) noexcept
{
    return bitSayisi(deger) == 1U;
}

// Her veri bitinin 1-38 arasındaki numarası (2'nin kuvvetleri atlanır).
constexpr std::array<uint32_t, HammingSecded::VERI_BIT> veriNumaralariniHesapla() noexcept
{
    std::array<uint32_t, HammingSecded::VERI_BIT> numaralar{};
    uint32_t numara = 1U;
    for (uint32_t& veriNumarasi : numaralar)
    {
        while (ikininKuvvetiMi(numara))
        {
            ++numara;
        }
        veriNumarasi = numara;
        ++numara;
    }
    return numaralar;
}

constexpr auto VERI_NUMARALARI = veriNumaralariniHesapla();

// Her Hamming biti için, paritesine katılan veri bitlerinin maskesi.
constexpr std::array<uint32_t, HAMMING_BIT> pariteMaskeleriniHesapla() noexcept
{
    std::array<uint32_t, HAMMING_BIT> maskeler{};
    for (uint32_t kontrol = 0U; kontrol < HAMMING_BIT; ++kontrol)
    {
        for (uint32_t veriBiti = 0U; veriBiti < HammingSecded::VERI_BIT; ++veriBiti)
        {
            if (bitOku(VERI_NUMARALARI[veriBiti], kontrol))
            {
                maskeler[kontrol] |= bitMaskesi<uint32_t>(veriBiti);
            }
        }
    }
    return maskeler;
}

// Tablolar derleme zamanında hesaplanır: elle yazım hatası riski ve açılış maliyeti olmaz.
constexpr auto PARITE_MASKELERI = pariteMaskeleriniHesapla();

static_assert(VERI_NUMARALARI.back() == HammingSecded::KOD_BIT - 1U, "Veri bitleri 1-38 araligina sigmali.");

uint32_t hammingBitleri(uint32_t veri) noexcept
{
    uint32_t bitler = 0U;
    for (uint32_t kontrol = 0U; kontrol < HAMMING_BIT; ++kontrol)
    {
        bitler |= parite(veri & PARITE_MASKELERI[kontrol]) << kontrol;
    }
    return bitler;
}

// Sendromun gösterdiği tek biti düzeltir. Sendrom hiçbir bitin numarası değilse false döner:
// bu, hata sayısının tek ama birden fazla olduğunu kanıtlar.
bool tekBitiDuzelt(KodKelimesi& kelime, uint32_t sendrom) noexcept
{
    if (sendrom == 0U)
    {
        kelime.kontrol = bitCevir(kelime.kontrol, GENEL_PARITE_KONUMU);
        return true;
    }
    if (ikininKuvvetiMi(sendrom))
    {
        kelime.kontrol = static_cast<uint8_t>(kelime.kontrol ^ sendrom);
        return true;
    }
    for (uint32_t veriBiti = 0U; veriBiti < HammingSecded::VERI_BIT; ++veriBiti)
    {
        if (VERI_NUMARALARI[veriBiti] == sendrom)
        {
            kelime.veri = bitCevir(kelime.veri, veriBiti);
            return true;
        }
    }
    return false;
}

} // namespace

KodKelimesi HammingSecded::kodla(uint32_t veri) noexcept
{
    const uint32_t hamming = hammingBitleri(veri);
    const uint32_t genelParite = parite(veri) ^ parite(hamming);
    return {veri, static_cast<uint8_t>(hamming | (genelParite << GENEL_PARITE_KONUMU))};
}

Sonuc HammingSecded::coz(const KodKelimesi& kelime, uint32_t& cikti) noexcept
{
    KodKelimesi kopya = kelime;
    const Sonuc sonuc = onar(kopya);
    if (kullanilabilirMi(sonuc))
    {
        cikti = kopya.veri;
    }
    return sonuc;
}

Sonuc HammingSecded::onar(KodKelimesi& kelime) noexcept
{
    const uint32_t kontrol = kelime.kontrol;
    const uint32_t sendrom = hammingBitleri(kelime.veri) ^ (kontrol & HAMMING_MASKESI);
    const uint32_t kayitliBitler = kontrol & (HAMMING_MASKESI | bitMaskesi<uint32_t>(GENEL_PARITE_KONUMU));
    const bool hataSayisiTek = (parite(kelime.veri) ^ parite(kayitliBitler)) != 0U;

    if (hataSayisiTek)
    {
        return tekBitiDuzelt(kelime, sendrom) ? Sonuc::DUZELTILDI : Sonuc::DUZELTILEMEDI;
    }
    return (sendrom == 0U) ? Sonuc::BASARILI : Sonuc::DUZELTILEMEDI;
}

} // namespace kupuydu::hata_tolerans
