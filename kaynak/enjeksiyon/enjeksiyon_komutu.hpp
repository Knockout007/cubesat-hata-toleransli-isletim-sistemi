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
#include <string_view>

namespace kupuydu::enjeksiyon
{

enum class Komut : uint8_t
{
    YOK = 0, // Satır henüz bitmedi veya boş.
    BILINMEYEN,
    DONGU,         // "hata dongu": hedef görev sonsuz döngüye girer.
    BLOKE,         // "hata bloke": hedef görev sonsuza dek bekler (deadlock).
    TASMA,         // "hata tasma": hedef görev yığınını taşırır.
    YAZMA_KOD,     // "hata yaz kod": hedef görev programın durduğu belleğe yazar.
    YAZMA_KRITIK,  // "hata yaz kritik": hedef görev kritik verilere kilitsiz yazar.
    HARDFAULT,     // "hata hardfault": işlemci geçersiz komut çalıştırır.
    DENETLEYICI,   // "hata denetleyici": yazılım watchdog'u durur.
    SAYAC_SIFIRLA, // "sayac sifirla": hızlı reset sayacı sıfırlanır.
    GUC_GIRDI,     // "hata girdi N": N. güç kopyasının bir turluk girdisi bozulur.
    GUC_DURUM,     // "hata durum N": kopyanın durumu bozulur, yeniden başlayana kadar yanlış oy verir.
    GUC_DONGU,     // "hata kopya N": kopya sonsuz döngüye girer.
    ASIRI_AKIM,    // "hata akim N": 1 radyo, 2 ısıtıcı, 3 faydalı yük latch-up'a girer.
    BIT_HATASI,    // "seu|mbu ecc|tmr ORAN [SEED]": belleğe rastgele bit hataları düşer.
};

enum class HataTuru : uint8_t
{
    SEU = 0, // Tek bit.
    MBU,     // Aynı kelimede komşu iki bit.
};
constexpr uint32_t HATA_TURU_SAYISI = 2U;

enum class HataBolgesi : uint8_t
{
    ECC = 0,
    TMR,
};
constexpr uint32_t HATA_BOLGESI_SAYISI = 2U;

struct BitHatasiIstegi
{
    HataTuru tur = HataTuru::SEU;
    HataBolgesi bolge = HataBolgesi::ECC;
    uint32_t oran = 0U; // Dakikadaki ortalama hata, 0 durdurur.
    uint32_t seed = 0U;
    bool seedVar = false; // Seed yazılmadıysa süren dizinin yalnızca oranı değişir.
};

struct KomutIstegi
{
    Komut komut = Komut::YOK;
    uint32_t kopya = 0U; // GUC_ komutlarında kopya, ASIRI_AKIM'da yük: 0, 1 veya 2 (komutta 1, 2, 3 yazılır).
    BitHatasiIstegi bitHatasi; // Yalnızca BIT_HATASI komutunda anlamlıdır.
};

class KomutOkuyucu
{
  public:
    static constexpr uint32_t EN_UZUN_KOMUT = 32U;

    // Bir harf ekler. Satır sonu gelince satırın komutunu, diğer durumlarda YOK döndürür.
    [[nodiscard]] KomutIstegi ekle(uint8_t bayt) noexcept;

  private:
    [[nodiscard]] KomutIstegi satiriCoz() const noexcept;
    [[nodiscard]] static KomutIstegi bitHatasiCoz(std::string_view satir) noexcept;

    SabitBuffer<char, EN_UZUN_KOMUT> m_satir;
    bool m_tasti = false;
};

} // namespace kupuydu::enjeksiyon
