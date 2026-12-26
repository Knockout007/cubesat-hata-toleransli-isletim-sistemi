/**
 * @file    yer_komutu.hpp
 * @brief   Yer istasyonundan gelen paketin geçerli bir komut olup olmadığını denetler.
 *
 * @details Doğru anahtarla gelen bir paket yine de anlamsız olabilir (ör. olmayan bir güç modu). Komut,
 *          uygulanmadan önce burada baştan sona denetlenir; geçerliyse yükün içeriğine güvenilebilir.
 *
 * @gereksinim G-05
 * @bagimlilik telemetri/paket.hpp
 */
#pragma once

#include "telemetri/paket.hpp"

namespace kupuydu::alt_sistemler
{

// Tür bilinen bir komut mu, yükün boyu ve içeriği o komuta uygun mu?
[[nodiscard]] bool komutGecerliMi(const telemetri::Paket& paket) noexcept;

} // namespace kupuydu::alt_sistemler
