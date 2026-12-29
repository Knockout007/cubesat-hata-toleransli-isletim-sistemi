/**
 * @file    paket.hpp
 * @brief   Uydu ile yer istasyonu arasındaki paketin biçimi (sürüm 2, şifreli).
 *
 * @details Paket:   | sürüm 1B | tür 1B | cihaz 4B | sayaç 8B | şifreli yük 0-64B | etiket 16B | CRC16 2B |
 *          Çerçeve: | 00 | COBS ile kodlanmış paket | 00 |
 *          Birden çok baytlık sayılar küçük bayt önce (little-endian) yazılır.
 *          Python karşılığı araclar/yer_istasyonu/cekirdek içindedir; biçim değişirse ikisi birlikte değişir.
 *
 *          Bu dosya anahtar bilmez, yalnızca baytları dizer. CRC hattaki gürültüyü, etiket ise kasıtlı
 *          değişikliği yakalar; ikisi ayrı tutulduğu için bir saldırı gürültüden ayırt edilebilir (K-037).
 *
 * @gereksinim G-05, G-08
 * @bagimlilik telemetri/cobs.hpp, ortak/crc16.hpp, ortak/sabit_buffer.hpp
 */
#pragma once

#include "ortak/sabit_buffer.hpp"
#include "ortak/sonuc.hpp"
#include "telemetri/cobs.hpp"

#include <array>
#include <cstdint>

namespace kupuydu::telemetri
{

// Uydudan yere giden türler 0x01'den, yerden uyduya giden komutlar 0x81'den başlar.
enum class PaketTuru : uint8_t
{
    DURUM = 0x01,
    FAYDALI_YUK = 0x02,
    CEVAP = 0x03,
    YIGIN = 0x04,
    YUK_KORUMASI = 0x05,

    DURUM_ISTE = 0x81,      // Yük yok.
    MOD_SINIRLA = 0x82,     // 1 bayt: GucModu. Mod bundan daha serbest olamaz.
    FAYDALI_YUKU_AC = 0x83, // 1 bayt: 0 kapat, 1 aç.
    GUNESE_AL = 0x84,       // 1 bayt: 0 gölge, 1 güneş (yörünge senaryosu).
    HATA_ENJEKTE_ET = 0x85, // Enjektör komutu, düz metin (K-024).
};

constexpr uint8_t PAKET_SURUMU = 2U;
constexpr uint8_t CERCEVE_SINIRI = 0U;
constexpr uint32_t EN_UZUN_YUK = 64U;
constexpr uint32_t BASLIK_BOYU = 14U;
constexpr uint32_t ETIKET_BOYU = 16U;
constexpr uint32_t CRC_BOYU = 2U;
constexpr uint32_t EN_UZUN_PAKET = BASLIK_BOYU + EN_UZUN_YUK + ETIKET_BOYU + CRC_BOYU;
constexpr uint32_t EN_UZUN_KODLU = EN_UZUN_PAKET + Cobs::EK_BAYT; // İki sınır baytı hariç.
static_assert(EN_UZUN_PAKET <= Cobs::EN_UZUN_VERI);

using Yuk = SabitBuffer<uint8_t, EN_UZUN_YUK>;
using Cerceve = SabitBuffer<uint8_t, EN_UZUN_KODLU + 2U>;

// Bir ucun gönderdiği veya şifresini çözdüğü paket. Bu haliyle hatta hiç çıkmaz.
struct Paket
{
    PaketTuru tur = PaketTuru::DURUM;
    uint64_t sayac = 0U; // Gönderen her pakette artırır (guvenlik/nonce_sayaci.hpp).
    Yuk yuk;
};

// Şifrelenmez ama etiketle korunur: okunabilir, değiştirilemez.
struct Baslik
{
    PaketTuru tur = PaketTuru::DURUM;
    uint32_t cihaz = 0U; // Gönderenin kimliği.
    uint64_t sayac = 0U;
};

struct SifreliPaket
{
    Baslik baslik;
    Yuk yuk;
    std::array<uint8_t, ETIKET_BOYU> etiket{};
};

using BaslikBaytlari = std::array<uint8_t, BASLIK_BOYU>;

// Başlığın hattaki baytları, sürüm dahil.
[[nodiscard]] BaslikBaytlari baslikBaytlari(const Baslik& baslik) noexcept;

// Paketi gönderilmeye hazır, iki ucunda sınır baytı olan çerçeveye çevirir.
[[nodiscard]] Cerceve cerceveYap(const SifreliPaket& paket) noexcept;

// İki sınır baytının arasındaki kodlu baytları çözer.
// Etiketi denetlemez: BASARILI, paketin yolda bozulmadığı anlamına gelir, kimden geldiğini göstermez.
// Dönüş: BASARILI, biçim yanlışsa GECERSIZ_PARAMETRE, CRC tutmuyorsa DUZELTILEMEDI. Hatada cikti değişmez.
[[nodiscard]] Sonuc cerceveCoz(const uint8_t* kodlu, uint32_t uzunluk, SifreliPaket& cikti) noexcept;

} // namespace kupuydu::telemetri
