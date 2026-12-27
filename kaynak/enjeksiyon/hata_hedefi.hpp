/**
 * @file    hata_hedefi.hpp
 * @brief   Enjektörün bit çevirebildiği bellek bölgeleri: ECC'li bellek ve TMR'lı kritik değişkenler.
 *
 * @details Koruma sınıfları hata enjekte etmek için metot açmaz; öyle bir kapı uçuş kodunda da kalırdı. Bit,
 *          sınıfın haberi olmadan doğrudan belleğe yazılır. KritikDegiskenler değişkenlerin yerini friend bildirimiyle
 *          öğrenir; bu bildirim programa kod eklemez.
 *
 * @gereksinim G-09
 * @bagimlilik hata_tolerans/hamming_secded.hpp, hata_tolerans/paylasilan_tmr.hpp, ortak/kilit.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "hata_tolerans/paylasilan_tmr.hpp"
#include "ortak/kilit.hpp"

#include <array>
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

// Güç biriminin TMR'lı değişkenleri. Her kopya bir "kelimedir"; sırayla mod, sınır, yük isteği ve batarya
// enerjisi, üçer kopya.
class KritikDegiskenler final : public IHataHedefi
{
  public:
    KritikDegiskenler(alt_sistemler::GucYonetimi& guc, IKilit& kilit) noexcept;

    [[nodiscard]] uint32_t bitSayisi() const noexcept override { return m_bitSayisi; }
    [[nodiscard]] HataYeri cevir(uint32_t sira, uint32_t adet) noexcept override;

  private:
    static constexpr std::size_t DEGISKEN_SAYISI = 4U;
    static constexpr std::size_t KOPYA_SAYISI = 3U;

    struct Kopya
    {
        uint8_t* baytlar = nullptr;
        uint32_t bit = 0U;
    };

    template <typename T> void ekle(hata_tolerans::PaylasilanTmr<T>& degisken) noexcept;

    IKilit& m_kilit;
    std::array<Kopya, DEGISKEN_SAYISI * KOPYA_SAYISI> m_kopyalar{};
    uint32_t m_kopyaSayisi = 0U;
    uint32_t m_bitSayisi = 0U;
};

} // namespace kupuydu::enjeksiyon
