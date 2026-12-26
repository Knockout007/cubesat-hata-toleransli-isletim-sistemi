/**
 * @file    paket.cpp
 * @brief   Paketin çerçeveye çevrilmesi ve çözülmesi.
 *
 * @bagimlilik telemetri/paket.hpp, ortak/crc16.hpp
 */
#include "telemetri/paket.hpp"

#include "ortak/crc16.hpp"

#include <algorithm>
#include <array>

namespace kupuydu::telemetri
{

namespace
{

constexpr uint32_t BAYT_BIT = 8U;

// Başlıktaki alanların yerleri ve boyları.
constexpr uint32_t TUR_YERI = 1U;
constexpr uint32_t CIHAZ_YERI = 2U;
constexpr uint32_t CIHAZ_BOYU = 4U;
constexpr uint32_t SAYAC_YERI = 6U;
constexpr uint32_t SAYAC_BOYU = 8U;
static_assert(SAYAC_YERI + SAYAC_BOYU == BASLIK_BOYU);

template <typename Hedef> void ekle(Hedef& hedef, const uint8_t* veri, uint32_t uzunluk) noexcept
{
    for (uint32_t i = 0U; i < uzunluk; ++i)
    {
        static_cast<void>(hedef.ekle(veri[i])); // Kapasiteler en uzun pakete göredir, dolmaz.
    }
}

// Sayının verilen sayıda baytını küçük bayt önce yazar.
void sayiYaz(uint8_t* hedef, uint64_t deger, uint32_t bayt) noexcept
{
    for (uint32_t i = 0U; i < bayt; ++i)
    {
        hedef[i] = static_cast<uint8_t>(deger >> (i * BAYT_BIT));
    }
}

uint64_t sayiOku(const uint8_t* veri, uint32_t bayt) noexcept
{
    uint64_t deger = 0U;
    for (uint32_t i = 0U; i < bayt; ++i)
    {
        deger |= static_cast<uint64_t>(veri[i]) << (i * BAYT_BIT);
    }
    return deger;
}

} // namespace

BaslikBaytlari baslikBaytlari(const Baslik& baslik) noexcept
{
    BaslikBaytlari baytlar{};
    baytlar[0] = PAKET_SURUMU;
    baytlar[TUR_YERI] = static_cast<uint8_t>(baslik.tur);
    sayiYaz(&baytlar[CIHAZ_YERI], baslik.cihaz, CIHAZ_BOYU);
    sayiYaz(&baytlar[SAYAC_YERI], baslik.sayac, SAYAC_BOYU);
    return baytlar;
}

Cerceve cerceveYap(const SifreliPaket& paket) noexcept
{
    SabitBuffer<uint8_t, EN_UZUN_PAKET> duz;
    ekle(duz, baslikBaytlari(paket.baslik).data(), BASLIK_BOYU);
    ekle(duz, paket.yuk.veri(), paket.yuk.boyut());
    ekle(duz, paket.etiket.data(), ETIKET_BOYU);
    std::array<uint8_t, CRC_BOYU> crc{};
    sayiYaz(crc.data(), Crc16::hesapla(duz.veri(), duz.boyut()), CRC_BOYU);
    ekle(duz, crc.data(), CRC_BOYU);

    std::array<uint8_t, EN_UZUN_KODLU> kodlu{};
    // Boy sınırları derleme zamanında denetlendiği için kodlama başarısız olamaz.
    static_cast<void>(Cobs::kodla(duz.veri(), duz.boyut(), kodlu.data(), EN_UZUN_KODLU));
    Cerceve cerceve;
    ekle(cerceve, &CERCEVE_SINIRI, 1U);
    ekle(cerceve, kodlu.data(), duz.boyut() + Cobs::EK_BAYT);
    ekle(cerceve, &CERCEVE_SINIRI, 1U);
    return cerceve;
}

Sonuc cerceveCoz(const uint8_t* kodlu, uint32_t uzunluk, SifreliPaket& cikti) noexcept
{
    constexpr uint32_t EN_KISA_KODLU = BASLIK_BOYU + ETIKET_BOYU + CRC_BOYU + Cobs::EK_BAYT;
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
    if (Crc16::hesapla(duz.data(), crcYeri) != sayiOku(&duz[crcYeri], CRC_BOYU))
    {
        return Sonuc::DUZELTILEMEDI;
    }
    if (duz[0] != PAKET_SURUMU)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    const uint32_t etiketYeri = crcYeri - ETIKET_BOYU;
    cikti.baslik.tur = static_cast<PaketTuru>(duz[TUR_YERI]); // Bilinmeyen tür olabilir; kullanan denetler.
    cikti.baslik.cihaz = static_cast<uint32_t>(sayiOku(&duz[CIHAZ_YERI], CIHAZ_BOYU));
    cikti.baslik.sayac = sayiOku(&duz[SAYAC_YERI], SAYAC_BOYU);
    cikti.yuk.temizle();
    ekle(cikti.yuk, &duz[BASLIK_BOYU], etiketYeri - BASLIK_BOYU);
    std::copy_n(&duz[etiketYeri], ETIKET_BOYU, cikti.etiket.begin());
    return Sonuc::BASARILI;
}

} // namespace kupuydu::telemetri
