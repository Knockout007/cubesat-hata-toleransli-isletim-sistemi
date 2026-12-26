/**
 * @file    reset_bayraklari.hpp
 * @brief   RCC_CSR register'ındaki reset bayraklarını ResetNedeni'ne çevirir.
 *
 * @details Bir reset'te birden çok bayrak birden yanar: çipin içinden gelen her reset, reset hattını da aşağı
 *          çektiği için düğme bayrağını (PINRSTF) da yakar. Bu yüzden en özel nedenden genele doğru bakılır.
 *          Bit yerleri RM0390 başvuru kılavuzundandır. HAL'e bağlı olmadığı için PC'de test edilir.
 *
 * @gereksinim G-07
 * @bagimlilik hata_tolerans/reset_kaydi.hpp
 */
#pragma once

#include "hata_tolerans/reset_kaydi.hpp"

#include <cstdint>

namespace kupuydu::stm32f4
{

struct ResetBayragi
{
    static constexpr uint32_t DUSUK_GERILIM = 1U << 25U;         // BORRSTF: güç açılışında da yanar.
    static constexpr uint32_t DUGME = 1U << 26U;                 // PINRSTF: her reset'te yanar.
    static constexpr uint32_t GUC_ACILISI = 1U << 27U;           // PORRSTF
    static constexpr uint32_t YAZILIM = 1U << 28U;               // SFTRSTF
    static constexpr uint32_t DONANIM_WATCHDOG = 1U << 29U;      // IWDGRSTF
    static constexpr uint32_t DIGER = (1U << 30U) | (1U << 31U); // WWDGRSTF, LPWRRSTF: kullanmıyoruz.
};

[[nodiscard]] constexpr hata_tolerans::ResetNedeni resetNedeniCoz(uint32_t csr) noexcept
{
    using hata_tolerans::ResetNedeni;
    if ((csr & ResetBayragi::DONANIM_WATCHDOG) != 0U)
    {
        return ResetNedeni::DONANIM_WATCHDOG;
    }
    if ((csr & ResetBayragi::YAZILIM) != 0U)
    {
        return ResetNedeni::YAZILIM;
    }
    if ((csr & ResetBayragi::GUC_ACILISI) != 0U)
    {
        return ResetNedeni::GUC_ACILISI;
    }
    if ((csr & ResetBayragi::DUSUK_GERILIM) != 0U)
    {
        return ResetNedeni::DUSUK_GERILIM;
    }
    // Düğmeye en son ve yalnızca başka neden yoksa inanılır; yoksa her reset insan müdahalesi sayılırdı.
    if (((csr & ResetBayragi::DUGME) != 0U) && ((csr & ResetBayragi::DIGER) == 0U))
    {
        return ResetNedeni::RESET_DUGMESI;
    }
    return ResetNedeni::BILINMIYOR;
}

} // namespace kupuydu::stm32f4
