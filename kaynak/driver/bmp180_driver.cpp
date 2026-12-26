/**
 * @file    bmp180_driver.cpp
 * @brief   Bmp180Driver sınıfının gerçeklemesi. Register'lar ve formüller: Bosch BMP180 veri sayfası.
 *
 * @bagimlilik driver/bmp180_driver.hpp
 */
#include "driver/bmp180_driver.hpp"

#include <array>
#include <cstddef>

namespace kupuydu::driver
{

namespace
{

constexpr uint8_t KALIBRASYON_REGISTERI = 0xAAU;
constexpr uint8_t KIMLIK_REGISTERI = 0xD0U;
constexpr uint8_t KOMUT_REGISTERI = 0xF4U;
constexpr uint8_t SONUC_REGISTERI = 0xF6U;

constexpr uint8_t KIMLIK = 0x55U;
constexpr uint8_t SICAKLIK_KOMUTU = 0x2EU;
constexpr uint8_t BASINC_KOMUTU = 0x34U;
constexpr uint8_t OLCUM_SURUYOR = 0x20U; // Ölçüm bitince sensör bu biti sıfırlar.

// Veri sayfasındaki en uzun süreler, yukarı yuvarlanmış.
constexpr uint32_t SICAKLIK_SURESI_MS = 5U;
constexpr std::array<uint32_t, 4U> BASINC_SURESI_MS{5U, 8U, 14U, 26U};

constexpr std::size_t KATSAYI_SAYISI = 11U;

// Sensörün ölçebildiği aralık.
constexpr int64_t EN_DUSUK_SICAKLIK_ONDA_C = -400;
constexpr int64_t EN_YUKSEK_SICAKLIK_ONDA_C = 850;
constexpr int64_t EN_DUSUK_BASINC_PA = 30'000;
constexpr int64_t EN_YUKSEK_BASINC_PA = 110'000;

// Veri sayfasının formülleri, ara değişken adlarıyla birlikte. 64 bit kullanılır: hatta bozulmuş bir değer 32
// bitte taşma yaratabilirdi.
// Dönüş: BASARILI; değerler bozuksa (sıfıra bölme veya aralık dışı sonuç) DONANIM_HATASI.
Sonuc hesapla(const Bmp180Kalibrasyonu& k, uint32_t hamSicaklik, uint32_t hamBasinc, uint32_t oss,
              CevreOlcumu& cikti) noexcept
{
    int64_t x1 = ((static_cast<int64_t>(hamSicaklik) - k.ac6) * k.ac5) >> 15;
    if ((x1 + k.md) == 0)
    {
        return Sonuc::DONANIM_HATASI;
    }
    int64_t x2 = (static_cast<int64_t>(k.mc) * 2048) / (x1 + k.md);
    const int64_t b5 = x1 + x2;
    const int64_t sicaklik = (b5 + 8) >> 4;

    const int64_t b6 = b5 - 4000;
    const int64_t b6Kare = (b6 * b6) >> 12;
    x1 = (k.b2 * b6Kare) >> 11;
    x2 = (k.ac2 * b6) >> 11;
    const int64_t b3 = ((((static_cast<int64_t>(k.ac1) * 4) + x1 + x2) * (int64_t{1} << oss)) + 2) / 4;
    x1 = (k.ac3 * b6) >> 13;
    x2 = (k.b1 * b6Kare) >> 16;
    const int64_t x3 = (x1 + x2 + 2) >> 2;
    const int64_t b4 = (k.ac4 * (x3 + 32768)) >> 15;
    if (b4 == 0)
    {
        return Sonuc::DONANIM_HATASI;
    }
    const int64_t b7 = (static_cast<int64_t>(hamBasinc) - b3) * (50000 >> oss);
    int64_t basinc = (b7 * 2) / b4;
    x1 = (((basinc >> 8) * (basinc >> 8)) * 3038) >> 16;
    x2 = (-7357 * basinc) >> 16;
    basinc += (x1 + x2 + 3791) >> 4;

    if ((sicaklik < EN_DUSUK_SICAKLIK_ONDA_C) || (sicaklik > EN_YUKSEK_SICAKLIK_ONDA_C) ||
        (basinc < EN_DUSUK_BASINC_PA) || (basinc > EN_YUKSEK_BASINC_PA))
    {
        return Sonuc::DONANIM_HATASI;
    }
    cikti.sicaklikOndaC = static_cast<int32_t>(sicaklik);
    cikti.basincPa = static_cast<int32_t>(basinc);
    return Sonuc::BASARILI;
}

} // namespace

Sonuc Bmp180Driver::oku(CevreOlcumu& cikti) noexcept
{
    Sonuc sonuc = m_hazir ? Sonuc::BASARILI : hazirla();
    if (sonuc == Sonuc::BASARILI)
    {
        sonuc = olc(cikti);
    }
    m_hazir = (sonuc == Sonuc::BASARILI);
    return sonuc;
}

Sonuc Bmp180Driver::hazirla() noexcept
{
    uint8_t kimlik = 0U;
    Sonuc sonuc = m_hat.oku(ADRES, KIMLIK_REGISTERI, &kimlik, 1U);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    if (kimlik != KIMLIK)
    {
        return Sonuc::DONANIM_HATASI;
    }

    std::array<uint8_t, KATSAYI_SAYISI * 2U> bayt{};
    sonuc = m_hat.oku(ADRES, KALIBRASYON_REGISTERI, bayt.data(), static_cast<uint32_t>(bayt.size()));
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    std::array<uint16_t, KATSAYI_SAYISI> katsayi{};
    for (std::size_t i = 0U; i < KATSAYI_SAYISI; ++i)
    {
        katsayi[i] = static_cast<uint16_t>((bayt[2U * i] << 8U) | bayt[(2U * i) + 1U]);
        // Veri sayfası: geçerli bir katsayı hiçbir zaman 0 veya 0xFFFF olmaz.
        if ((katsayi[i] == 0U) || (katsayi[i] == 0xFFFFU))
        {
            return Sonuc::DONANIM_HATASI;
        }
    }
    const auto isaretli = [&katsayi](std::size_t i) { return static_cast<int16_t>(katsayi[i]); };
    m_kalibrasyon = {isaretli(0U), isaretli(1U), isaretli(2U), katsayi[3U],  katsayi[4U],  katsayi[5U],
                     isaretli(6U), isaretli(7U), isaretli(8U), isaretli(9U), isaretli(10U)};
    return Sonuc::BASARILI;
}

Sonuc Bmp180Driver::olc(CevreOlcumu& cikti) noexcept
{
    uint32_t hamSicaklik = 0U;
    Sonuc sonuc = hamOku(SICAKLIK_KOMUTU, SICAKLIK_SURESI_MS, hamSicaklik);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    // Maske: bit hatası üyeyi bozarsa dizinin dışına çıkılmasın.
    const uint32_t oss = static_cast<uint32_t>(m_ornekleme) & 3U;
    uint32_t hamBasinc = 0U;
    sonuc = hamOku(static_cast<uint8_t>(BASINC_KOMUTU | (oss << 6U)), BASINC_SURESI_MS[oss], hamBasinc);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    // Sıcaklık ilk 16 bittedir; basınç, örnek sayısına göre 16 ile 19 bit arasıdır.
    return hesapla(m_kalibrasyon, hamSicaklik >> 8U, hamBasinc >> (8U - oss), oss, cikti);
}

Sonuc Bmp180Driver::hamOku(uint8_t komut, uint32_t sureMs, uint32_t& cikti) noexcept
{
    Sonuc sonuc = m_hat.yaz(ADRES, KOMUT_REGISTERI, &komut, 1U);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    m_gecikme.bekle(sureMs);

    uint8_t durum = 0U;
    sonuc = m_hat.oku(ADRES, KOMUT_REGISTERI, &durum, 1U);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    if ((durum & OLCUM_SURUYOR) != 0U)
    {
        return Sonuc::ZAMAN_ASIMI;
    }
    std::array<uint8_t, 3U> bayt{};
    sonuc = m_hat.oku(ADRES, SONUC_REGISTERI, bayt.data(), static_cast<uint32_t>(bayt.size()));
    if (sonuc == Sonuc::BASARILI)
    {
        cikti = (static_cast<uint32_t>(bayt[0]) << 16U) | (static_cast<uint32_t>(bayt[1]) << 8U) | bayt[2];
    }
    return sonuc;
}

} // namespace kupuydu::driver
