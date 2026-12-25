/**
 * @file    crc16.hpp
 * @brief   Paketlerin yolda bozulup bozulmadığını anlamak için CRC-16/CCITT hesaplayıcı.
 *
 * @details Gönderen, verinin CRC'sini paketin sonuna ekler; alan taraf aynı hesabı yapıp karşılaştırır.
 *          CRC hatayı yalnızca algılar, düzeltmez: bozuk paket atılır.
 *          Çeşit: CRC-16/CCITT-FALSE (polinom 0x1021, başlangıç 0xFFFF, bit ters çevirme yok).
 *          Python karşılığı: binascii.crc_hqx(veri, 0xFFFF).
 *
 *          Sınırlama: kasıtlı değişikliğe karşı koruma vermez, CRC'yi herkes yeniden hesaplayabilir.
 *          O iş AES-GCM etiketinindir (K-006).
 *
 * @gereksinim G-05
 * @bagimlilik ortak/dogrula.hpp
 */
#pragma once

#include <cstdint>

namespace kupuydu
{

class Crc16
{
  public:
    // Tek parça verinin CRC'sini döndürür.
    [[nodiscard]] static uint16_t hesapla(const uint8_t* veri, uint32_t uzunluk) noexcept;

    // Hesaba veri ekler. UART'tan parça parça gelen paketi ayrı bir yerde biriktirmeden denetlemeyi sağlar.
    void ekle(const uint8_t* veri, uint32_t uzunluk) noexcept;
    void ekle(uint8_t bayt) noexcept;

    // Şimdiye kadar eklenen verinin CRC'si.
    [[nodiscard]] uint16_t deger() const noexcept { return m_deger; }

    void sifirla() noexcept { m_deger = BASLANGIC; }

  private:
    // 0 değil: sıfırla başlasaydı paketin başına eklenen veya düşen sıfır baytlar fark edilmezdi.
    static constexpr uint16_t BASLANGIC = 0xFFFFU;

    uint16_t m_deger = BASLANGIC;
};

} // namespace kupuydu
