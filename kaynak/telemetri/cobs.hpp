/**
 * @file    cobs.hpp
 * @brief   Veriyi içinde sıfır bayt kalmayacak biçime çeviren COBS kodlaması.
 *
 * @details Sıfır bayt böylece paketlerin arasına sınır olarak konabilir: alıcı yayının ortasında dinlemeye
 *          başlasa bile ilk sıfırda hizalanır. Her sıfırın yerine bir sonraki sıfıra olan uzaklık yazılır;
 *          bedeli paket başına bir bayttır.
 *
 *          Örnek: 11 22 00 33 -> 03 11 22 02 33
 *
 *          Sınırlama: En çok EN_UZUN_VERI bayt. Daha uzun veride ek bloklar gerekirdi, paketlerimiz kısadır.
 *
 * @gereksinim G-05
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::telemetri
{

class Cobs
{
  public:
    static constexpr uint32_t EN_UZUN_VERI = 253U;
    static constexpr uint32_t EK_BAYT = 1U;

    // cikti en az uzunluk + EK_BAYT kadar yer olmalıdır ve veri ile çakışmamalıdır.
    // Dönüş: BASARILI; veri çok uzunsa veya kapasite yetmezse GECERSIZ_PARAMETRE.
    [[nodiscard]] static Sonuc kodla(const uint8_t* veri, uint32_t uzunluk, uint8_t* cikti,
                                     uint32_t kapasite) noexcept;

    // Çözülen verinin uzunluğu her zaman uzunluk - EK_BAYT'tır.
    // Dönüş: BASARILI; kodlu veri geçersizse veya kapasite yetmezse GECERSIZ_PARAMETRE.
    [[nodiscard]] static Sonuc coz(const uint8_t* kodlu, uint32_t uzunluk, uint8_t* cikti,
                                   uint32_t kapasite) noexcept;
};

} // namespace kupuydu::telemetri
