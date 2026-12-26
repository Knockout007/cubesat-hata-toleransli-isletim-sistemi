/**
 * @file    sahte_isaret_bellegi.hpp
 * @brief   PC testleri için sahte Flash bölümü.
 *
 * @bagimlilik driver/i_isaret_bellegi.hpp
 */
#pragma once

#include "driver/i_isaret_bellegi.hpp"

#include <cstdint>
#include <vector>

namespace kupuydu::masaustu
{

class SahteIsaretBellegi final : public driver::IIsaretBellegi
{
  public:
    explicit SahteIsaretBellegi(uint32_t boy) : kelimeler(boy, BOS_KELIME) {}

    [[nodiscard]] uint32_t kelimeSayisi() const noexcept override
    {
        return static_cast<uint32_t>(kelimeler.size());
    }
    [[nodiscard]] uint32_t oku(uint32_t sira) const noexcept override { return kelimeler[sira]; }

    [[nodiscard]] Sonuc isaretle(uint32_t sira) noexcept override
    {
        kelimeler[sira] &= yazilamayanBitler; // Flash gibi: 1'ler 0 olabilir, 0'lar 1 olamaz.
        return sonuc;
    }

    std::vector<uint32_t> kelimeler;
    uint32_t yazilamayanBitler = 0U; // Yarım kalan veya hiç olmayan yazmayı taklit eder.
    Sonuc sonuc = Sonuc::BASARILI;
};

} // namespace kupuydu::masaustu
