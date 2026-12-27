/**
 * @file    sahte_uart.hpp
 * @brief   PC testleri için sahte seri port: gönderilenleri bellekte biriktirir.
 *
 * @bagimlilik driver/i_uart.hpp
 */
#pragma once

#include "driver/i_uart.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace kupuydu::masaustu
{

class SahteUart final : public driver::IUart
{
  public:
    // Bellek dolunca fazlası atılır.
    [[nodiscard]] Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override
    {
        for (uint32_t i = 0U; (i < uzunluk) && (m_boyut < m_metin.size()); ++i)
        {
            m_metin[m_boyut] = static_cast<char>(veri[i]);
            ++m_boyut;
        }
        return Sonuc::BASARILI;
    }

    void gondermeyiKurtar() noexcept override {}

    [[nodiscard]] std::string metin() const { return {m_metin.data(), m_boyut}; }

  private:
    std::array<char, 16384U> m_metin{};
    uint32_t m_boyut = 0U;
};

} // namespace kupuydu::masaustu
