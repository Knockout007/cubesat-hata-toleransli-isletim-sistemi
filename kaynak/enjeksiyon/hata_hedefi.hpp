/**
 * @file    hata_hedefi.hpp
 * @brief   Enjektörün bit çevirebildiği bellek bölgeleri: ECC'li bellek ve TMR'lı kritik değişkenler.
 *
 * @details Koruma sınıfları hata enjekte etmek için metot açmaz; öyle bir kapı uçuş kodunda da kalırdı. Bit,
 *          sınıfın haberi olmadan doğrudan belleğe yazılır. KritikDegiskenler değişkenlerin yerini friend
 *          bildirimiyle öğrenir; bu bildirim programa kod eklemez.
 *
 * @gereksinim G-09
 * @bagimlilik hata_tolerans/hamming_secded.hpp, hata_tolerans/paylasilan_tmr.hpp, ortak/kilit.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "hata_tolerans/paylasilan_tmr.hpp"
#include "ortak/kilit.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{
class GucYonetimi;
}

namespace kupuydu::enjeksiyon
{

// Çevrilen ilk bitin yeri, log için.
struct HataYeri
{
    uint32_t kelime;
    uint32_t bit;
};

class IHataHedefi
{
  public:
    // Bölgede saklanan bitlerin sayısı. Hizalama boşlukları sayılmaz, oraya düşen hata bir şey bozmazdı.
    [[nodiscard]] virtual uint32_t bitSayisi() const noexcept = 0;

    // sira: 0 ile bitSayisi() arasında. adet: aynı kelimede çevrilecek komşu bit sayısı (1 veya 2).
    // Kelimenin sonuna sığmayan hata başa doğru kaydırılır, komşu kelimeye taşmaz.
    [[nodiscard]] virtual HataYeri cevir(uint32_t sira, uint32_t adet) noexcept = 0;

  protected:
    ~IHataHedefi() = default; // Nesneler statiktir, arayüz üzerinden silinmez.
};

// ECC'li bölge: kelime başına 32 veri ve 7 kontrol biti.
class EccHedefi final : public IHataHedefi
{
  public:
    EccHedefi(hata_tolerans::KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept
        : m_bolge(bolge), m_kelimeSayisi(kelimeSayisi), m_kilit(kilit)
    {
    }

    [[nodiscard]] uint32_t bitSayisi() const noexcept override;
    [[nodiscard]] HataYeri cevir(uint32_t sira, uint32_t adet) noexcept override;

  private:
    hata_tolerans::KodKelimesi* const m_bolge;
    const uint32_t m_kelimeSayisi;
    IKilit& m_kilit;
};

// TMR'lı değişkenlere düşen hataların sonucu. Üçüne de girmeyen hata, kullanılmayan bir kopyaya düşmüştür.
struct TmrEtkisi
{
    uint32_t sdc;        // Okunan değer kimse fark etmeden değişti.
    uint32_t maskelenen; // Bir kopya bozuldu, oylama doğru değeri verdi.
    uint32_t kayip;      // Çoğunluk kalmadı; sistem fark etti ve güvenli değere geçti.
};

// Güç biriminin TMR'lı değişkenleri. Her kopya bir "kelimedir"; sırayla mod, sınır, yük isteği ve batarya
// enerjisi, üçer kopya.
// Doğru değer sürekli değiştiği için sonradan denetlenemez; her hatanın etkisi, bit çevrilmeden önceki ve
// sonraki okuma karşılaştırılarak hemen sayılır.
class KritikDegiskenler final : public IHataHedefi
{
  public:
    KritikDegiskenler(alt_sistemler::GucYonetimi& guc, IKilit& kilit) noexcept;

    [[nodiscard]] uint32_t bitSayisi() const noexcept override { return m_bitSayisi; }
    [[nodiscard]] HataYeri cevir(uint32_t sira, uint32_t adet) noexcept override;

    // Açılıştan beri.
    [[nodiscard]] TmrEtkisi etki() const noexcept { return {m_sdc, m_maskelenen, m_kayip}; }

  private:
    static constexpr std::size_t DEGISKEN_SAYISI = 4U;
    static constexpr std::size_t KOPYA_SAYISI = 3U;

    struct Okuma
    {
        Sonuc sonuc;
        uint32_t deger;
    };

    struct Kopya
    {
        uint8_t* baytlar = nullptr;
        uint32_t bit = 0U;
        const void* degisken = nullptr;
        Okuma (*oku)(const void* degisken) noexcept = nullptr; // Değişkenin türünü bilen okuyucu.
    };

    template <typename T> static Okuma degeriOku(const void* degisken) noexcept;
    void etkiyiSay(const Okuma& once, const Okuma& sonra) noexcept;

    template <typename T> void ekle(hata_tolerans::PaylasilanTmr<T>& degisken) noexcept;

    IKilit& m_kilit;
    std::array<Kopya, DEGISKEN_SAYISI * KOPYA_SAYISI> m_kopyalar{};
    uint32_t m_kopyaSayisi = 0U;
    uint32_t m_bitSayisi = 0U;
    std::atomic<uint32_t> m_sdc{0U};
    std::atomic<uint32_t> m_maskelenen{0U};
    std::atomic<uint32_t> m_kayip{0U};
};

} // namespace kupuydu::enjeksiyon
