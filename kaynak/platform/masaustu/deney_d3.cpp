/**
 * @file    deney_d3.cpp
 * @brief   D3 deneyinin gerçeklemesi.
 *
 * @bagimlilik platform/masaustu/deney_d3.hpp
 */
#include "platform/masaustu/deney_d3.hpp"

#include "hata_tolerans/tmr_degisken.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "platform/masaustu/rastgele_uretec.hpp"

namespace kupuydu::masaustu
{

using hata_tolerans::TmrDegisken;

namespace
{

enum class OrnekGucModu : uint8_t
{
    NORMAL,
    DUSUK_GUC,
    GUVENLI,
};

constexpr uint16_t DUSUK_GUC_ESIGI_MV = 3600U;
constexpr uint16_t GUVENLI_ESIGI_MV = 3300U;
constexpr uint16_t HISTEREZIS_MV = 100U;
constexpr uint32_t GOREV_BAYRAKLARI = 0x0000003FU;

template <typename T> void okumayiSay(D3Sayaci& sayac, Sonuc sonuc, T okunan, T dogru)
{
    ++sayac.okuma;
    if (!kullanilabilirMi(sonuc))
    {
        ++sayac.duzeltilemedi;
    }
    else if (okunan != dogru)
    {
        ++sayac.sessizYanlis;
    }
}

template <typename T> void tmrOku(D3Sayaci& sayac, const TmrDegisken<T>& degisken, T dogru)
{
    T okunan{};
    // oku() değil oyla(): okurken onarsaydı iki TMR yapılandırması arasında fark kalmazdı.
    const Sonuc sonuc = degisken.oyla(okunan);
    okumayiSay(sayac, sonuc, okunan, dogru);
}

// Tek değişkeni bir koşu boyunca üç yapılandırmada yan yana dener.
template <typename T> void degiskeniDene(D3Sonucu& sonuc, const D3Ayar& ayar, T dogru, RastgeleUretec& uretec)
{
    using Tmr = TmrDegisken<T>;
    constexpr uint32_t TMR_BIT = degerBiti<T>() * Tmr::KOPYA_SAYISI;
    const double saniyedeHata = sonuc.hataOrani * TMR_BIT;

    T korumasiz = dogru;
    Tmr tmr(dogru);
    Tmr onarimli(dogru);

    for (uint32_t saniye = 1U; saniye <= ayar.kosuSuresiS; ++saniye)
    {
        const uint32_t hataSayisi = uretec.poisson(saniyedeHata);
        for (uint32_t i = 0U; i < hataSayisi; ++i)
        {
            const uint32_t kopya = uretec.tamsayi(Tmr::KOPYA_SAYISI);
            const uint32_t bit = uretec.tamsayi(degerBiti<T>());
            kopyaBitiniCevir(tmr, kopya, bit);
            kopyaBitiniCevir(onarimli, kopya, bit);
            if (kopya == 0U)
            {
                bellekBitiniCevir(korumasiz, bit);
            }
        }
        if ((saniye % ayar.onarimAraligiS) == 0U)
        {
            static_cast<void>(onarimli.onar()); // Onarılamayan durum hemen sonraki okumada sayılır.
        }

        okumayiSay(sonuc.korumasiz, Sonuc::BASARILI, korumasiz, dogru);
        tmrOku(sonuc.tmr, tmr, dogru);
        tmrOku(sonuc.tmrOnarimli, onarimli, dogru);
    }
}

} // namespace

D3Sonucu deneyD3(const D3Ayar& ayar, double hataOrani, uint64_t seed, uint64_t akis)
{
    RastgeleUretec uretec(seed, akis);
    D3Sonucu sonuc;
    sonuc.hataOrani = hataOrani;
    for (uint32_t kosu = 0U; kosu < ayar.kosuSayisi; ++kosu)
    {
        degiskeniDene(sonuc, ayar, OrnekGucModu::NORMAL, uretec);
        degiskeniDene(sonuc, ayar, DUSUK_GUC_ESIGI_MV, uretec);
        degiskeniDene(sonuc, ayar, GUVENLI_ESIGI_MV, uretec);
        degiskeniDene(sonuc, ayar, HISTEREZIS_MV, uretec);
        degiskeniDene(sonuc, ayar, GOREV_BAYRAKLARI, uretec);
    }
    return sonuc;
}

} // namespace kupuydu::masaustu
