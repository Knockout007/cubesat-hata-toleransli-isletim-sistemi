/**
 * @file    oylayici.hpp
 * @brief   Üç bağımsız hesabın sonucunu oylayan ve uymayan kopyayı bildiren şablon sınıf.
 *
 * @details TmrDegisken aynı değerin üç kopyasını saklar; Oylayici ise üç ayrı görevin aynı hesaptan
 *          çıkardığı sonuçları karşılaştırır. Bir görev kilitlenip hiç oy vermeyebilir, bu yüzden
 *          sessiz kalan kopya da hatalı sayılır. Kalan iki kopya anlaşırsa karar yine verilir.
 *          Kullanım yeri: güç modu kararı (MIMARI §2, üç GucTask ve GucOylayiciTask).
 *
 *          Her tur: kopyalar oyVer() ile oylarını bırakır, turuBitir() kararı verir ve oyları siler.
 *
 *          Sınırlama: oylayıcının kendisi tektir; onu bozan bir hata maskelenmez, watchdog'a kalır.
 *
 * @gereksinim G-02
 * @bagimlilik ortak/sonuc.hpp, hata_tolerans/cogunluk.hpp
 */
#pragma once

#include "hata_tolerans/cogunluk.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>
#include <type_traits>

namespace kupuydu::hata_tolerans
{

// Dikkat: Sınıf kilitleme yapmaz, tüm metotları tek bir görev (oylayıcı görev) çağırmalıdır.
// Kopyalar oylarını o göreve kuyrukla iletir.
template <typename T> class Oylayici
{
    static_assert(std::is_enum_v<T> || std::is_integral_v<T>,
                  "Oylar birebir karsilastirilir: ondalikli olcum degil, ondan cikan karar oylanmalidir.");

  public:
    static constexpr uint32_t KOPYA_SAYISI = 3U;

    // Kopyanın bu turdaki oyunu kaydeder. Aynı kopya aynı turda yeniden oy verirse son oyu geçerlidir.
    // Dönüş: BASARILI veya kopya numarası 0-2 dışındaysa GECERSIZ_PARAMETRE.
    [[nodiscard]] Sonuc oyVer(uint32_t kopya, T oy) noexcept
    {
        if (kopya >= KOPYA_SAYISI)
        {
            return Sonuc::GECERSIZ_PARAMETRE;
        }
        m_kopyalar[kopya].oy = oy;
        m_kopyalar[kopya].oyVerdi = true;
        return Sonuc::BASARILI;
    }

    // Oyları sayar, çoğunluk kararını cikti'ya yazar, hatalı kopyaları işaretler ve oyları siler.
    // Oylar silinmezse kilitlenen bir görevin eski oyu sonraki turlarda da geçerli görünürdü.
    // Dönüş: BASARILI (üçü aynı), DUZELTILDI (biri farklı veya sessiz, karar güvenilir),
    //        DUZELTILEMEDI (en az iki kopya anlaşamadı; cikti değiştirilmez).
    [[nodiscard]] Sonuc turuBitir(T& cikti) noexcept
    {
        const Cogunluk cogunluk = cogunlukBul([this](uint32_t a, uint32_t b) { return ayniMi(a, b); });

        if (kullanilabilirMi(cogunluk.sonuc))
        {
            cikti = m_kopyalar[cogunluk.kazanan].oy;
        }
        if (cogunluk.sonuc != Sonuc::BASARILI)
        {
            ++m_uyusmazlikSayisi;
        }
        hatalilariIsaretle(cogunluk);
        return cogunluk.sonuc;
    }

    // Kopya son biten turda hatalı mıydı? Hatalı: çoğunluktan farklı oy verdi veya hiç oy vermedi.
    // Üç kopya da farklı oy verdiyse suçlu bilinemez ve hiçbiri işaretlenmez. Geçersiz numarada false döner.
    [[nodiscard]] bool hataliMi(uint32_t kopya) const noexcept
    {
        return (kopya < KOPYA_SAYISI) && m_kopyalar[kopya].hatali;
    }

    // Kopyanın açılıştan beri hatalı bulunduğu tur sayısı. Geçersiz numarada 0 döner.
    [[nodiscard]] uint32_t hataSayisi(uint32_t kopya) const noexcept
    {
        return (kopya < KOPYA_SAYISI) ? m_kopyalar[kopya].hataSayisi : 0U;
    }

    // Üç kopyanın aynı oyu vermediği tur sayısı (D4 deneyinin çıktısı).
    [[nodiscard]] uint32_t uyusmazlikSayisi() const noexcept { return m_uyusmazlikSayisi; }

  private:
    struct Kopya
    {
        T oy{};
        bool oyVerdi = false;
        bool hatali = false;
        uint32_t hataSayisi = 0U;
    };

    // Oy vermeyen kopya kimseyle aynı sayılmaz; böylece sessizlik de çoğunluk kararında azınlığa düşer.
    [[nodiscard]] bool ayniMi(uint32_t a, uint32_t b) const noexcept
    {
        const Kopya& ilk = m_kopyalar[a];
        const Kopya& ikinci = m_kopyalar[b];
        return ilk.oyVerdi && ikinci.oyVerdi && (ilk.oy == ikinci.oy);
    }

    void hatalilariIsaretle(const Cogunluk& cogunluk) noexcept
    {
        for (uint32_t sira = 0U; sira < KOPYA_SAYISI; ++sira)
        {
            Kopya& kopya = m_kopyalar[sira];
            const bool azinlikta = (cogunluk.sonuc == Sonuc::DUZELTILDI) && (sira == cogunluk.azinlik);
            kopya.hatali = azinlikta || !kopya.oyVerdi;
            kopya.hataSayisi += kopya.hatali ? 1U : 0U;
            kopya.oyVerdi = false;
        }
    }

    std::array<Kopya, KOPYA_SAYISI> m_kopyalar{};
    uint32_t m_uyusmazlikSayisi = 0U;
};

} // namespace kupuydu::hata_tolerans
