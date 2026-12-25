/**
 * @file    deney_d2.hpp
 * @brief   D2 deneyi: tarama (scrubbing) aralığı, kurtarılamayan hata oranını nasıl etkiliyor?
 *
 * @details Bellek T saniyede bir baştan sona taranır. İki tarama arasında bir kelimeye en az iki farklı bit
 *          hatası düşerse kelime kaybedilir. Kaybedilen kelime doğru değerle yeniden yazılır ve sayım sürer.
 *
 * @gereksinim G-03
 * @bagimlilik hata_tolerans/bellek_tarayici.hpp, platform/masaustu/rastgele_uretec.hpp
 */
#pragma once

#include <cstdint>

namespace kupuydu::masaustu
{

struct D2Ayar
{
    uint32_t kelimeSayisi = 1024U; // 4 KB veri.
    uint32_t kosuSayisi = 1000U;
    // Koşu başına beklenen kayıp. Az kayıp görülen noktalarda koşu bununla uzatılır, yoksa oran ölçülemezdi.
    double hedefKayip = 0.2;
    uint32_t enAzTarama = 10U;
};

struct D2Satiri
{
    double hataOrani = 0.0;      // lambda: bit başına saniyede hata.
    double taramaAraligiS = 0.0; // T
    uint64_t taramaSayisi = 0U;
    double toplamSureS = 0.0;
    uint64_t enjekteEdilen = 0U;
    uint64_t algilananKayip = 0U; // Tarayıcının DUZELTILEMEDI dediği kelimeler.
    uint64_t sessizKayip = 0U;    // Üç ve daha çok hatanın yanlış düzeltilmesi; tarayıcı fark etmez.
    double kayipOrani = 0.0;      // Bütün bellekte saniyede kaybedilen kelime.
    double teorikOran = 0.0;
};

[[nodiscard]] D2Satiri deneyD2(const D2Ayar& ayar, double hataOrani, double taramaAraligiS, uint64_t seed,
                               uint64_t akis);

// Bir kelimenin iki tarama arasında kaybedilme olasılığı. Her bit birbirinden bağımsız bozulur ve bir bitin
// iki kez çevrilmesi hatayı siler; kayıp, en az iki bitin bozuk kalmasıdır.
[[nodiscard]] double kelimeKayipOlasiligi(double hataOrani, double taramaAraligiS);

} // namespace kupuydu::masaustu
