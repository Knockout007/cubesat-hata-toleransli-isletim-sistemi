/**
 * @file    hamming_secded.hpp
 * @brief   32 bit veriyi 7 kontrol bitiyle koruyan hata düzeltme kodu, SECDED (39,32).
 *
 * @details SECDED: tek bit hatasını düzeltir, çift bit hatasını algılar. STM32F4'ün RAM'inde donanım
 *          ECC'si olmadığı için yazılımla yapılır (K-008).
 *
 *          Altı Hamming biti, her biri verinin farklı bir alt kümesinin paritesini tutar. Tek bir bit
 *          bozulunca uyuşmayan paritelerin birleşimi (sendrom) bozuk bitin konumunu verir. Yedinci
 *          bit bütün kelimenin paritesidir ve hata sayısının tek mi çift mi olduğunu ayırır.
 *
 *          Sınırlama: üç veya daha çok bit hatası garanti dışıdır. Çoğu, tek hata sanılıp yanlış
 *          düzeltilir. Hatalar birikmeden bellek düzenli taranmalıdır (BellekTarayici).
 *
 * @gereksinim G-03
 * @bagimlilik ortak/sonuc.hpp, ortak/bit_islemleri.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

// Bellekte saklanan korumalı kelime. Veri olduğu gibi durur, kodlama onu değiştirmez.
struct KodKelimesi
{
    uint32_t veri;
    uint8_t kontrol; // Bit 0-5: Hamming bitleri, bit 6: genel parite, bit 7: kullanılmaz.
};

// Durum tutmaz, nesnesi oluşturulmaz.
class HammingSecded
{
  public:
    static constexpr uint32_t VERI_BIT = 32U;
    static constexpr uint32_t KONTROL_BIT = 7U;
    static constexpr uint32_t KOD_BIT = VERI_BIT + KONTROL_BIT;

    HammingSecded() = delete;

    [[nodiscard]] static KodKelimesi kodla(uint32_t veri) noexcept;

    // Kelimeyi denetler ve doğru veriyi cikti'ya yazar. Bellekteki kelimeye dokunmaz.
    // Dönüş: BASARILI, DUZELTILDI (tek bit hatası vardı, cikti doğru),
    //        DUZELTILEMEDI (çoklu hata; cikti değiştirilmez).
    [[nodiscard]] static Sonuc coz(const KodKelimesi& kelime, uint32_t& cikti) noexcept;

    // Kelimeyi denetler ve tek bit hatasını yerinde düzeltir. Dönüş kodları coz() ile aynıdır.
    // DUZELTILEMEDI durumunda kelime olduğu gibi bırakılır.
    [[nodiscard]] static Sonuc onar(KodKelimesi& kelime) noexcept;
};

} // namespace kupuydu::hata_tolerans
