/**
 * @file    asiri_akim_korumasi.cpp
 * @brief   AsiriAkimKorumasi sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/asiri_akim_korumasi.hpp
 */
#include "alt_sistemler/guc/asiri_akim_korumasi.hpp"

namespace kupuydu::alt_sistemler
{

const char* yukKanaliAdi(YukKanali kanal) noexcept
{
    switch (kanal)
    {
    case YukKanali::RADYO:
        return "radyo";
    case YukKanali::ISITICI:
        return "isitici";
    case YukKanali::FAYDALI_YUK:
        return "faydali yuk";
    default:
        return "gecersiz";
    }
}

void AsiriAkimKorumasi::ilerlet(uint32_t gecenMs, const Olcumler* olcumler) noexcept
{
    for (uint32_t kanal = 0U; kanal < YUK_SAYISI; ++kanal)
    {
        Kayit& kayit = m_kayitlar[kanal];
        if (kayit.durum.kesik)
        {
            kesikYukuIlerlet(kayit, gecenMs); // Ölçüm yük kapalıyken alındı, bu turda denetlenmez.
        }
        else if (olcumler != nullptr)
        {
            acikYukuDenetle(kayit, gecenMs, (*olcumler)[kanal].akimUa);
        }
    }
}

void AsiriAkimKorumasi::kesikYukuIlerlet(Kayit& kayit, uint32_t gecenMs) noexcept
{
    kayit.sureMs += gecenMs;
    // Geçmeyen hatada iki saniyede bir denemek, kısa devreyi sürekli yeniden beslemek olurdu.
    const uint32_t bekleme = (kayit.artArda >= ART_ARDA_SINIRI) ? UZUN_BEKLEME_MS : BEKLEME_MS;
    if (kayit.sureMs >= bekleme)
    {
        kayit.durum.kesik = false;
        kayit.sureMs = 0U;
    }
}

void AsiriAkimKorumasi::acikYukuDenetle(Kayit& kayit, uint32_t gecenMs, int32_t akimUa) noexcept
{
    if (akimUa > ESIK_UA)
    {
        kayit.durum = {true, kayit.durum.olaySayisi + 1U, akimUa};
        ++kayit.artArda;
        kayit.sureMs = 0U;
        return;
    }
    kayit.sureMs += gecenMs;
    if (kayit.sureMs >= IYILESME_MS)
    {
        kayit.artArda = 0U;
    }
}

YukKorumaDurumlari AsiriAkimKorumasi::durumlar() const noexcept
{
    YukKorumaDurumlari sonuc;
    for (uint32_t kanal = 0U; kanal < YUK_SAYISI; ++kanal)
    {
        sonuc[kanal] = m_kayitlar[kanal].durum;
    }
    return sonuc;
}

} // namespace kupuydu::alt_sistemler
