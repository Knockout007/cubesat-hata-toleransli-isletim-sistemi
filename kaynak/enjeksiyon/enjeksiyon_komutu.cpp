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
    {"hata tasma", Komut::TASMA},
    {"hata yaz kod", Komut::YAZMA_KOD},
    {"hata yaz kritik", Komut::YAZMA_KRITIK},
    {"hata hardfault", Komut::HARDFAULT},
    {"hata denetleyici", Komut::DENETLEYICI},
    {"sayac sifirla", Komut::SAYAC_SIFIRLA},
};

// Sonuna kopya veya yük numarası (1, 2 veya 3) yazılan komutlar.
constexpr KomutAdi KOPYA_KOMUTLARI[] = {
    {"hata girdi ", Komut::GUC_GIRDI},
    {"hata durum ", Komut::GUC_DURUM},
    {"hata kopya ", Komut::GUC_DONGU},
    {"hata akim ", Komut::ASIRI_AKIM},
};

// Satırın ilk kelimesini döndürür ve satırdan çıkarır.
std::string_view kelimeAl(std::string_view& satir) noexcept
{
    const std::size_t bosluk = satir.find(' ');
    const std::string_view kelime = satir.substr(0U, bosluk);
    satir = (bosluk == std::string_view::npos) ? std::string_view{} : satir.substr(bosluk + 1U);
    return kelime;
}

// Dönüş: kelime yalnızca rakamlardan oluşuyor ve 32 bite sığıyorsa true.
bool sayiCoz(std::string_view kelime, uint32_t& cikti) noexcept
{
    uint64_t deger = 0U;
    for (const char harf : kelime)
    {
        if ((harf < '0') || (harf > '9'))
        {
            return false;
        }
        deger = (deger * 10U) + static_cast<uint32_t>(harf - '0');
        if (deger > UINT32_MAX)
        {
            return false;
        }
    }
    cikti = static_cast<uint32_t>(deger);
    return !kelime.empty();
}

// Kelime iki addan biriyse sırasını yazar ve true döner.
bool secenekCoz(std::string_view kelime, std::string_view ilk, std::string_view ikinci,
                uint8_t& sira) noexcept
{
    sira = (kelime == ikinci) ? 1U : 0U;
    return (kelime == ilk) || (kelime == ikinci);
}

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
    const KomutIstegi istek = m_tasti ? KomutIstegi{Komut::BILINMEYEN, 0U, {}} : satiriCoz();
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
            return {aday.komut, 0U, {}};
        }
    }
    for (const KomutAdi& aday : KOPYA_KOMUTLARI)
    {
        const std::size_t adBoyu = aday.ad.size();
        if ((satir.size() == (adBoyu + 1U)) && (satir.substr(0U, adBoyu) == aday.ad) &&
            (satir.back() >= '1') && (satir.back() <= '3'))
        {
            return {aday.komut, static_cast<uint32_t>(satir.back() - '1'), {}};
        }
    }
    return bitHatasiCoz(satir);
}

KomutIstegi KomutOkuyucu::bitHatasiCoz(std::string_view satir) noexcept
{
    uint8_t tur = 0U;
    uint8_t bolge = 0U;
    KomutIstegi istek{Komut::BIT_HATASI, 0U, {}};
    bool gecerli = secenekCoz(kelimeAl(satir), "seu", "mbu", tur);
    gecerli = secenekCoz(kelimeAl(satir), "ecc", "tmr", bolge) && gecerli;
    gecerli = sayiCoz(kelimeAl(satir), istek.bitHatasi.oran) && gecerli;
    istek.bitHatasi.seedVar = !satir.empty();
    if (istek.bitHatasi.seedVar)
    {
        gecerli = sayiCoz(satir, istek.bitHatasi.seed) && gecerli;
    }
    istek.bitHatasi.tur = static_cast<HataTuru>(tur);
    istek.bitHatasi.bolge = static_cast<HataBolgesi>(bolge);
    return gecerli ? istek : KomutIstegi{Komut::BILINMEYEN, 0U, {}};
}

} // namespace kupuydu::enjeksiyon
