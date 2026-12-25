/**
 * @file    deney_d3.hpp
 * @brief   D3 deneyi: kritik değişkenleri TMR ile tutmak yanlış okumaları ne kadar azaltıyor?
 *
 * @details Örnek değişken kümesi (güç modu, üç batarya eşiği, görev bayrakları) görev başında bir kez yazılır
 * ve her saniye okunur. Üç yapılandırma aynı hata dizisini görür: TMR'ın birinci kopyasına düşen hatalar
 *          korumasız değişkene de düşer. TMR üç kat bellek kapladığı için üç kat hata alır; bu bedel
 * gizlenmez.
 *
 *          Düzeltilemeyen değişken koşu sonuna kadar öyle kalır. Gerçek sistem güvenli moda geçip onu yeniden
 *          yazardı; deney bu yüzden TMR için kötümserdir.
 *
 * @gereksinim G-02
 * @bagimlilik hata_tolerans/tmr_degisken.hpp, platform/masaustu/rastgele_uretec.hpp
 */
#pragma once

#include <array>
#include <cstdint>

namespace kupuydu::masaustu
{

struct D3Ayar
{
    uint32_t kosuSayisi = 5000U;
    uint32_t kosuSuresiS = 1000U;
    uint32_t onarimAraligiS = 10U;
};

struct D3Sayaci
{
    uint64_t okuma = 0U;
    uint64_t sessizYanlis = 0U;  // SDC: yanlış değer, doğruymuş gibi okundu.
    uint64_t duzeltilemedi = 0U; // Değer alınamadı ama hata bildirildi.

    [[nodiscard]] double sessizOran() const;
    [[nodiscard]] double basarisizOran() const; // Doğru değerin alınamadığı tüm okumalar.
};

// Bir yapılandırmanın toplam sayıları ve oranlarının standart hatası.
// Bozulan değişken koşu sonuna kadar bozuk okunduğu için okumalar birbirinden bağımsız değildir; bağımsız
// olan koşulardır. Standart hata bu yüzden okuma sayısından değil, koşular arasındaki farktan hesaplanır.
struct D3Ozeti
{
    D3Sayaci toplam;
    double sessizHata = 0.0;
    double basarisizHata = 0.0;
};

struct D3Sonucu
{
    double hataOrani = 0.0; // Bit başına saniyede hata.
    D3Ozeti korumasiz;
    D3Ozeti tmr;
    D3Ozeti tmrOnarimli;
};

[[nodiscard]] D3Sonucu deneyD3(const D3Ayar& ayar, double hataOrani, uint64_t seed, uint64_t akis);

} // namespace kupuydu::masaustu
