/**
 * @file    i_isaret_bellegi.hpp
 * @brief   Güç kesilince de silinmeyen, her kelimesi bir kez işaretlenebilen belleğin arayüzü.
 *
 * @details Kartta Flash'ın ayrılmış son bölümüdür. Silinmiş Flash'ta her bit 1'dir ve yazmak yalnızca 1'i 0
 *          yapabilir; geri almak için bütün bölümü silmek gerekir. Arayüzde silme bilerek yoktur (K-036).
 *
 * @gereksinim G-08
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

class IIsaretBellegi
{
  public:
    static constexpr uint32_t BOS_KELIME = 0xFFFFFFFFU;

    [[nodiscard]] virtual uint32_t kelimeSayisi() const noexcept = 0;

    // sira kelimeSayisi()'ndan küçük olmalıdır.
    [[nodiscard]] virtual uint32_t oku(uint32_t sira) const noexcept = 0;

    // Kelimenin bütün bitlerini 0 yapar.
    // Dönüş: BASARILI; yazılamadıysa DONANIM_HATASI.
    [[nodiscard]] virtual Sonuc isaretle(uint32_t sira) noexcept = 0;

  protected:
    ~IIsaretBellegi() = default;
};

} // namespace kupuydu::driver
