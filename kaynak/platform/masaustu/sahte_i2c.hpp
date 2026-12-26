/**
 * @file    sahte_i2c.hpp
 * @brief   PC testleri için sahte I2C hattı: register'ları bellekte tutan cihazlar.
 *
 * @details İki cihaz türü taklit edilir. Register'ı 1 bayt olanlarda (BMP180) uzun okuma sonraki
 * register'lara geçer; 2 bayt olanlarda (INA3221) aynı register'da kalır.
 *
 * @bagimlilik driver/i_i2c.hpp
 */
#pragma once

#include "driver/i_i2c.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>

namespace kupuydu::masaustu
{

class SahteI2c final : public driver::II2c
{
  public:
    // registerBoyu: bir register'ın bayt sayısı (1 veya 2).
    void cihazEkle(uint8_t adres, uint32_t registerBoyu) { m_cihazlar[adres] = Cihaz{registerBoyu, {}}; }

    // Cihazın register içeriğini belirler veya okur. Cihaz eklenmiş olmalıdır.
    uint8_t& bayt(uint8_t adres, uint8_t registerNo, uint32_t sira = 0U)
    {
        Cihaz& cihaz = m_cihazlar.at(adres);
        return cihaz.bellek[yer(cihaz, registerNo, sira)];
    }

    // Sonraki adet aktarım, veriye dokunmadan bu hatayı döndürür.
    void hataVer(Sonuc hata, uint32_t adet) noexcept
    {
        m_hata = hata;
        m_kalanHata = adet;
    }

    [[nodiscard]] uint32_t kurtarmaSayisi() const noexcept { return m_kurtarmaSayisi; }

    [[nodiscard]] Sonuc oku(uint8_t adres, uint8_t registerNo, uint8_t* veri,
                            uint32_t uzunluk) noexcept override
    {
        const Sonuc sonuc = denetle(adres, veri, uzunluk);
        for (uint32_t i = 0U; (sonuc == Sonuc::BASARILI) && (i < uzunluk); ++i)
        {
            veri[i] = bayt(adres, registerNo, i);
        }
        return sonuc;
    }

    [[nodiscard]] Sonuc yaz(uint8_t adres, uint8_t registerNo, const uint8_t* veri,
                            uint32_t uzunluk) noexcept override
    {
        const Sonuc sonuc = denetle(adres, veri, uzunluk);
        for (uint32_t i = 0U; (sonuc == Sonuc::BASARILI) && (i < uzunluk); ++i)
        {
            bayt(adres, registerNo, i) = veri[i];
        }
        return sonuc;
    }

    [[nodiscard]] Sonuc kurtar() noexcept override
    {
        ++m_kurtarmaSayisi;
        return Sonuc::BASARILI;
    }

  private:
    static constexpr std::size_t REGISTER_SAYISI = 256U;

    struct Cihaz
    {
        uint32_t registerBoyu = 1U;
        std::array<uint8_t, REGISTER_SAYISI * 2U> bellek{};
    };

    static std::size_t yer(const Cihaz& cihaz, uint8_t registerNo, uint32_t sira) noexcept
    {
        if (cihaz.registerBoyu == 1U)
        {
            return (registerNo + sira) % REGISTER_SAYISI;
        }
        return (registerNo * cihaz.registerBoyu) + (sira % cihaz.registerBoyu);
    }

    Sonuc denetle(uint8_t adres, const uint8_t* veri, uint32_t uzunluk) noexcept
    {
        if ((veri == nullptr) || (uzunluk == 0U))
        {
            return Sonuc::GECERSIZ_PARAMETRE;
        }
        if (m_kalanHata > 0U)
        {
            --m_kalanHata;
            return m_hata;
        }
        // Hatta olmayan adrese kimse onay vermez.
        return (m_cihazlar.count(adres) == 1U) ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
    }

    std::map<uint8_t, Cihaz> m_cihazlar;
    Sonuc m_hata = Sonuc::BASARILI;
    uint32_t m_kalanHata = 0U;
    uint32_t m_kurtarmaSayisi = 0U;
};

} // namespace kupuydu::masaustu
