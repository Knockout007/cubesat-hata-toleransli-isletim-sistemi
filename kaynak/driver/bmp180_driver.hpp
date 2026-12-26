/**
 * @file    bmp180_driver.hpp
 * @brief   BMP180 sıcaklık ve basınç sensörünün driver'ı.
 *
 * @details Sensör ham sayı verir. Her sensörün içinde fabrikada yazılmış 11 kalibrasyon katsayısı vardır; ham
 *          sayı bu katsayılarla gerçek birime çevrilir. Katsayılar ilk okumada alınır, bir hatadan sonra
 *          yeniden alınır.
 *
 * @gereksinim G-06
 * @bagimlilik driver/i_sensor.hpp, driver/i_i2c.hpp, driver/i_gecikme.hpp
 */
#pragma once

#include "driver/i_gecikme.hpp"
#include "driver/i_i2c.hpp"
#include "driver/i_sensor.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::driver
{

// Adlar veri sayfasındaki gibidir; formüller onunla karşılaştırılabilsin.
struct Bmp180Kalibrasyonu
{
    int16_t ac1 = 0;
    int16_t ac2 = 0;
    int16_t ac3 = 0;
    uint16_t ac4 = 0U;
    uint16_t ac5 = 0U;
    uint16_t ac6 = 0U;
    int16_t b1 = 0;
    int16_t b2 = 0;
    int16_t mb = 0; // Formüllerde kullanılmaz.
    int16_t mc = 0;
    int16_t md = 0;
};

// Basıncın kaç ölçümün ortalaması olduğu. Çok örnek daha az gürültü, ama daha uzun ölçüm demektir.
enum class Bmp180Ornekleme : uint8_t
{
    BIR = 0,
    IKI,
    DORT,
    SEKIZ,
};

// Dikkat: Kilitleme yapmaz, tek görev kullanır.
class Bmp180Driver final : public ISensor
{
  public:
    static constexpr uint8_t ADRES = 0x77U; // Sabittir, değiştirilemez.

    Bmp180Driver(II2c& hat, IGecikme& gecikme, Bmp180Ornekleme ornekleme = Bmp180Ornekleme::SEKIZ) noexcept
        : m_hat(hat), m_gecikme(gecikme), m_ornekleme(ornekleme)
    {
    }

    Bmp180Driver(const Bmp180Driver&) = delete;
    Bmp180Driver& operator=(const Bmp180Driver&) = delete;

    // Sensörün ölçüm aralığı dışında kalan sonuç da DONANIM_HATASI sayılır. Yaklaşık 35 ms sürer.
    [[nodiscard]] Sonuc oku(CevreOlcumu& cikti) noexcept override;

  private:
    [[nodiscard]] Sonuc hazirla() noexcept;
    [[nodiscard]] Sonuc olc(CevreOlcumu& cikti) noexcept;
    // Ölçümü başlatır, sureMs bekler ve sonucu okur.
    [[nodiscard]] Sonuc hamOku(uint8_t komut, uint32_t sureMs, uint32_t& cikti) noexcept;

    II2c& m_hat;
    IGecikme& m_gecikme;
    const Bmp180Ornekleme m_ornekleme;
    Bmp180Kalibrasyonu m_kalibrasyon{};
    bool m_hazir = false;
};

} // namespace kupuydu::driver
