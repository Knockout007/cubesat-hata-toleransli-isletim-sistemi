/**
 * @file    deney_d1.cpp
 * @brief   D1 deneyinin gerçeklemesi.
 *
 * @bagimlilik platform/masaustu/deney_d1.hpp
 */
#include "platform/masaustu/deney_d1.hpp"

#include "hata_tolerans/hamming_secded.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "platform/masaustu/rastgele_uretec.hpp"

namespace kupuydu::masaustu
{

using hata_tolerans::HammingSecded;
using hata_tolerans::KodKelimesi;

namespace
{

void siniflandir(D1Satiri& satir, const KodKelimesi& bozuk, uint32_t dogruVeri)
{
    uint32_t okunan = 0U;
    const Sonuc sonuc = HammingSecded::coz(bozuk, okunan);

    ++satir.deneme;
    if (sonuc == Sonuc::DUZELTILEMEDI)
    {
        ++satir.algilandi;
    }
    else if (sonuc == Sonuc::BASARILI)
    {
        ++satir.farkEdilmedi;
    }
    else if (okunan == dogruVeri)
    {
        ++satir.duzeltildi;
    }
    else
    {
        ++satir.yanlisDuzeltildi;
    }
}

// Birbirinden farklı üç konumdaki biti çevirir.
KodKelimesi ucBitBoz(KodKelimesi kelime, RastgeleUretec& uretec)
{
    const uint32_t a = uretec.tamsayi(HammingSecded::KOD_BIT);
    uint32_t b = a;
    while (b == a)
    {
        b = uretec.tamsayi(HammingSecded::KOD_BIT);
    }
    uint32_t c = a;
    while ((c == a) || (c == b))
    {
        c = uretec.tamsayi(HammingSecded::KOD_BIT);
    }
    kodBitiniCevir(kelime, a);
    kodBitiniCevir(kelime, b);
    kodBitiniCevir(kelime, c);
    return kelime;
}

} // namespace

std::array<D1Satiri, 3> deneyD1(const D1Ayar& ayar, uint64_t seed)
{
    std::array<D1Satiri, 3> satirlar{};
    for (uint32_t i = 0U; i < satirlar.size(); ++i)
    {
        satirlar[i].cevrilenBit = i + 1U;
    }

    RastgeleUretec uretec(seed, 0U);
    for (uint32_t i = 0U; i < ayar.veriKelimesi; ++i)
    {
        const uint32_t veri = uretec.kelime();
        const KodKelimesi saglam = HammingSecded::kodla(veri);

        for (uint32_t ilk = 0U; ilk < HammingSecded::KOD_BIT; ++ilk)
        {
            KodKelimesi tekHatali = saglam;
            kodBitiniCevir(tekHatali, ilk);
            siniflandir(satirlar[0], tekHatali, veri);

            for (uint32_t ikinci = ilk + 1U; ikinci < HammingSecded::KOD_BIT; ++ikinci)
            {
                KodKelimesi ciftHatali = tekHatali;
                kodBitiniCevir(ciftHatali, ikinci);
                siniflandir(satirlar[1], ciftHatali, veri);
            }
        }
        for (uint32_t ornek = 0U; ornek < ayar.ucluOrnek; ++ornek)
        {
            siniflandir(satirlar[2], ucBitBoz(saglam, uretec), veri);
        }
    }
    return satirlar;
}

} // namespace kupuydu::masaustu
