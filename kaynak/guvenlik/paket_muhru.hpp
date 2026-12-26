/**
 * @file    paket_muhru.hpp
 * @brief   Paketi göndermeden önce şifreler, gelen paketi kimden geldiğine bakarak açar.
 *
 * @details Nonce başlıktaki cihaz kimliği ile sayaçtır, ayrıca gönderilmez. Her uç yalnızca karşı ucun
 *          kimliğini taşıyan paketi açar; kendi yayını ona geri yansıtılırsa anahtar doğru olsa da reddedilir.
 *
 *          Sınırlama: Tekrarlanan paketi bu sınıf fark etmez, sayaca bakan taraf reddeder.
 *
 * @gereksinim G-08
 * @bagimlilik guvenlik/guvenli_kanal.hpp, telemetri/paket.hpp
 */
#pragma once

#include "guvenlik/guvenli_kanal.hpp"
#include "ortak/sonuc.hpp"
#include "telemetri/paket.hpp"

#include <cstdint>

namespace kupuydu::guvenlik
{

// Yer istasyonu aynı değerleri kullanır (araclar/yer_istasyonu/cekirdek/muhur.py).
constexpr uint32_t UYDU_KIMLIGI = 1U;
constexpr uint32_t YER_KIMLIGI = 2U;

class PaketMuhru
{
  public:
    constexpr PaketMuhru(const GuvenliKanal& kanal, uint32_t kimlik, uint32_t karsiKimlik) noexcept
        : m_kanal(kanal), m_kimlik(kimlik), m_karsiKimlik(karsiKimlik)
    {
    }

    // Dönüş: BASARILI veya DONANIM_HATASI (cikti gönderilmemelidir).
    // Dikkat: duz.sayac daha önce hiç kullanılmamış olmalıdır (NonceSayaci).
    [[nodiscard]] Sonuc muhurle(const telemetri::Paket& duz, telemetri::SifreliPaket& cikti) const noexcept;

    // Dönüş: BASARILI; gönderen beklenen uç değilse GECERSIZ_PARAMETRE; etiket tutmuyorsa DUZELTILEMEDI.
    //        Hatada cikti değişmez.
    [[nodiscard]] Sonuc ac(const telemetri::SifreliPaket& paket, telemetri::Paket& cikti) const noexcept;

  private:
    const GuvenliKanal& m_kanal;
    const uint32_t m_kimlik;
    const uint32_t m_karsiKimlik;
};

} // namespace kupuydu::guvenlik
