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

#include <cmath>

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

// Tek koşunun üç yapılandırmadaki sayaçları.
struct KosuSayaclari
{
    D3Sayaci korumasiz;
    D3Sayaci tmr;
    D3Sayaci tmrOnarimli;
};

// Koşuları tek tek toplar; hepsini saklamadan ortalama ve standart hatayı verir.
class KosuToplayici
{
  public:
    void ekle(const D3Sayaci& kosu)
    {
        ++m_kosu;
        m_toplam.okuma += kosu.okuma;
        m_toplam.sessizYanlis += kosu.sessizYanlis;
        m_toplam.duzeltilemedi += kosu.duzeltilemedi;
        m_sessizKare += kosu.sessizOran() * kosu.sessizOran();
        m_basarisizKare += kosu.basarisizOran() * kosu.basarisizOran();
    }

    [[nodiscard]] D3Ozeti ozet() const
    {
        return {m_toplam, standartHata(m_sessizKare, m_toplam.sessizOran()),
                standartHata(m_basarisizKare, m_toplam.basarisizOran())};
    }

  private:
    [[nodiscard]] double standartHata(double kareToplami, double ortalama) const
    {
        if (m_kosu < 2U)
        {
            return 0.0;
        }
        const double n = m_kosu;
        const double varyans = (kareToplami - n * ortalama * ortalama) / (n - 1.0);
        return std::sqrt(std::fmax(varyans, 0.0) / n);
    }

    uint32_t m_kosu = 0U;
    D3Sayaci m_toplam;
    double m_sessizKare = 0.0;
    double m_basarisizKare = 0.0;
};

// Tek değişkeni bir koşu boyunca üç yapılandırmada yan yana dener.
template <typename T>
void degiskeniDene(KosuSayaclari& kosu, const D3Ayar& ayar, double hataOrani, T dogru, RastgeleUretec& uretec)
{
    using Tmr = TmrDegisken<T>;
    constexpr uint32_t TMR_BIT = degerBiti<T>() * Tmr::KOPYA_SAYISI;
    const double saniyedeHata = hataOrani * TMR_BIT;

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

        okumayiSay(kosu.korumasiz, Sonuc::BASARILI, korumasiz, dogru);
        tmrOku(kosu.tmr, tmr, dogru);
        tmrOku(kosu.tmrOnarimli, onarimli, dogru);
    }
}

} // namespace

double D3Sayaci::sessizOran() const
{
    return static_cast<double>(sessizYanlis) / static_cast<double>(okuma);
}

double D3Sayaci::basarisizOran() const
{
    return static_cast<double>(sessizYanlis + duzeltilemedi) / static_cast<double>(okuma);
}

D3Sonucu deneyD3(const D3Ayar& ayar, double hataOrani, uint64_t seed, uint64_t akis)
{
    RastgeleUretec uretec(seed, akis);
    KosuToplayici korumasiz;
    KosuToplayici tmr;
    KosuToplayici tmrOnarimli;
    for (uint32_t i = 0U; i < ayar.kosuSayisi; ++i)
    {
        KosuSayaclari kosu;
        degiskeniDene(kosu, ayar, hataOrani, OrnekGucModu::NORMAL, uretec);
        degiskeniDene(kosu, ayar, hataOrani, DUSUK_GUC_ESIGI_MV, uretec);
        degiskeniDene(kosu, ayar, hataOrani, GUVENLI_ESIGI_MV, uretec);
        degiskeniDene(kosu, ayar, hataOrani, HISTEREZIS_MV, uretec);
        degiskeniDene(kosu, ayar, hataOrani, GOREV_BAYRAKLARI, uretec);
        korumasiz.ekle(kosu.korumasiz);
        tmr.ekle(kosu.tmr);
        tmrOnarimli.ekle(kosu.tmrOnarimli);
    }
    return {hataOrani, korumasiz.ozet(), tmr.ozet(), tmrOnarimli.ozet()};
}

} // namespace kupuydu::masaustu
