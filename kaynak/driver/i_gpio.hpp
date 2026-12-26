/**
 * @file    i_gpio.hpp
 * @brief   Tek bir çıkış pininin arayüzü. Kartta gerçek pin, PC testlerinde sahtesi takılır.
 *
 * @gereksinim G-04
 * @bagimlilik yok
 */
#pragma once

namespace kupuydu::driver
{

class IGpio
{
  public:
    // yuksek: true ise pin 3,3 V, false ise 0 V olur.
    virtual void yaz(bool yuksek) noexcept = 0;

    // Pindeki gerçek seviyeyi döndürür. Pin dışarıdan zorlanıyorsa (ör. kısa devre) yazılandan farklı
    // olabilir.
    [[nodiscard]] virtual bool oku() const noexcept = 0;

  protected:
    ~IGpio() = default;
};

} // namespace kupuydu::driver
