/**
 * @file    i2c_driver.cpp
 * @brief   I2cDriver sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/i2c_driver.hpp
 */
#include "platform/stm32f4/i2c_driver.hpp"

#include <limits>

namespace
{

constexpr uint32_t ZAMAN_ASIMI_MS = 10U; // En uzun aktarımın yaklaşık 4 katı.
constexpr uint8_t EN_BUYUK_ADRES = 0x7FU;

// CubeMX'in I2C1 için seçtiği pinler (stm32f4.ioc).
GPIO_TypeDef* const HAT_PORTU = GPIOB;
constexpr uint16_t SCL_PINI = GPIO_PIN_8;
constexpr uint16_t SDA_PINI = GPIO_PIN_9;

bool gecerliMi(uint8_t adres, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    return (adres <= EN_BUYUK_ADRES) && (veri != nullptr) && (uzunluk > 0U) &&
           (uzunluk <= std::numeric_limits<uint16_t>::max());
}

// HAL adresi bir bit sola kaydırılmış bekler; en alt bit okuma/yazma yönüdür.
uint16_t halAdresi(uint8_t adres) noexcept
{
    return static_cast<uint16_t>(adres << 1U);
}

// 100 kHz'lik saatin yarım periyodu olan 5 us'den uzun bekler. FreeRTOS başlamadan da kullanıldığı için
// sayarak yapılır; süresinin tam olması gerekmez.
void yarimPeriyotBekle() noexcept
{
    constexpr uint32_t TUR = 900U; // 180 MHz'te her tur en az bir çevrim.
    for (uint32_t i = 0U; i < TUR; ++i)
    {
        __NOP();
    }
}

void pinYaz(uint16_t pin, GPIO_PinState seviye) noexcept
{
    HAL_GPIO_WritePin(HAT_PORTU, pin, seviye);
    yarimPeriyotBekle();
}

bool sdaSerbestMi() noexcept
{
    return HAL_GPIO_ReadPin(HAT_PORTU, SDA_PINI) == GPIO_PIN_SET;
}

// Pinleri I2C biriminden alıp elle sürülen açık kollektör çıkış yapar: 1 yazmak hattı serbest bırakır.
void pinleriEleAl() noexcept
{
    HAL_GPIO_WritePin(HAT_PORTU, SCL_PINI | SDA_PINI, GPIO_PIN_SET);
    GPIO_InitTypeDef ayar{};
    ayar.Pin = SCL_PINI | SDA_PINI;
    ayar.Mode = GPIO_MODE_OUTPUT_OD;
    ayar.Pull = GPIO_NOPULL;
    ayar.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(HAT_PORTU, &ayar);
    yarimPeriyotBekle();
}

// Sensör en çok bir bayt ve onay bitini bitirmek ister: 9 saat yeter.
void saatVer() noexcept
{
    constexpr uint32_t EN_COK_SAAT = 9U;
    for (uint32_t i = 0U; (i < EN_COK_SAAT) && !sdaSerbestMi(); ++i)
    {
        pinYaz(SCL_PINI, GPIO_PIN_RESET);
        pinYaz(SCL_PINI, GPIO_PIN_SET);
    }
}

// STOP işareti: SCL 1 iken SDA 0'dan 1'e çıkar. Hattaki cihazlar aktarımın bittiğini anlar.
void stopVer() noexcept
{
    pinYaz(SCL_PINI, GPIO_PIN_RESET);
    pinYaz(SDA_PINI, GPIO_PIN_RESET);
    pinYaz(SCL_PINI, GPIO_PIN_SET);
    pinYaz(SDA_PINI, GPIO_PIN_SET);
}

} // namespace

namespace kupuydu::stm32f4
{

Sonuc I2cDriver::oku(uint8_t adres, uint8_t registerNo, uint8_t* veri, uint32_t uzunluk) noexcept
{
    if (!gecerliMi(adres, veri, uzunluk))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    return sonucaCevir(HAL_I2C_Mem_Read(&m_i2c, halAdresi(adres), registerNo, I2C_MEMADD_SIZE_8BIT, veri,
                                        static_cast<uint16_t>(uzunluk), ZAMAN_ASIMI_MS));
}

Sonuc I2cDriver::yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    if (!gecerliMi(adres, veri, uzunluk))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    // HAL parametreyi const almaz, ama veriyi yalnızca okur.
    return sonucaCevir(HAL_I2C_Mem_Write(&m_i2c, halAdresi(adres), registerNo, I2C_MEMADD_SIZE_8BIT,
                                         const_cast<uint8_t*>(veri), static_cast<uint16_t>(uzunluk),
                                         ZAMAN_ASIMI_MS));
}

Sonuc I2cDriver::kurtar() noexcept
{
    // Silinen bir görev HAL'i "meşgul" durumda bırakmış olabilir; DeInit bunu da sıfırlar.
    static_cast<void>(HAL_I2C_DeInit(&m_i2c));
    pinleriEleAl();
    saatVer();
    stopVer();
    const bool serbest = sdaSerbestMi();
    const bool kuruldu = HAL_I2C_Init(&m_i2c) == HAL_OK; // Pinleri de I2C birimine geri verir.
    return (serbest && kuruldu) ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
}

Sonuc I2cDriver::sonucaCevir(HAL_StatusTypeDef durum) const noexcept
{
    switch (durum)
    {
    case HAL_OK:
        return Sonuc::BASARILI;
    case HAL_BUSY:
    case HAL_TIMEOUT:
        return Sonuc::ZAMAN_ASIMI;
    default:
        // HAL, aktarım sırasındaki zaman aşımını da HAL_ERROR ile bildirir; ayrımı hata kodu yapar.
        return ((HAL_I2C_GetError(&m_i2c) & HAL_I2C_ERROR_TIMEOUT) != 0U) ? Sonuc::ZAMAN_ASIMI
                                                                          : Sonuc::DONANIM_HATASI;
    }
}

} // namespace kupuydu::stm32f4
