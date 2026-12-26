/**
 * @file    flash_driver.cpp
 * @brief   FlashIsaretBellegi sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/flash_driver.hpp, ortak/dogrula.hpp
 */
#include "platform/stm32f4/flash_driver.hpp"

#include "ortak/dogrula.hpp"

#include "main.h"

// Linker betiği tanımlar. CubeMX betiği yeniden üretip DEFTER bölgesini silerse program bağlanmaz.
extern "C" const volatile uint32_t _defter_basi[];
extern "C" const volatile uint32_t _defter_sonu[];

namespace kupuydu::stm32f4
{

uint32_t FlashIsaretBellegi::kelimeSayisi() const noexcept
{
    return static_cast<uint32_t>(_defter_sonu - _defter_basi);
}

uint32_t FlashIsaretBellegi::oku(uint32_t sira) const noexcept
{
    KUPUYDU_DOGRULA(sira < kelimeSayisi());
    return _defter_basi[sira];
}

Sonuc FlashIsaretBellegi::isaretle(uint32_t sira) noexcept
{
    KUPUYDU_DOGRULA(sira < kelimeSayisi());
    if (HAL_FLASH_Unlock() != HAL_OK)
    {
        return Sonuc::DONANIM_HATASI;
    }
    // Önceki bir işlemden kalan hata bayrağı yeni yazmayı da başarısız gösterirdi.
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR |
                           FLASH_FLAG_PGSERR);
    const auto adres = reinterpret_cast<uint32_t>(&_defter_basi[sira]);
    const HAL_StatusTypeDef durum = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, adres, 0U);
    static_cast<void>(HAL_FLASH_Lock()); // Kilitli Flash'a kaçak bir yazma işlemez.
    return (durum == HAL_OK) ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
}

} // namespace kupuydu::stm32f4
