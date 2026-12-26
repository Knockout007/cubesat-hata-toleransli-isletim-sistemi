/**
 * @file    ina3221_driver.cpp
 * @brief   Ina3221Driver sınıfının gerçeklemesi. Register'lar: TI INA3221 veri sayfası (SBOS576).
 *
 * @bagimlilik driver/ina3221_driver.hpp, ortak/dogrula.hpp
 */
#include "driver/ina3221_driver.hpp"

#include "ortak/dogrula.hpp"

#include <array>

namespace kupuydu::driver
{

namespace
{

constexpr uint8_t AYAR_REGISTERI = 0x00U;
constexpr uint8_t ILK_SONT_REGISTERI = 0x01U; // Kanal başına iki register: şönt, ardından gerilim.
constexpr uint8_t ILK_GERILIM_REGISTERI = 0x02U;
constexpr uint8_t KANAL_ADIMI = 2U;
constexpr uint8_t URETICI_REGISTERI = 0xFEU;

constexpr uint16_t URETICI_KIMLIGI = 0x5449U; // ASCII "TI"

// Üç kanal açık, sürekli ölçüm, ölçüm başına 1,1 ms ve 16 ölçümün ortalaması: üç kanal yaklaşık 106 ms'de
// yenilenir. Ortalama, tek bir gürültülü ölçümün güç modunu değiştirmesini zorlaştırır.
constexpr uint16_t AYAR = 0x7527U;

constexpr int32_t SONT_ADIMI_UV = 40;
constexpr int32_t GERILIM_ADIMI_MV = 8;
constexpr int32_t BOS_BITLER = 8; // Ölçüm 16 bitin üst 13 bitindedir, alttaki 3 bit boştur.
constexpr int32_t BINDE = 1000;

// İki register türü de ikiye tümleyen işaretli sayıdır.
int32_t adimSayisi(uint16_t ham) noexcept
{
    return static_cast<int16_t>(ham) / BOS_BITLER;
}

} // namespace

Ina3221Driver::Ina3221Driver(II2c& hat, uint8_t adres, uint32_t sontMohm) noexcept
    : m_hat(hat), m_adres(adres), m_sontMohm(static_cast<int32_t>(sontMohm))
{
    KUPUYDU_DOGRULA(m_sontMohm > 0);
}

Sonuc Ina3221Driver::oku(uint32_t kanal, GucOlcumu& cikti) noexcept
{
    if (kanal >= KANAL_SAYISI)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    Sonuc sonuc = m_hazir ? Sonuc::BASARILI : hazirla();
    if (sonuc == Sonuc::BASARILI)
    {
        sonuc = olc(kanal, cikti);
    }
    m_hazir = (sonuc == Sonuc::BASARILI);
    return sonuc;
}

Sonuc Ina3221Driver::hazirla() noexcept
{
    uint16_t kimlik = 0U;
    const Sonuc sonuc = registerOku(URETICI_REGISTERI, kimlik);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    if (kimlik != URETICI_KIMLIGI)
    {
        return Sonuc::DONANIM_HATASI;
    }
    const std::array<uint8_t, 2U> ayar{static_cast<uint8_t>(AYAR >> 8U), static_cast<uint8_t>(AYAR & 0xFFU)};
    return m_hat.yaz(m_adres, AYAR_REGISTERI, ayar.data(), static_cast<uint32_t>(ayar.size()));
}

Sonuc Ina3221Driver::olc(uint32_t kanal, GucOlcumu& cikti) noexcept
{
    const uint8_t kayma = static_cast<uint8_t>(kanal * KANAL_ADIMI);
    uint16_t sont = 0U;
    Sonuc sonuc = registerOku(static_cast<uint8_t>(ILK_SONT_REGISTERI + kayma), sont);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    uint16_t gerilim = 0U;
    sonuc = registerOku(static_cast<uint8_t>(ILK_GERILIM_REGISTERI + kayma), gerilim);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    cikti.gerilimMv = adimSayisi(gerilim) * GERILIM_ADIMI_MV;
    cikti.akimUa = (adimSayisi(sont) * SONT_ADIMI_UV * BINDE) / m_sontMohm;
    return Sonuc::BASARILI;
}

Sonuc Ina3221Driver::registerOku(uint8_t registerNo, uint16_t& cikti) noexcept
{
    std::array<uint8_t, 2U> bayt{};
    const Sonuc sonuc = m_hat.oku(m_adres, registerNo, bayt.data(), static_cast<uint32_t>(bayt.size()));
    if (sonuc == Sonuc::BASARILI)
    {
        cikti = static_cast<uint16_t>((bayt[0] << 8U) | bayt[1]);
    }
    return sonuc;
}

} // namespace kupuydu::driver
