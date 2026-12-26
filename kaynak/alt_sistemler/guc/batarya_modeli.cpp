/**
 * @file    batarya_modeli.cpp
 * @brief   BataryaModeli sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/batarya_modeli.hpp
 */
#include "alt_sistemler/guc/batarya_modeli.hpp"

#include <algorithm>

namespace kupuydu::alt_sistemler
{

void BataryaModeli::ilerlet(uint32_t gecenMs, int32_t tuketimUw, bool guneste) noexcept
{
    constexpr int64_t MS_BOLU_S = 1000;

    const int64_t netUw = static_cast<int64_t>(guneste ? PANEL_UW : 0) - tuketimUw;
    const int64_t yeni = enerjiUj() + ((netUw * gecenMs) / MS_BOLU_S);
    m_enerjiUj.yaz(static_cast<int32_t>(std::clamp<int64_t>(yeni, 0, KAPASITE_UJ)));
}

uint32_t BataryaModeli::dolulukBinde() noexcept
{
    constexpr int64_t BINDE = 1000;
    return static_cast<uint32_t>((enerjiUj() * BINDE) / KAPASITE_UJ);
}

int32_t BataryaModeli::enerjiUj() noexcept
{
    int32_t enerji = 0;
    static_cast<void>(m_enerjiUj.oku(enerji)); // DUZELTILEMEDI'de değer 0 kalır.
    return enerji;
}

} // namespace kupuydu::alt_sistemler
