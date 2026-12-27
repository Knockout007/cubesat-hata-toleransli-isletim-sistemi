/**
 * @file    koruma.hpp
 * @brief   Koruma mekanizmalarının derleme anında açılıp kapatıldığı tek yer.
 *
 * @details Korumasız derleme, D6 ve D9 deneylerinde karşılaştırma içindir. Bellek yerleşimi iki derlemede
 *          aynıdır: aynı seed ile enjekte edilen hatalar aynı baytlara düşer (K-041). Anahtarlar CMake seçenekleridir:
 *          KUPUYDU_KORUMA_TMR, _ECC ve _WATCHDOG.
 *
 * @gereksinim G-02, G-03, G-07
 * @bagimlilik yok
 */
#pragma once

namespace kupuydu::hata_tolerans::koruma
{

// Kapalıyken yalnızca ilk kopya kullanılır; değişken de görev kararı da yedeksizdir.
#if defined(KUPUYDU_TMR_KAPALI)
inline constexpr bool TMR = false;
#else
inline constexpr bool TMR = true;
#endif

// Kapalıyken veri denetlenmeden okunur, tarama yapılmaz.
#if defined(KUPUYDU_ECC_KAPALI)
inline constexpr bool ECC = false;
#else
inline constexpr bool ECC = true;
#endif

// Kapalıyken susan görev yeniden başlatılmaz, donanım watchdog'u bütün kartı resetler.
#if defined(KUPUYDU_WATCHDOG_KAPALI)
inline constexpr bool YAZILIM_WATCHDOG = false;
#else
inline constexpr bool YAZILIM_WATCHDOG = true;
#endif

} // namespace kupuydu::hata_tolerans::koruma
