/**
 * @file    paket_muhru.cpp
 * @brief   PaketMuhru sınıfının gerçeklemesi.
 *
 * @bagimlilik guvenlik/paket_muhru.hpp
 */
#include "guvenlik/paket_muhru.hpp"

#include <array>
#include <type_traits>

namespace kupuydu::guvenlik
{

namespace
{

using telemetri::BaslikBaytlari;
using telemetri::Yuk;
using YukBaytlari = std::array<uint8_t, telemetri::EN_UZUN_YUK>;

static_assert(std::is_same_v<Etiket, decltype(telemetri::SifreliPaket::etiket)>);

Yuk yukYap(const YukBaytlari& baytlar, uint32_t uzunluk) noexcept
{
    Yuk yuk;
    for (uint32_t i = 0U; i < uzunluk; ++i)
    {
        static_cast<void>(yuk.ekle(baytlar[i])); // Uzunluk başka bir Yuk'ten gelir, dolmaz.
    }
    return yuk;
}

} // namespace

Sonuc PaketMuhru::muhurle(const telemetri::Paket& duz, telemetri::SifreliPaket& cikti) const noexcept
{
    cikti.baslik = {duz.tur, m_kimlik, duz.sayac};
    const BaslikBaytlari baslik = telemetri::baslikBaytlari(cikti.baslik);
    YukBaytlari sifreli{};
    const Sonuc sonuc = m_kanal.sifrele({m_kimlik, duz.sayac}, {baslik.data(), telemetri::BASLIK_BOYU},
                                        {duz.yuk.veri(), duz.yuk.boyut()}, sifreli.data(), cikti.etiket);
    cikti.yuk = yukYap(sifreli, duz.yuk.boyut());
    return sonuc;
}

Sonuc PaketMuhru::ac(const telemetri::SifreliPaket& paket, telemetri::Paket& cikti) const noexcept
{
    if (paket.baslik.cihaz != m_karsiKimlik)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    const BaslikBaytlari baslik = telemetri::baslikBaytlari(paket.baslik);
    YukBaytlari metin{};
    const Sonuc sonuc =
        m_kanal.coz({paket.baslik.cihaz, paket.baslik.sayac}, {baslik.data(), telemetri::BASLIK_BOYU},
                    {paket.yuk.veri(), paket.yuk.boyut()}, paket.etiket, metin.data());
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    cikti = {paket.baslik.tur, paket.baslik.sayac, yukYap(metin, paket.yuk.boyut())};
    return Sonuc::BASARILI;
}

} // namespace kupuydu::guvenlik
