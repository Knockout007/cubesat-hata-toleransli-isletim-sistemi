/**
 * @file    reset_kaydi.cpp
 * @brief   ResetKaydi sınıfının gerçeklemesi.
 *
 * @bagimlilik hata_tolerans/reset_kaydi.hpp
 */
#include "hata_tolerans/reset_kaydi.hpp"

#include "hata_tolerans/cogunluk.hpp"

namespace kupuydu::hata_tolerans
{

const char* resetNedeniAdi(ResetNedeni neden) noexcept
{
    switch (neden)
    {
    case ResetNedeni::GUC_ACILISI:
        return "guc acilisi";
    case ResetNedeni::RESET_DUGMESI:
        return "reset dugmesi";
    case ResetNedeni::DONANIM_WATCHDOG:
        return "donanim watchdog'u";
    case ResetNedeni::YAZILIM:
        return "yazilim";
    case ResetNedeni::DUSUK_GERILIM:
        return "dusuk gerilim";
    default:
        return "bilinmiyor";
    }
}

AcilisDurumu ResetKaydi::acilisiKaydet(ResetNedeni neden) noexcept
{
    // Boot sayacı yalnızca bilgidir; kurtarılamıyorsa baştan saymak zararsızdır.
    uint32_t bootSayisi = 0U;
    static_cast<void>(oyla(BOOT_SAYISI_YERI, bootSayisi));
    ++bootSayisi;

    uint32_t hizliReset = 0U;
    if (!insanMudahalesiMi(neden))
    {
        const Sonuc sonuc = oyla(HIZLI_RESET_YERI, hizliReset);
        const bool sayilabilir = kullanilabilirMi(sonuc) && (hizliReset < HIZLI_RESET_SINIRI);
        hizliReset = sayilabilir ? (hizliReset + 1U) : HIZLI_RESET_SINIRI;
    }

    ucKopyaYaz(BOOT_SAYISI_YERI, bootSayisi);
    ucKopyaYaz(HIZLI_RESET_YERI, hizliReset);
    return {bootSayisi, hizliReset, hizliReset >= HIZLI_RESET_SINIRI};
}

void ResetKaydi::kararliCalisiyor() noexcept
{
    ucKopyaYaz(HIZLI_RESET_YERI, 0U);
}

bool ResetKaydi::insanMudahalesiMi(ResetNedeni neden) noexcept
{
    switch (neden)
    {
    case ResetNedeni::GUC_ACILISI:
    case ResetNedeni::RESET_DUGMESI:
        return true;
    default:
        return false;
    }
}

Sonuc ResetKaydi::oyla(uint32_t yer, uint32_t& cikti) const noexcept
{
    const uint32_t kopyalar[] = {m_bellek.oku(yer), m_bellek.oku(yer + 1U), m_bellek.oku(yer + 2U)};
    const Cogunluk cogunluk =
        cogunlukBul([&kopyalar](uint32_t a, uint32_t b) { return kopyalar[a] == kopyalar[b]; });
    if (kullanilabilirMi(cogunluk.sonuc))
    {
        cikti = kopyalar[cogunluk.kazanan];
    }
    return cogunluk.sonuc;
}

void ResetKaydi::ucKopyaYaz(uint32_t yer, uint32_t deger) noexcept
{
    for (uint32_t kopya = 0U; kopya < 3U; ++kopya)
    {
        m_bellek.yaz(yer + kopya, deger);
    }
}

} // namespace kupuydu::hata_tolerans
