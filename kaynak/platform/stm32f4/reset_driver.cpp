/**
 * @file    reset_driver.cpp
 * @brief   Reset nedeni ve RTC yedek register'larının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/reset_driver.hpp
 */
#include "platform/stm32f4/reset_driver.hpp"

#include "ortak/dogrula.hpp"
#include "platform/stm32f4/reset_bayraklari.hpp"

#include "main.h"

namespace kupuydu::stm32f4
{

// PC'de test edilen bit yerleri, çipin kendi başlık dosyasıyla aynı mı?
static_assert(ResetBayragi::DUSUK_GERILIM == RCC_CSR_BORRSTF);
static_assert(ResetBayragi::DUGME == RCC_CSR_PINRSTF);
static_assert(ResetBayragi::GUC_ACILISI == RCC_CSR_PORRSTF);
static_assert(ResetBayragi::YAZILIM == RCC_CSR_SFTRSTF);
static_assert(ResetBayragi::DONANIM_WATCHDOG == RCC_CSR_IWDGRSTF);
static_assert(ResetBayragi::DIGER == (RCC_CSR_WWDGRSTF | RCC_CSR_LPWRRSTF));
static_assert(driver::IYedekBellek::KELIME_SAYISI == RTC_BKP_NUMBER);

namespace
{

// Yedek register'lar bellekte art arda durur: BKP0R, BKP1R, ...
volatile uint32_t& yedekRegister(uint32_t sira) noexcept
{
    KUPUYDU_DOGRULA(sira < driver::IYedekBellek::KELIME_SAYISI);
    return *(&RTC->BKP0R + sira);
}

} // namespace

uint32_t RtcYedekBellek::oku(uint32_t sira) const noexcept
{
    return yedekRegister(sira);
}

void RtcYedekBellek::yaz(uint32_t sira, uint32_t deger) noexcept
{
    HAL_PWR_EnableBkUpAccess(); // Yedek bölge reset'ten sonra yazmaya kapalıdır.
    yedekRegister(sira) = deger;
}

hata_tolerans::ResetNedeni resetNedeniniAl() noexcept
{
    const uint32_t bayraklar = RCC->CSR;
    __HAL_RCC_CLEAR_RESET_FLAGS();
    return resetNedeniCoz(bayraklar);
}

} // namespace kupuydu::stm32f4
