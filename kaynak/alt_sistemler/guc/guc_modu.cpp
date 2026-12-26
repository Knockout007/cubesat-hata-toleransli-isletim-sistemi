/**
 * @file    guc_modu.cpp
 * @brief   Güç modu kuralının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/guc_modu.hpp
 */
#include "alt_sistemler/guc/guc_modu.hpp"

namespace kupuydu::alt_sistemler
{

GucModu modSec(GucModu mevcut, uint32_t dolulukBinde) noexcept
{
    // Düşüş her moddan aynı eşikle olur; ani düşüşte ara mod beklenmez.
    if (dolulukBinde < GucEsikleri::GUVENLIYE_GIRIS)
    {
        return GucModu::GUVENLI;
    }
    switch (mevcut)
    {
    case GucModu::NORMAL:
        return (dolulukBinde < GucEsikleri::DUSUK_GUCE_GIRIS) ? GucModu::DUSUK_GUC : GucModu::NORMAL;
    case GucModu::DUSUK_GUC:
        return (dolulukBinde >= GucEsikleri::DUSUK_GUCTEN_CIKIS) ? GucModu::NORMAL : GucModu::DUSUK_GUC;
    case GucModu::GUVENLI:
        // Yükler birer birer açılsın diye önce ara moda çıkılır.
        return (dolulukBinde >= GucEsikleri::GUVENLIDEN_CIKIS) ? GucModu::DUSUK_GUC : GucModu::GUVENLI;
    default:
        return GucModu::GUVENLI;
    }
}

GucModu enKisitli(GucModu a, GucModu b) noexcept
{
    const GucModu sonuc = (static_cast<uint8_t>(a) > static_cast<uint8_t>(b)) ? a : b;
    return (sonuc > GucModu::GUVENLI) ? GucModu::GUVENLI : sonuc;
}

GucModu kararVer(const KararGirdisi& girdi) noexcept
{
    return enKisitli(modSec(girdi.mod, girdi.dolulukBinde), girdi.enSerbest);
}

const char* gucModuAdi(GucModu mod) noexcept
{
    switch (mod)
    {
    case GucModu::NORMAL:
        return "NORMAL";
    case GucModu::DUSUK_GUC:
        return "DUSUK_GUC";
    case GucModu::GUVENLI:
        return "GUVENLI";
    default:
        return "GECERSIZ";
    }
}

} // namespace kupuydu::alt_sistemler
