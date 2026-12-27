/**
 * @file    istatistik.hpp
 * @brief   Ölçümleri saklamadan ortalamasını, standart sapmasını ve uç değerlerini hesaplar.
 *
 * @details Değerlerin kendisi yerine ilk ölçüme uzaklıkları toplanır. Uzaklıklar küçük olduğu için toplamlar
 *          tam sayı kalır ve taşmaz; yuvarlama yalnızca en sonda yapılır.
 *
 *          Sonuçlar onda birlik birimle verilir (1234 -> 123,4): kart log'a kesirli sayı yazamaz.
 *
 * @gereksinim G-02, G-03, G-07, G-08
 * @bagimlilik yok
 */
#pragma once

#include <cmath>
#include <cstdint>

namespace kupuydu::olcum
{

class Istatistik
{
  public:
    void ekle(uint32_t deger) noexcept
    {
        if (m_adet == 0U)
        {
            m_ilk = deger;
            m_enAz = deger;
            m_enCok = deger;
        }
        ++m_adet;
        const int64_t fark = static_cast<int64_t>(deger) - static_cast<int64_t>(m_ilk);
        m_toplam += fark;
        m_kareToplam += fark * fark;
        m_enAz = (deger < m_enAz) ? deger : m_enAz;
        m_enCok = (deger > m_enCok) ? deger : m_enCok;
    }

    [[nodiscard]] uint32_t adet() const noexcept { return m_adet; }
    [[nodiscard]] uint32_t enAz() const noexcept { return m_enAz; }
    [[nodiscard]] uint32_t enCok() const noexcept { return m_enCok; }

    // Hiç ölçüm yoksa 0.
    [[nodiscard]] int32_t ortalamaOndaBir() const noexcept
    {
        if (m_adet == 0U)
        {
            return 0;
        }
        const int64_t adet = static_cast<int64_t>(m_adet);
        const int64_t onKat = ((static_cast<int64_t>(m_ilk) * adet) + m_toplam) * 10;
        return static_cast<int32_t>((onKat + (adet / 2)) / adet);
    }

    // Örneklem standart sapması (n - 1). İkiden az ölçümde 0.
    [[nodiscard]] int32_t standartSapmaOndaBir() const noexcept
    {
        if (m_adet < 2U)
        {
            return 0;
        }
        const float adet = static_cast<float>(m_adet);
        const float toplam = static_cast<float>(m_toplam);
        const float kareler = static_cast<float>(m_kareToplam) - ((toplam * toplam) / adet);
        const float varyans = (kareler > 0.0F) ? (kareler / (adet - 1.0F)) : 0.0F;
        return static_cast<int32_t>((std::sqrt(varyans) * 10.0F) + 0.5F);
    }

  private:
    uint32_t m_adet = 0U;
    uint32_t m_ilk = 0U;
    uint32_t m_enAz = 0U;
    uint32_t m_enCok = 0U;
    int64_t m_toplam = 0;
    int64_t m_kareToplam = 0;
};

} // namespace kupuydu::olcum
