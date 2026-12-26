/**
 * @file    sahte_kilit.hpp
 * @brief   Kilidin ne zaman alınıp bırakıldığını kaydeden test kilidi.
 *
 * @bagimlilik ortak/kilit.hpp
 */
#pragma once

#include "ortak/kilit.hpp"

#include <cstdint>
#include <functional>

class SahteKilit final : public kupuydu::IKilit
{
  public:
    void kilitle() noexcept override
    {
        ++kilitlemeSayisi;
        ++derinlik;
        enCokDerinlik = (derinlik > enCokDerinlik) ? derinlik : enCokDerinlik;
    }

    void birak() noexcept override
    {
        --derinlik;
        if (birakilinca)
        {
            birakilinca();
        }
    }

    uint32_t kilitlemeSayisi = 0U;
    uint32_t derinlik = 0U;
    uint32_t enCokDerinlik = 0U;
    std::function<void()> birakilinca; // Kilit açılınca araya giren başka bir görevi taklit eder.
};
