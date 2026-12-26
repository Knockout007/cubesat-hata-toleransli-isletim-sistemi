/**
 * @file    deney_d2.cpp
 * @brief   D2 deneyinin gerçeklemesi.
 *
 * @bagimlilik platform/masaustu/deney_d2.hpp
 */
#include "platform/masaustu/deney_d2.hpp"

#include "hata_tolerans/bellek_tarayici.hpp"
#include "hata_tolerans/hamming_secded.hpp"
#include "ortak/kilit.hpp"
#include "platform/masaustu/hata_enjeksiyonu.hpp"
#include "platform/masaustu/rastgele_uretec.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kupuydu::masaustu
{

using hata_tolerans::BellekTarayici;
using hata_tolerans::HammingSecded;
using hata_tolerans::KodKelimesi;

namespace
{

// ECC'li bir bellek ve onun bozulmamış kopyası. Kopya yalnızca deneyin hakemidir, tarayıcı onu görmez.
class DenemeBellegi
{
  public:
    DenemeBellegi(uint32_t kelimeSayisi, RastgeleUretec& uretec)
    {
        m_dogru.reserve(kelimeSayisi);
        for (uint32_t i = 0U; i < kelimeSayisi; ++i)
        {
            m_dogru.push_back(HammingSecded::kodla(uretec.kelime()));
        }
        m_bellek = m_dogru;
    }

    std::vector<KodKelimesi>& bellek() { return m_bellek; }

    void hataEnjekteEt(uint32_t hataSayisi, RastgeleUretec& uretec)
    {
        m_vurulanlar.clear();
        for (uint32_t i = 0U; i < hataSayisi; ++i)
        {
            const uint32_t sira = uretec.tamsayi(static_cast<uint32_t>(m_bellek.size()));
            kodBitiniCevir(m_bellek[sira], uretec.tamsayi(HammingSecded::KOD_BIT));
            m_vurulanlar.push_back(sira);
        }
    }

    // Taramadan sonra hâlâ yanlış olan kelimeleri sayar ve doğru değerle yeniden yazar.
    void kayiplariTopla(D2Satiri& satir)
    {
        for (const uint32_t sira : m_vurulanlar)
        {
            const KodKelimesi& dogru = m_dogru[sira];
            KodKelimesi& kelime = m_bellek[sira];
            if ((kelime.veri == dogru.veri) && (kelime.kontrol == dogru.kontrol))
            {
                continue;
            }
            uint32_t okunan = 0U;
            const bool algilandi = HammingSecded::coz(kelime, okunan) == Sonuc::DUZELTILEMEDI;
            ++(algilandi ? satir.algilananKayip : satir.sessizKayip);
            kelime = dogru;
        }
    }

  private:
    std::vector<KodKelimesi> m_dogru;
    std::vector<KodKelimesi> m_bellek;
    std::vector<uint32_t> m_vurulanlar;
};

} // namespace

double kelimeKayipOlasiligi(double hataOrani, double taramaAraligiS)
{
    constexpr double BIT = HammingSecded::KOD_BIT;
    // T süresinde tek sayıda çevrilen bit bozuk kalır.
    const double q = -0.5 * std::expm1(-2.0 * hataOrani * taramaAraligiS);
    // 1 - P(0) - P(1) doğrudan hesaplanırsa küçük q'da yuvarlama hatası sonucu yutar; terimler toplanır.
    double olasilik = 0.0;
    double terim = BIT * (BIT - 1.0) / 2.0 * q * q * std::pow(1.0 - q, BIT - 2.0);
    for (uint32_t k = 2U; k <= HammingSecded::KOD_BIT; ++k)
    {
        olasilik += terim;
        terim *= (BIT - k) / (k + 1.0) * q / (1.0 - q);
    }
    return olasilik;
}

D2Satiri deneyD2(const D2Ayar& ayar, double hataOrani, double taramaAraligiS, uint64_t seed, uint64_t akis)
{
    RastgeleUretec uretec(seed, akis);
    const double turBasinaKayip = ayar.kelimeSayisi * kelimeKayipOlasiligi(hataOrani, taramaAraligiS);
    const auto kosuTaramasi =
        std::max(ayar.enAzTarama, static_cast<uint32_t>(std::ceil(ayar.hedefKayip / turBasinaKayip)));
    const double turBasinaHata =
        static_cast<double>(ayar.kelimeSayisi) * HammingSecded::KOD_BIT * hataOrani * taramaAraligiS;

    D2Satiri satir;
    satir.hataOrani = hataOrani;
    satir.taramaAraligiS = taramaAraligiS;
    for (uint32_t kosu = 0U; kosu < ayar.kosuSayisi; ++kosu)
    {
        DenemeBellegi deneme(ayar.kelimeSayisi, uretec);
        KilitYok kilit; // Deney tek iş parçacığında çalışır.
        BellekTarayici tarayici(deneme.bellek().data(), ayar.kelimeSayisi, kilit);
        for (uint32_t tarama = 0U; tarama < kosuTaramasi; ++tarama)
        {
            const uint32_t hataSayisi = uretec.poisson(turBasinaHata);
            satir.enjekteEdilen += hataSayisi;
            // Hata düşmeyen turda bellek zaten doğrudur; taramayı atlamak sonucu değiştirmez, süreyi
            // kısaltır.
            if (hataSayisi > 0U)
            {
                deneme.hataEnjekteEt(hataSayisi, uretec);
                static_cast<void>(tarayici.adim(ayar.kelimeSayisi)); // Kayıplar hakem kopyayla sayılır.
                deneme.kayiplariTopla(satir);
            }
        }
    }

    satir.taramaSayisi = static_cast<uint64_t>(ayar.kosuSayisi) * kosuTaramasi;
    satir.toplamSureS = static_cast<double>(satir.taramaSayisi) * taramaAraligiS;
    satir.kayipOrani = static_cast<double>(satir.algilananKayip + satir.sessizKayip) / satir.toplamSureS;
    satir.teorikOran = turBasinaKayip / taramaAraligiS;
    return satir;
}

} // namespace kupuydu::masaustu
