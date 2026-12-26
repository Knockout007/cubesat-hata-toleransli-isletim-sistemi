/**
 * @file    i_i2c.hpp
 * @brief   Register'lı I2C cihazlarıyla konuşan hattın arayüzü.
 *
 * @details INA3221 ve BMP180'in ikisi de 8 bitlik register numarası kullanır; arayüz buna göre sade tutuldu.
 *
 * @gereksinim G-04, G-06
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

class II2c
{
  public:
    // Cihazın verilen register'ından başlayarak uzunluk kadar bayt okur.
    // adres: 7 bitlik cihaz adresi (ör. 0x77), kaydırılmamış.
    // Dönüş: BASARILI, GECERSIZ_PARAMETRE, DONANIM_HATASI (cihaz cevap vermedi) veya ZAMAN_ASIMI (hat meşgul
    // ya
    //        da takılı). BASARILI değilse veri kullanılmaz; bir kısmı yazılmış olabilir.
    [[nodiscard]] virtual Sonuc oku(uint8_t adres, uint8_t registerNo, uint8_t* veri,
                                    uint32_t uzunluk) noexcept = 0;

    // Register'a yazar. Parametreler ve dönüş oku() ile aynıdır.
    [[nodiscard]] virtual Sonuc yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri,
                                    uint32_t uzunluk) noexcept = 0;

    // Yarım kalmış bir aktarımdan sonra hattı ilk haline getirir.
    // Dönüş: BASARILI; hat hâlâ takılıysa DONANIM_HATASI.
    [[nodiscard]] virtual Sonuc kurtar() noexcept = 0;

  protected:
    ~II2c() = default;
};

} // namespace kupuydu::driver
