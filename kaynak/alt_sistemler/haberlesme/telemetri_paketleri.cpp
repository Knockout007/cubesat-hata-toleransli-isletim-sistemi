/**
 * @file    telemetri_paketleri.cpp
 * @brief   Telemetri paketlerinin bayt bayt yazılması.
 *
 * @bagimlilik alt_sistemler/haberlesme/telemetri_paketleri.hpp
 */
#include "alt_sistemler/haberlesme/telemetri_paketleri.hpp"

namespace kupuydu::alt_sistemler
{

namespace
{

constexpr uint8_t GUNESTE_BITI = 0x01U;
constexpr uint8_t FAYDALI_YUK_BITI = 0x02U;

constexpr uint32_t DURUM_BOYU = 21U + (driver::IGucOlcer::KANAL_SAYISI * 8U);
static_assert(DURUM_BOYU <= telemetri::EN_UZUN_YUK);

// Sayıyı küçük bayt önce yazar. Yapı olduğu gibi kopyalanmaz: derleyicinin araya koyduğu boşluklar karşı
// tarafta tutmazdı.
template <uint32_t BAYT> void yaz(telemetri::Yuk& yuk, uint64_t deger) noexcept
{
    constexpr uint32_t BAYT_BIT = 8U;
    for (uint32_t i = 0U; i < BAYT; ++i)
    {
        static_cast<void>(yuk.ekle(static_cast<uint8_t>(deger >> (i * BAYT_BIT))));
    }
}

} // namespace

telemetri::Yuk durumYuku(const DurumBilgisi& bilgi) noexcept
{
    telemetri::Yuk yuk;
    yaz<4U>(yuk, bilgi.zamanMs);
    yaz<1U>(yuk, static_cast<uint32_t>(bilgi.guc.mod));
    yaz<1U>(yuk, (bilgi.guc.guneste ? GUNESTE_BITI : 0U) | (bilgi.faydaliYukAcik ? FAYDALI_YUK_BITI : 0U));
    yaz<2U>(yuk, bilgi.guc.dolulukBinde);
    yaz<1U>(yuk, static_cast<uint32_t>(bilgi.guc.olcumSonucu));
    yaz<4U>(yuk, bilgi.atilanKayit);
    yaz<4U>(yuk, bilgi.bozukCerceve);
    yaz<4U>(yuk, bilgi.reddedilenPaket);
    for (const driver::GucOlcumu& kanal : bilgi.guc.kanallar)
    {
        yaz<4U>(yuk, static_cast<uint32_t>(kanal.gerilimMv));
        yaz<4U>(yuk, static_cast<uint32_t>(kanal.akimUa));
    }
    return yuk;
}

telemetri::Yuk faydaliYukYuku(const telemetri::TelemetriKaydi& kayit) noexcept
{
    telemetri::Yuk yuk;
    yaz<4U>(yuk, kayit.zamanMs);
    yaz<1U>(yuk, static_cast<uint32_t>(kayit.sonuc));
    yaz<4U>(yuk, static_cast<uint32_t>(kayit.olcum.sicaklikOndaC));
    yaz<4U>(yuk, static_cast<uint32_t>(kayit.olcum.basincPa));
    return yuk;
}

telemetri::Yuk cevapYuku(const telemetri::Paket& komut, Sonuc sonuc) noexcept
{
    telemetri::Yuk yuk;
    yaz<8U>(yuk, komut.sayac);
    yaz<1U>(yuk, static_cast<uint32_t>(komut.tur));
    yaz<1U>(yuk, static_cast<uint32_t>(sonuc));
    return yuk;
}

} // namespace kupuydu::alt_sistemler
