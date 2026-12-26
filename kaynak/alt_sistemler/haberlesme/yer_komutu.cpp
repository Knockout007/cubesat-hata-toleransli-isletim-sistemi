/**
 * @file    yer_komutu.cpp
 * @brief   Komut denetiminin gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/haberlesme/yer_komutu.hpp, alt_sistemler/guc/guc_modu.hpp,
 *             enjeksiyon/enjeksiyon_komutu.hpp
 */
#include "alt_sistemler/haberlesme/yer_komutu.hpp"

#include "alt_sistemler/guc/guc_modu.hpp"
#include "enjeksiyon/enjeksiyon_komutu.hpp"

namespace kupuydu::alt_sistemler
{

namespace
{

bool tekDegerMi(const telemetri::Yuk& yuk, uint8_t enBuyuk) noexcept
{
    return (yuk.boyut() == 1U) && (yuk.veri()[0] <= enBuyuk);
}

// Satır sonu da reddedilir: tek pakette ikinci bir komut gizlenemesin.
bool metinMi(const telemetri::Yuk& yuk) noexcept
{
    if (yuk.bosMu() || (yuk.boyut() > enjeksiyon::KomutOkuyucu::EN_UZUN_KOMUT))
    {
        return false;
    }
    for (uint32_t i = 0U; i < yuk.boyut(); ++i)
    {
        const uint8_t harf = yuk.veri()[i];
        if ((harf < static_cast<uint8_t>(' ')) || (harf > static_cast<uint8_t>('~')))
        {
            return false;
        }
    }
    return true;
}

} // namespace

bool komutGecerliMi(const telemetri::Paket& paket) noexcept
{
    switch (paket.tur)
    {
    case telemetri::PaketTuru::DURUM_ISTE:
        return paket.yuk.bosMu();
    case telemetri::PaketTuru::MOD_SINIRLA:
        return tekDegerMi(paket.yuk, static_cast<uint8_t>(GucModu::GUVENLI));
    case telemetri::PaketTuru::FAYDALI_YUKU_AC:
    case telemetri::PaketTuru::GUNESE_AL:
        return tekDegerMi(paket.yuk, 1U);
    case telemetri::PaketTuru::HATA_ENJEKTE_ET:
        return metinMi(paket.yuk);
    default:
        return false;
    }
}

} // namespace kupuydu::alt_sistemler
