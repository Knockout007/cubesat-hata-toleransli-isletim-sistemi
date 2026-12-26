/**
 * @file    enjeksiyon_komutu.hpp
 * @brief   Seri porttan gelen harfleri satıra, satırı enjeksiyon komutuna çevirir.
 *
 * @details Komutlar düz metindir, böylece herhangi bir seri terminalden elle de yazılabilir.
 *          Şifreli yer istasyonu komutları bundan ayrıdır (Faz 4).
 *
 * @gereksinim G-07
 * @bagimlilik ortak/sabit_buffer.hpp
 */
#pragma once

#include "ortak/sabit_buffer.hpp"

#include <cstdint>

namespace kupuydu::enjeksiyon
{

enum class Komut : uint8_t
{
    YOK = 0, // Satır henüz bitmedi veya boş.
    BILINMEYEN,
    DONGU,         // "hata dongu": hedef görev sonsuz döngüye girer.
    BLOKE,         // "hata bloke": hedef görev sonsuza dek bekler (deadlock).
    HARDFAULT,     // "hata hardfault": işlemci geçersiz komut çalıştırır.
    DENETLEYICI,   // "hata denetleyici": yazılım watchdog'u durur.
    SAYAC_SIFIRLA, // "sayac sifirla": hızlı reset sayacı sıfırlanır.
    GUC_GIRDI,     // "hata girdi N": N. güç kopyasının bir turluk girdisi bozulur.
    GUC_DURUM,     // "hata durum N": kopyanın durumu bozulur, yeniden başlayana kadar yanlış oy verir.
    GUC_DONGU,     // "hata kopya N": kopya sonsuz döngüye girer.
};

struct KomutIstegi
{
    Komut komut = Komut::YOK;
    uint32_t kopya = 0U; // Yalnızca GUC_ komutlarında anlamlıdır: 0, 1 veya 2 (komutta 1, 2, 3 yazılır).
};

class KomutOkuyucu
{
  public:
    static constexpr uint32_t EN_UZUN_KOMUT = 32U;

    // Bir harf ekler. Satır sonu gelince satırın komutunu, diğer durumlarda YOK döndürür.
    [[nodiscard]] KomutIstegi ekle(uint8_t bayt) noexcept;

  private:
    [[nodiscard]] KomutIstegi satiriCoz() const noexcept;

    SabitBuffer<char, EN_UZUN_KOMUT> m_satir;
    bool m_tasti = false;
};

} // namespace kupuydu::enjeksiyon
