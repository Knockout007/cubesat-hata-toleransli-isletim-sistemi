/**
 * @file    sonuc.hpp
 * @brief   Projedeki tüm fonksiyonların ortak dönüş kodu.
 *
 * @details Gömülü derlemede exception kapalı (KOD_STANDART §1). Bu yüzden başarısız
 *          olabilecek her fonksiyon bir Sonuc döner ve çağıran onu kontrol etmek zorundadır.
 *          Hata toleransına özgü iki değer vardır: DUZELTILDI (hata oldu ama giderildi) ve
 *          DUZELTILEMEDI (hata algılandı ama giderilemedi). Bu ayrım ölçümlerde önemlidir:
 *          D1, D3 ve D9 deneyleri bu değerleri sayar.
 *
 * @gereksinim G-02, G-03
 * @bagimlilik yok (yalnızca standart kütüphane)
 * @yazar   Olcaytuğ Kapucu
 */
#pragma once

#include <cstdint>

namespace kupuydu
{

// Dönüş kodları. Altta yatan tip uint8_t: bellekte ve telemetride tek bayt yer kaplar.
enum class Sonuc : uint8_t
{
    BASARILI = 0,       // İşlem sorunsuz tamamlandı.
    DUZELTILDI,         // Hata algılandı ve düzeltildi; veri güvenilir.
    DUZELTILEMEDI,      // Hata algılandı ama düzeltilemedi; veri güvenilmez.
    GECERSIZ_PARAMETRE, // Çağıran geçersiz bir değer verdi.
    ZAMAN_ASIMI,        // Donanım veya başka bir görev zamanında cevap vermedi.
    DONANIM_HATASI,     // Driver donanımdan hata aldı.
    DOLU,               // Buffer veya kuyruk dolu.
};

// Sonucun "verinin kullanılabilir" anlamına gelip gelmediğini döndürür.
// DUZELTILDI da kullanılabilir sayılır: hata oldu ama mekanizma onu giderdi.
// Dönüş: BASARILI veya DUZELTILDI ise true, diğer tüm durumlarda false.
[[nodiscard]] constexpr bool kullanilabilirMi(Sonuc sonuc) noexcept
{
    // switch + default: bit hatası enum'u tanımsız bir değere çevirse bile güvenli tarafta kalırız (KOD_STANDART §7).
    switch (sonuc)
    {
    case Sonuc::BASARILI:
    case Sonuc::DUZELTILDI:
        return true;
    default:
        return false;
    }
}

} // namespace kupuydu
