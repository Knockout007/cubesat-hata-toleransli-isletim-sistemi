/**
 * @file    bit_hatasi_ureteci.hpp
 * @brief   Bellek hatalarının ne zaman ve hangi bite düşeceğini seed'den üretir.
 *
 * @details Aynı seed hep aynı diziyi verir; korumalı ve korumasız sistem böylece aynı hatalarla denenir.
 *          Yalnızca tamsayı kullanılır: kart ve PC aynı diziyi üretir.
 *
 *          Zaman ve yer iki ayrı rastgele diziden gelir. Hatalar arasındaki bekleme, sabit oranlı rastgele
 *          olaylara çok yakındır (üstel dağılım, 1/256 olay adımlarla). Oran değişince yalnızca hız değişir, hataların
 *          sırası ve yeri aynı kalır.
 *
 * @gereksinim G-09
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::enjeksiyon
{

class BitHatasiUreteci
{
  public:
    // Saniyede 20 satırdan fazlası log'u ve seri portu doldururdu.
    static constexpr uint32_t EN_COK_ORAN = 1200U;

    // Diziyi baştan başlatır. akis: aynı seed'den birbirinden bağımsız diziler türetir.
    // oran: dakikadaki ortalama hata. EN_COK_ORAN'dan büyükse ona indirilir, 0 ise hata üretilmez.
    void baslat(uint32_t seed, uint32_t akis, uint32_t oran) noexcept;

    // Diziyi bozmadan hızını değiştirir. 0 durdurur, sonraki oran kalınan yerden sürdürür.
    void oranAyarla(uint32_t oran) noexcept;

    // Geçen süreyi işler. Ardından olayAl() false dönene kadar çağrılır.
    void ilerlet(uint32_t gecenMs) noexcept;

    // Zamanı gelmiş bir hata varsa [0, bitSayisi) aralığından yerini yazar ve true döner.
    // bitSayisi 0 ise hep false döner.
    [[nodiscard]] bool olayAl(uint32_t bitSayisi, uint32_t& bit) noexcept;

    [[nodiscard]] bool calisiyorMu() const noexcept { return m_oran > 0U; }
    [[nodiscard]] uint32_t olaySayisi() const noexcept { return m_olaySayisi; }

  private:
    void siradakiniKur() noexcept;

    uint64_t m_zamanDurumu = 0U;
    uint64_t m_yerDurumu = 0U;
    uint64_t m_birikim = 0U; // Son hatadan beri geçen süre, orana göre ölçekli.
    uint64_t m_esik = 0U;    // Birikim buna ulaşınca hata düşer.
    uint32_t m_oran = 0U;
    uint32_t m_olaySayisi = 0U;
};

} // namespace kupuydu::enjeksiyon
