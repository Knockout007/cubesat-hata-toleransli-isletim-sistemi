/**
 * @file    ecc_bellek.hpp
 * @brief   Her kelimesi Hamming SECDED ile korunan bellek bölgesine okuma ve yazma.
 *
 * @details BellekTarayici ile aynı kilidi kullanır; tarayıcı bir kelimeyi onarırken araya yazma giremez
 *          (K-018). Bölge dışarıdan verilir, böylece kartta kapladığı RAM nesnelerin kurulduğu yerde görünür.
 *
 * @gereksinim G-03
 * @bagimlilik hata_tolerans/hamming_secded.hpp, ortak/kilit.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "ortak/kilit.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

class EccBellek
{
  public:
    EccBellek(KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept;

    EccBellek(const EccBellek&) = delete;
    EccBellek& operator=(const EccBellek&) = delete;

    // Dönüş: BASARILI veya bölgenin dışındaysa GECERSIZ_PARAMETRE.
    [[nodiscard]] Sonuc yaz(uint32_t sira, uint32_t veri) noexcept;

    // Tek bit hatasını bellekte de düzeltir.
    // Dönüş: BASARILI, DUZELTILDI, DUZELTILEMEDI (çoklu hata) veya GECERSIZ_PARAMETRE. Son ikisinde veri
    //        değişmez.
    [[nodiscard]] Sonuc oku(uint32_t sira, uint32_t& veri) noexcept;

    [[nodiscard]] uint32_t kelimeSayisi() const noexcept { return m_kelimeSayisi; }

  private:
    KodKelimesi* const m_bolge;
    const uint32_t m_kelimeSayisi;
    IKilit& m_kilit;
};

} // namespace kupuydu::hata_tolerans
