/**
 * @file    i_yazma_korumasi.hpp
 * @brief   Yazmaya kapalı tutulan bir bellek bölgesini kısa süreliğine açan donanımın arayüzü.
 *
 * @details Kartta bellek koruma birimi (MPU) gerçekler, PC testinde işletim sisteminin sayfa koruması.
 *
 * @gereksinim G-02
 * @bagimlilik yok
 */
#pragma once

namespace kupuydu::driver
{

class IYazmaKorumasi
{
  public:
    // Bölge kapatilana kadar yazılabilir olur. Kesmeler kapalıyken çağrılır.
    virtual void ac() const noexcept = 0;
    virtual void kapat() const noexcept = 0;

  protected:
    ~IYazmaKorumasi() = default; // Nesneler statiktir, arayüz üzerinden silinmez.
};

} // namespace kupuydu::driver
