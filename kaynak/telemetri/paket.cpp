/**
 * @file    paket.cpp
 * @brief   Paketin çerçeveye çevrilmesi ve çözülmesi.
 *
 * @bagimlilik telemetri/paket.hpp, ortak/crc16.hpp
 */
#include "telemetri/paket.hpp"

#include "ortak/crc16.hpp"

#include <array>

namespace kupuydu::telemetri
{

namespace
{

constexpr uint32_t BAYT_BIT = 8U;

template <typename Hedef> void ekle(Hedef& hedef, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    for (uint32_t i = 0U; i < uzunluk; ++i)
    {
        static_cast<void>(hedef.ekle(veri[i])); // Kapasiteler en uzun pakete göredir, dolmaz.
    }
}

uint16_t ikiBaytOku(const uint8_t* veri) noexcept
{
    return static_cast<uint16_t>(veri[0] | (static_cast<uint32_t>(veri[1]) << BAYT_BIT));
}

} // namespace

Cerceve cerceveYap(const Paket& paket) noexcept
{
    SabitBuffer<uint8_t, EN_UZUN_PAKET> duz;
    const std::array<uint8_t, BASLIK_BOYU> baslik{PAKET_SURUMU, static_cast<uint8_t>(paket.tur),
                                                  static_cast<uint8_t>(paket.sira),
                                                  static_cast<uint8_t>(paket.sira >> BAYT_BIT)};
    ekle(duz, baslik.data(), BASLIK_BOYU);
    ekle(duz, paket.yuk.veri(), paket.yuk.boyut());
    const uint16_t crc = Crc16::hesapla(duz.veri(), duz.boyut());
    const std::array<uint8_t, CRC_BOYU> son{static_cast<uint8_t>(crc), static_cast<uint8_t>(crc >> BAYT_BIT)};
    ekle(duz, son.data(), CRC_BOYU);

    std::array<uint8_t, EN_UZUN_KODLU> kodlu{};
    // Boy sınırları derleme zamanında denetlendiği için kodlama başarısız olamaz.
    static_cast<void>(Cobs::kodla(duz.veri(), duz.boyut(), kodlu.data(), EN_UZUN_KODLU));
    Cerceve cerceve;
    ekle(cerceve, &CERCEVE_SINIRI, 1U);
    ekle(cerceve, kodlu.data(), duz.boyut() + Cobs::EK_BAYT);
    ekle(cerceve, &CERCEVE_SINIRI, 1U);
    return cerceve;
}

Sonuc cerceveCoz(const uint8_t* kodlu, uint32_t uzunluk, Paket& cikti) noexcept
{
    constexpr uint32_t EN_KISA_KODLU = BASLIK_BOYU + CRC_BOYU + Cobs::EK_BAYT;
    if ((uzunluk < EN_KISA_KODLU) || (uzunluk > EN_UZUN_KODLU))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    std::array<uint8_t, EN_UZUN_PAKET> duz{};
    const Sonuc sonuc = Cobs::coz(kodlu, uzunluk, duz.data(), EN_UZUN_PAKET);
    if (sonuc != Sonuc::BASARILI)
    {
        return sonuc;
    }
    const uint32_t crcYeri = uzunluk - Cobs::EK_BAYT - CRC_BOYU;
    if (Crc16::hesapla(duz.data(), crcYeri) != ikiBaytOku(&duz[crcYeri]))
    {
        return Sonuc::DUZELTILEMEDI;
    }
    if (duz[0] != PAKET_SURUMU)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    cikti.tur = static_cast<PaketTuru>(duz[1]); // Bilinmeyen tür olabilir; kullanan taraf denetler.
    cikti.sira = ikiBaytOku(&duz[2]);
    cikti.yuk.temizle();
    ekle(cikti.yuk, &duz[BASLIK_BOYU], crcYeri - BASLIK_BOYU);
    return Sonuc::BASARILI;
}

} // namespace kupuydu::telemetri
