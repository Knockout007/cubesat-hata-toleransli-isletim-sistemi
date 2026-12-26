/**
 * @file    nonce_sayaci.hpp
 * @brief   Giden her pakete, reset ve güç kesintisinden sonra bile tekrarlanmayan bir sayaç değeri verir.
 *
 * @details Aynı anahtarla aynı nonce iki kez kullanılırsa AES-GCM'in koruması çöker. Sayacın üst 32 biti
 *          dönem numarası, alt 32 biti o dönemdeki paket numarasıdır. Her açılış yeni bir dönem açtığı için
 *          sayaç, son paketin numarası hiçbir yere kaydedilmese de geri gitmez.
 *
 *          Çalışırken sayaç RAM'de TMR ile korunur. Üç kopya da farklılaşırsa eski değer tahmin edilmez, yeni
 *          bir döneme geçilir.
 *
 *          Dikkat: Kilitleme yapmaz, tek bir görev kullanmalıdır.
 *
 * @gereksinim G-02, G-08
 * @bagimlilik guvenlik/donem_defteri.hpp, hata_tolerans/tmr_degisken.hpp
 */
#pragma once

#include "guvenlik/donem_defteri.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::guvenlik
{

class NonceSayaci
{
  public:
    static constexpr uint32_t PAKET_BIT = 32U;

    explicit NonceSayaci(DonemDefteri& defter) noexcept : m_defter(defter) {}

    NonceSayaci(const NonceSayaci&) = delete;
    NonceSayaci& operator=(const NonceSayaci&) = delete;

    // Açılışta çağrılır ve açılan dönemi bildirir. Çağrılmazsa veya başarısız olursa sonraki() yeniden dener.
    // Dönüş kodları DonemDefteri::yeniDonem() ile aynıdır.
    [[nodiscard]] Sonuc yeniDonem(uint32_t& donem) noexcept;

    // Sıradaki değeri sayac'a yazar. Her değer bir kez verilir; kullanılmasa da geri alınmaz.
    // Dönüş: BASARILI; bellek hatası giderildiyse DUZELTILDI; yeni dönem gerekip de açılamadıysa DOLU veya
    //        DONANIM_HATASI (sayac değişmez, paket gönderilmemelidir).
    [[nodiscard]] Sonuc sonraki(uint64_t& sayac) noexcept;

    // Sürmekte olan dönemi yazar. Dönüş: BASARILI veya DUZELTILDI; dönem açılmadıysa GECERSIZ_PARAMETRE,
    // kopyalar
    //        kurtarılamıyorsa DUZELTILEMEDI (donem değişmez).
    [[nodiscard]] Sonuc donem(uint32_t& donem) noexcept;

  private:
    static constexpr uint64_t BASLAMADI = 0U; // Dönemler 1'den başladığı için geçerli bir sayaç 0 olamaz.

    DonemDefteri& m_defter;
    hata_tolerans::TmrDegisken<uint64_t> m_sonVerilen{BASLAMADI};
};

} // namespace kupuydu::guvenlik
