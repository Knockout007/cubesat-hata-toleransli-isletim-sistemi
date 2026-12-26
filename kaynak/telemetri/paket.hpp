/**
 * @file    paket.hpp
 * @brief   Uydu ile yer istasyonu arasındaki paketin biçimi (sürüm 1, şifresiz).
 *
 * @details Paket:   | sürüm 1B | tür 1B | sıra 2B | yük 0-64B | CRC16 2B |
 *          Çerçeve: | 00 | COBS ile kodlanmış paket | 00 |
 *          Birden çok baytlık sayılar küçük bayt önce (little-endian) yazılır.
 *          Python karşılığı araclar/yer_istasyonu/cekirdek içindedir; biçim değişirse ikisi birlikte değişir.
 *
 *          Sınırlama: CRC kasıtlı değişikliğe karşı korumaz. Şifreleme ve kimlik doğrulama Faz 4'te gelir.
 *
 * @gereksinim G-05
 * @bagimlilik telemetri/cobs.hpp, ortak/crc16.hpp, ortak/sabit_buffer.hpp
 */
#pragma once

#include "ortak/sabit_buffer.hpp"
#include "ortak/sonuc.hpp"
#include "telemetri/cobs.hpp"

#include <cstdint>

namespace kupuydu::telemetri
{

// Uydudan yere giden türler 0x01'den, yerden uyduya giden komutlar 0x81'den başlar.
enum class PaketTuru : uint8_t
{
    DURUM = 0x01,
    FAYDALI_YUK = 0x02,
    CEVAP = 0x03,

    DURUM_ISTE = 0x81,      // Yük yok.
    MOD_SINIRLA = 0x82,     // 1 bayt: GucModu. Mod bundan daha serbest olamaz.
    FAYDALI_YUKU_AC = 0x83, // 1 bayt: 0 kapat, 1 aç.
    GUNESE_AL = 0x84,       // 1 bayt: 0 gölge, 1 güneş (yörünge senaryosu).
    HATA_ENJEKTE_ET = 0x85, // Enjektör komutu, düz metin (K-024).
};

constexpr uint8_t PAKET_SURUMU = 1U;
constexpr uint8_t CERCEVE_SINIRI = 0U;
constexpr uint32_t EN_UZUN_YUK = 64U;
constexpr uint32_t BASLIK_BOYU = 4U;
constexpr uint32_t CRC_BOYU = 2U;
constexpr uint32_t EN_UZUN_PAKET = BASLIK_BOYU + EN_UZUN_YUK + CRC_BOYU;
constexpr uint32_t EN_UZUN_KODLU = EN_UZUN_PAKET + Cobs::EK_BAYT; // İki sınır baytı hariç.
static_assert(EN_UZUN_PAKET <= Cobs::EN_UZUN_VERI);

using Yuk = SabitBuffer<uint8_t, EN_UZUN_YUK>;
using Cerceve = SabitBuffer<uint8_t, EN_UZUN_KODLU + 2U>;

struct Paket
{
    PaketTuru tur = PaketTuru::DURUM;
    uint16_t sira = 0U; // Gönderen her pakette bir artırır; alıcı kayıp paketi buradan anlar.
    Yuk yuk;
};

// Paketi gönderilmeye hazır, iki ucunda sınır baytı olan çerçeveye çevirir.
[[nodiscard]] Cerceve cerceveYap(const Paket& paket) noexcept;

// İki sınır baytının arasındaki kodlu baytları çözer.
// Dönüş: BASARILI, biçim yanlışsa GECERSIZ_PARAMETRE, CRC tutmuyorsa DUZELTILEMEDI. Hatada cikti değişmez.
[[nodiscard]] Sonuc cerceveCoz(const uint8_t* kodlu, uint32_t uzunluk, Paket& cikti) noexcept;

} // namespace kupuydu::telemetri
