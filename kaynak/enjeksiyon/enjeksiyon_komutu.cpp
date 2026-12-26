/**
 * @file    enjeksiyon_komutu.cpp
 * @brief   KomutOkuyucu sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/enjeksiyon_komutu.hpp
 */
#include "enjeksiyon/enjeksiyon_komutu.hpp"

#include <cstddef>
#include <string_view>

namespace kupuydu::enjeksiyon
{

namespace
{

struct KomutAdi
{
    std::string_view ad;
    Komut komut;
};

constexpr KomutAdi KOMUTLAR[] = {
    {"hata dongu", Komut::DONGU},
    {"hata bloke", Komut::BLOKE},
    {"hata hardfault", Komut::HARDFAULT},
    {"hata denetleyici", Komut::DENETLEYICI},
    {"sayac sifirla", Komut::SAYAC_SIFIRLA},
};

// Sonuna kopya numarası (1, 2 veya 3) yazılan komutlar.
constexpr KomutAdi KOPYA_KOMUTLARI[] = {
    {"hata girdi ", Komut::GUC_GIRDI},
    {"hata durum ", Komut::GUC_DURUM},
    {"hata kopya ", Komut::GUC_DONGU},
};

} // namespace

KomutIstegi KomutOkuyucu::ekle(uint8_t bayt) noexcept
{
    const char harf = static_cast<char>(bayt);
    // Terminaller satırı \r, \n veya \r\n ile bitirir. Üçü de çalışır: \r\n'in ikincisi boş satır sayılır.
    if ((harf != '\r') && (harf != '\n'))
    {
        m_tasti = m_tasti || (m_satir.ekle(harf) != Sonuc::BASARILI);
        return {};
    }
    const KomutIstegi istek = m_tasti ? KomutIstegi{Komut::BILINMEYEN, 0U} : satiriCoz();
    m_satir.temizle();
    m_tasti = false;
    return istek;
}

KomutIstegi KomutOkuyucu::satiriCoz() const noexcept
{
    if (m_satir.bosMu())
    {
        return {};
    }
    const std::string_view satir(m_satir.veri(), m_satir.boyut());
    for (const KomutAdi& aday : KOMUTLAR)
    {
        if (satir == aday.ad)
        {
            return {aday.komut, 0U};
        }
    }
    for (const KomutAdi& aday : KOPYA_KOMUTLARI)
    {
        const std::size_t adBoyu = aday.ad.size();
        if ((satir.size() == (adBoyu + 1U)) && (satir.substr(0U, adBoyu) == aday.ad) &&
            (satir.back() >= '1') && (satir.back() <= '3'))
        {
            return {aday.komut, static_cast<uint32_t>(satir.back() - '1')};
        }
    }
    return {Komut::BILINMEYEN, 0U};
}

} // namespace kupuydu::enjeksiyon
