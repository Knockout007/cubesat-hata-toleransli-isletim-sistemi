/**
 * @file    guc_modu.hpp
 * @brief   Güç modları ve bataryanın doluluğuna göre mod seçen kural.
 *
 * @details Her modun giriş ve çıkış eşiği farklıdır (histerezis). Tek eşik olsaydı doluluk eşiğin çevresinde
 *          dalgalanırken mod sürekli değişirdi: yük kapanınca tüketim düşer, doluluk biraz artar, yük yeniden
 *          açılır.
 *          Kural saf fonksiyondur: durumu yoktur, aynı girdiye her zaman aynı kararı verir. Üç görev kopyası
 * bu sayede birebir karşılaştırılabilir ve bozulan bir kopya sonraki turda kendiliğinden düzelir. Eşikler
 * sabittir ve Flash'ta durur, bu yüzden TMR ile saklanmaları gerekmez.
 *
 * @gereksinim G-02, G-04
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::alt_sistemler
{

// Sıra önemlidir: büyüyen değer daha kısıtlı mod demektir.
enum class GucModu : uint8_t
{
    NORMAL = 0, // Bütün yükler açık.
    DUSUK_GUC,  // Isıtıcı kapalı.
    GUVENLI,    // Yalnızca radyo açık.
};

// Doluluk eşikleri, binde. İlk tahmindir; D8'de kartta denenecek.
struct GucEsikleri
{
    static constexpr uint32_t DUSUK_GUCE_GIRIS = 400U;
    static constexpr uint32_t DUSUK_GUCTEN_CIKIS = 500U;
    static constexpr uint32_t GUVENLIYE_GIRIS = 200U;
    static constexpr uint32_t GUVENLIDEN_CIKIS = 300U;
};
static_assert(GucEsikleri::GUVENLIYE_GIRIS < GucEsikleri::GUVENLIDEN_CIKIS);
static_assert(GucEsikleri::GUVENLIDEN_CIKIS < GucEsikleri::DUSUK_GUCE_GIRIS);
static_assert(GucEsikleri::DUSUK_GUCE_GIRIS < GucEsikleri::DUSUK_GUCTEN_CIKIS);

// Şimdiki moda ve doluluğa göre yeni modu döndürür. mevcut geçersiz bir değerse GUVENLI döner.
[[nodiscard]] GucModu modSec(GucModu mevcut, uint32_t dolulukBinde) noexcept;

// İki moddan daha kısıtlı olanını döndürür. Biri geçersizse GUVENLI döner.
[[nodiscard]] GucModu enKisitli(GucModu a, GucModu b) noexcept;

// Bir turda karar için gereken her şey. Üç görev kopyası aynı girdiyi alır.
struct KararGirdisi
{
    GucModu mod = GucModu::GUVENLI;       // Şimdiki mod.
    GucModu enSerbest = GucModu::GUVENLI; // Komutla konan sınır; karar bundan daha serbest olamaz.
    uint32_t dolulukBinde = 0U;
};

// modSec() sonucuna komut sınırını uygular.
[[nodiscard]] GucModu kararVer(const KararGirdisi& girdi) noexcept;

[[nodiscard]] const char* gucModuAdi(GucModu mod) noexcept;

} // namespace kupuydu::alt_sistemler
