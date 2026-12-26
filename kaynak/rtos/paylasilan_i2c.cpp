/**
 * @file    paylasilan_i2c.cpp
 * @brief   PaylasilanI2c sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/paylasilan_i2c.hpp, rtos/kritik_bolge.hpp
 */
#include "rtos/paylasilan_i2c.hpp"

#include "rtos/kritik_bolge.hpp"

namespace kupuydu::rtos
{

Sonuc PaylasilanI2c::oku(uint8_t adres, uint8_t registerNo, uint8_t* veri, uint32_t uzunluk) noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.oku(adres, registerNo, veri, uzunluk)) : alma;
}

Sonuc PaylasilanI2c::yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.yaz(adres, registerNo, veri, uzunluk)) : alma;
}

Sonuc PaylasilanI2c::kurtar() noexcept
{
    const Sonuc alma = hattiAl();
    return (alma == Sonuc::BASARILI) ? hattiBirak(m_hat.kurtar()) : alma;
}

PaylasilanI2c::Istek PaylasilanI2c::sahiplen() noexcept
{
    KritikBolge kilit;
    const KilitKoruyucu koruyucu(kilit);
    // Yeniden başlatılan görev aynı statik kaydı kullandığı için tanıtıcısı (handle) değişmez.
    const TaskHandle_t ben = xTaskGetCurrentTaskHandle();
    if (m_sahip == ben)
    {
        return Istek::YARIM_KALMIS;
    }
    if (m_sahip != nullptr)
    {
        return Istek::MESGUL;
    }
    m_sahip = ben;
    return Istek::ALINDI;
}

Sonuc PaylasilanI2c::hattiAl() noexcept
{
    const TickType_t baslangic = xTaskGetTickCount();
    do
    {
        switch (sahiplen())
        {
        case Istek::ALINDI:
            return Sonuc::BASARILI;
        case Istek::YARIM_KALMIS:
        {
            const Sonuc kurtarma = m_hat.kurtar();
            return (kurtarma == Sonuc::BASARILI) ? kurtarma : hattiBirak(kurtarma);
        }
        default:
            // Uyumak gerekir: hattı tutan görevin önceliği düşükse ancak böyle işini bitirebilir.
            vTaskDelay(1U);
            break;
        }
    } while ((xTaskGetTickCount() - baslangic) < pdMS_TO_TICKS(EN_COK_BEKLEME_MS));
    return Sonuc::ZAMAN_ASIMI;
}

Sonuc PaylasilanI2c::hattiBirak(Sonuc sonuc) noexcept
{
    if (sonuc == Sonuc::ZAMAN_ASIMI)
    {
        // Kurtarma da başarısız olursa sonraki aktarım yine ZAMAN_ASIMI alır ve burası yeniden denenir.
        static_cast<void>(m_hat.kurtar());
    }
    KritikBolge kilit;
    const KilitKoruyucu koruyucu(kilit);
    m_sahip = nullptr;
    return sonuc;
}

} // namespace kupuydu::rtos
