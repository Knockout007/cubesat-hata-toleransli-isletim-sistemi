/**
 * @file    enjeksiyon_komutu.cpp
 * @brief   KomutOkuyucu sınıfının gerçeklemesi.
 *
 * @bagimlilik enjeksiyon/enjeksiyon_komutu.hpp
 */
#include "enjeksiyon/enjeksiyon_komutu.hpp"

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

} // namespace

Komut KomutOkuyucu::ekle(uint8_t bayt) noexcept
{
    const char harf = static_cast<char>(bayt);
    // Terminaller satırı \r, \n veya \r\n ile bitirir. Üçü de çalışır: \r\n'in ikincisi boş satır sayılır.
    if ((harf != '\r') && (harf != '\n'))
    {
        m_tasti = m_tasti || (m_satir.ekle(harf) != Sonuc::BASARILI);
        return Komut::YOK;
    }
    const Komut komut = m_tasti ? Komut::BILINMEYEN : satiriCoz();
    m_satir.temizle();
    m_tasti = false;
    return komut;
}

Komut KomutOkuyucu::satiriCoz() const noexcept
{
    if (m_satir.bosMu())
    {
        return Komut::YOK;
    }
    const std::string_view satir(m_satir.veri(), m_satir.boyut());
    for (const KomutAdi& aday : KOMUTLAR)
    {
        if (satir == aday.ad)
        {
            return aday.komut;
        }
    }
    return Komut::BILINMEYEN;
}

} // namespace kupuydu::enjeksiyon
