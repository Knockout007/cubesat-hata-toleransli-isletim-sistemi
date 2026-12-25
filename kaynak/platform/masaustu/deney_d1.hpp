/**
 * @file    deney_d1.hpp
 * @brief   D1 deneyi: Hamming SECDED kodu 1, 2 ve 3 bitlik hatalarda ne yapıyor?
 *
 * @gereksinim G-03
 * @bagimlilik hata_tolerans/hamming_secded.hpp, platform/masaustu/rastgele_uretec.hpp
 */
#pragma once

#include <array>
#include <cstdint>

namespace kupuydu::masaustu
{

struct D1Ayar
{
    uint32_t veriKelimesi = 10000U;
    uint32_t ucluOrnek =
        1000U; // Kelime başına rastgele 3 bitlik hata sayısı. 1 ve 2 bitliklerin tamamı denenir.
};

struct D1Satiri
{
    uint32_t cevrilenBit = 0U;
    uint64_t deneme = 0U;
    uint64_t duzeltildi = 0U;       // Doğru veri elde edildi.
    uint64_t algilandi = 0U;        // Düzeltilemedi ama hata bildirildi.
    uint64_t yanlisDuzeltildi = 0U; // Düzeltildi denildi, veri yanlış.
    uint64_t farkEdilmedi = 0U;     // Hata yok denildi.
};

// Dönüş: 1, 2 ve 3 bitlik hatalar için birer satır.
[[nodiscard]] std::array<D1Satiri, 3> deneyD1(const D1Ayar& ayar, uint64_t seed);

} // namespace kupuydu::masaustu
