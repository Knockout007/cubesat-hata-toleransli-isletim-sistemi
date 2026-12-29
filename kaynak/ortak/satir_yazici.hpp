/**
 * @file    satir_yazici.hpp
 * @brief   Metin ve sayılardan tek satırlık log mesajı oluşturan sınıf.
 *
 * @details printf yerine kullanılır: printf kartta çok yığın harcar ve dinamik bellek isteyebilir.
 *          Satır sığmazsa sonu kesilir; log yüzünden program hata vermemelidir.
 *
 * @bagimlilik ortak/sabit_buffer.hpp
 */
#pragma once

#include "ortak/sabit_buffer.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>

namespace kupuydu
{

class SatirYazici
{
  public:
    static constexpr uint32_t KAPASITE = 112U;

    SatirYazici& metin(const char* yazi) noexcept
    {
        // Üst sınır: sonlandırıcısı bozulmuş bir metin döngüyü sonsuza götürmesin.
        for (uint32_t i = 0U; (i < KAPASITE) && (yazi[i] != '\0'); ++i)
        {
            karakter(yazi[i]);
        }
        return *this;
    }

    SatirYazici& sayi(uint32_t deger) noexcept
    {
        constexpr uint32_t EN_COK_BASAMAK = 10U; // 4294967295
        std::array<char, EN_COK_BASAMAK> basamaklar{};
        uint32_t adet = 0U;
        do
        {
            basamaklar[adet] = static_cast<char>('0' + (deger % 10U));
            deger /= 10U;
            ++adet;
        } while ((deger != 0U) && (adet < EN_COK_BASAMAK));

        while (adet > 0U) // Basamaklar sondan başa üretildi.
        {
            --adet;
            karakter(basamaklar[adet]);
        }
        return *this;
    }

    // Bellek adresleri için: 0x20000A40
    SatirYazici& onaltilik(uint32_t deger) noexcept
    {
        metin("0x");
        for (uint32_t kayma = 32U; kayma > 0U;)
        {
            kayma -= 4U;
            karakter("0123456789ABCDEF"[(deger >> kayma) & 0xFU]);
        }
        return *this;
    }

    SatirYazici& isaretliSayi(int32_t deger) noexcept
    {
        if (deger < 0)
        {
            karakter('-');
        }
        return sayi(mutlak(deger));
    }

    // Onda birlik birimle tutulan değeri noktalı yazar: 253 -> 25.3
    SatirYazici& ondaBirlik(int32_t deger) noexcept
    {
        if (deger < 0)
        {
            karakter('-'); // -5 / 10 sıfırdır ve işareti kaybolurdu.
        }
        return sayi(mutlak(deger) / 10U).metin(".").sayi(mutlak(deger) % 10U);
    }

    [[nodiscard]] const char* veri() const noexcept { return m_karakterler.veri(); }
    [[nodiscard]] uint32_t uzunluk() const noexcept { return m_karakterler.boyut(); }

  private:
    // İşaretsiz çıkarma, en küçük int32_t değerinde de taşmaz.
    static uint32_t mutlak(int32_t deger) noexcept
    {
        return (deger < 0) ? (0U - static_cast<uint32_t>(deger)) : static_cast<uint32_t>(deger);
    }

    void karakter(char c) noexcept { static_cast<void>(m_karakterler.ekle(c)); }

    SabitBuffer<char, KAPASITE> m_karakterler;
};

} // namespace kupuydu
