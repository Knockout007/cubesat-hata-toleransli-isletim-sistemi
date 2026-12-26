/**
 * @file    komut_suzgeci.hpp
 * @brief   Etiketi doğru ama eski olan komutları reddeder (replay koruması).
 *
 * @details Saldırgan şifreyi çözemese de geçerli bir komutu kaydedip sonra yeniden gönderebilir. Komut iki
 *          koşulla kabul edilir: sayacı, kabul edilen son komutunkinden büyük olmalı ve yükü uydunun şimdiki
 *          dönemiyle (guvenlik/nonce_sayaci.hpp) başlamalıdır.
 *
 *          Dönem koşulu olmasaydı kart her resetlendiğinde son sayacı unutur ve eski komutları kabul ederdi.
 *          Yer istasyonu dönemi telemetrinin sayacından öğrenir.
 *
 *          Dikkat: Kilitleme yapmaz, tek bir görev kullanmalıdır.
 *
 * @gereksinim G-08
 * @bagimlilik guvenlik/nonce_sayaci.hpp, hata_tolerans/tmr_degisken.hpp, telemetri/paket.hpp
 */
#pragma once

#include "guvenlik/nonce_sayaci.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "telemetri/paket.hpp"

#include <cstdint>

namespace kupuydu::guvenlik
{

class KomutSuzgeci
{
  public:
    static constexpr uint32_t DONEM_BOYU = 4U; // Komut yükünün başında, küçük bayt önce.

    explicit KomutSuzgeci(NonceSayaci& sayac) noexcept : m_sayac(sayac) {}

    KomutSuzgeci(const KomutSuzgeci&) = delete;
    KomutSuzgeci& operator=(const KomutSuzgeci&) = delete;

    // Komut yeniyse kaydeder, yükünün başındaki dönemi çıkarır ve true döner. Aynı komut ikinci kez kabul
    // edilmez. Yalnızca etiketi doğrulanmış paketle çağrılmalıdır. Reddedilen komut değişmez.
    [[nodiscard]] bool kabulEt(telemetri::Paket& komut) noexcept;

  private:
    [[nodiscard]] bool donemiDogruMu(const telemetri::Yuk& yuk) noexcept;

    NonceSayaci& m_sayac;
    hata_tolerans::TmrDegisken<uint64_t> m_sonKabul{0U};
};

} // namespace kupuydu::guvenlik
