/**
 * @file    batarya_modeli.hpp
 * @brief   Simüle edilmiş batarya: ölçülen tüketimi düşer, güneşte panel gücünü ekler.
 *
 * @details Düzenekte gerçek batarya ve güneş paneli yoktur (DEGERLENDIRME D8). Tüketim gerçek ölçümdür,
 *          enerji bütçesi modeldir. Enerji, bozulursa mod kararını yanıltacağı için TMR ile saklanır.
 *
 * @gereksinim G-02, G-04, G-09
 * @bagimlilik hata_tolerans/paylasilan_tmr.hpp
 */
#pragma once

#include "hata_tolerans/paylasilan_tmr.hpp"
#include "ortak/kilit.hpp"

#include <cstdint>

namespace kupuydu::alt_sistemler
{

class BataryaModeli
{
  public:
    // 90 saniyelik yörüngeye göre seçildi: 3 yük (yaklaşık 60 mW) açıkken 30 saniyelik gölgede üç mod da
    // görülür, 60 saniyelik güneşte batarya yeniden dolar. LED'lerin gerçek akımı ölçülünce ayarlanacak.
    static constexpr int32_t KAPASITE_UJ = 1'800'000;
    static constexpr int32_t PANEL_UW = 100'000;

    explicit BataryaModeli(IKilit& kilit) noexcept : m_enerjiUj(KAPASITE_UJ, kilit) {}

    // Geçen süre için enerji hesabını günceller. Yalnızca tek bir görev çağırır.
    void ilerlet(uint32_t gecenMs, int32_t tuketimUw, bool guneste) noexcept;

    // Doluluk, binde. Değer kurtarılamaz biçimde bozulduysa batarya boş sayılır: yanılmanın güvenli yönü
    // budur.
    [[nodiscard]] uint32_t dolulukBinde() noexcept;

  private:
    friend class enjeksiyon::KritikDegiskenler;

    [[nodiscard]] int32_t enerjiUj() noexcept;

    hata_tolerans::PaylasilanTmr<int32_t> m_enerjiUj;
};

} // namespace kupuydu::alt_sistemler
