/**
 * @file    ecc_hakemi.hpp
 * @brief   ECC'li bölgeden sessizce yanlış okunan kelimeleri sayar (SDC).
 *
 * @details Doğru değeri bildiği için korumanın fark etmediği hatayı da görür. Kelimeyi sistemin okuduğu
 *          yoldan okur ama tek bit hatasını onarmaz: onarsaydı taramaya yardım eder, korumayı olduğundan iyi
 *          gösterirdi. Yanlış okunan kelime sayıldıktan sonra yeniden yazılır; yoksa ikinci hata aynı kelimede
 *          görünmezdi.
 *
 * @gereksinim G-09
 * @bagimlilik hata_tolerans/hamming_secded.hpp, hata_tolerans/koruma.hpp, ortak/kilit.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "ortak/kilit.hpp"

#include <cstdint>

namespace kupuydu::enjeksiyon
{

class EccHakemi
{
  public:
    // Bir kelimenin doğru değerini verir.
    using VeriKaynagi = uint32_t (*)(uint32_t sira) noexcept;

    EccHakemi(hata_tolerans::KodKelimesi* bolge, uint32_t kelimeSayisi, VeriKaynagi kaynak,
              IKilit& kilit) noexcept
        : m_bolge(bolge), m_kelimeSayisi(kelimeSayisi), m_kaynak(kaynak), m_kilit(kilit)
    {
    }

    // Bütün bölgeye bir kez bakar.
    void denetle() noexcept;

    // Açılıştan beri sessizce yanlış okunan kelimeler.
    [[nodiscard]] uint32_t sdcSayisi() const noexcept { return m_sdc; }

  private:
    hata_tolerans::KodKelimesi* const m_bolge;
    const uint32_t m_kelimeSayisi;
    const VeriKaynagi m_kaynak;
    IKilit& m_kilit;
    uint32_t m_sdc = 0U;
};

} // namespace kupuydu::enjeksiyon
