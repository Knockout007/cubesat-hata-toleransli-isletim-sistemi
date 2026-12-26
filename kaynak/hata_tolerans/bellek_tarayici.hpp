/**
 * @file    bellek_tarayici.hpp
 * @brief   ECC'li bellek bölgesini parça parça tarayıp tek bit hatalarını yerinde düzelten sınıf (scrubbing).
 *
 * @details ECC tek hatayı düzeltir, ama düzeltilen değer belleğe geri yazılmazsa aynı kelimeye düşen ikinci
 *          hata kurtarılamaz. Tarayıcı bölgeyi düzenli dolaşarak hataların birikmesini önler.
 *
 *          Tarama küçük adımlara bölünür: büyük bir bölgeyi tek seferde taramak işlemciyi uzun süre meşgul
 *          ederdi. Adım büyüklüğü ve adımlar arasındaki süre, tarama aralığını belirler (D2 deneyi).
 *
 * @gereksinim G-03
 * @bagimlilik ortak/sonuc.hpp, ortak/dogrula.hpp, ortak/kilit.hpp, hata_tolerans/hamming_secded.hpp
 */
#pragma once

#include "hata_tolerans/hamming_secded.hpp"
#include "ortak/kilit.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

// Dikkat: Bölgeye yazan görevler de aynı kilidi kullanmalıdır; yoksa tarayıcı, düzelttiği eski değeri yeni
// yazılan değerin üstüne yazabilir. Tarayıcının kendisini tek görev kullanır.
class BellekTarayici
{
  public:
    // bolge: taranacak kelimelerin başlangıcı. Bölge tarayıcıdan uzun yaşamalıdır; tarayıcı onu kopyalamaz.
    // kilit: her kelime için ayrı alınıp bırakılır. Tüm adım boyunca tutulsaydı kesmeler uzun süre beklerdi.
    BellekTarayici(KodKelimesi* bolge, uint32_t kelimeSayisi, IKilit& kilit) noexcept;

    // Aynı bölgeyi iki tarayıcı yönetirse sayaçlar bölünür ve anlamını yitirir.
    BellekTarayici(const BellekTarayici&) = delete;
    BellekTarayici& operator=(const BellekTarayici&) = delete;

    // Kaldığı yerden en fazla adet kelime tarar, bölgenin sonuna gelince başa döner.
    // Bir çağrıda hiçbir kelime iki kez taranmaz.
    // Dönüş, adımdaki en kötü durumdur: BASARILI (hata yok), DUZELTILDI (bulunan hatalar giderildi),
    //        DUZELTILEMEDI (en az bir kelime kurtarılamadı, yeri sonBozukKelime() ile öğrenilir),
    //        GECERSIZ_PARAMETRE (bölge boş).
    [[nodiscard]] Sonuc adim(uint32_t adet) noexcept;

    // Açılıştan beri düzeltilen tek bit hatalarının sayısı.
    [[nodiscard]] uint32_t duzeltilenSayisi() const noexcept { return m_duzeltilenSayisi; }

    // Son tamamlanan turda bulunan kurtarılamaz kelime sayısı. Toplam değil, o anki durumdur: bozuk kelime
    // yeniden yazılana kadar her turda bulunur, toplansaydı tek bir hata sayacı sürekli artırırdı.
    [[nodiscard]] uint32_t bozukKelimeSayisi() const noexcept { return m_sonTurdakiBozuk; }

    // En son bulunan kurtarılamaz kelimenin sırasını yazar. Bölgenin sahibi o kelimeyi güvenli bir değerle
    // yeniden yazmalıdır; tarayıcı doğru değeri bilemez.
    // Dönüş: BASARILI veya hiç bozuk kelime bulunmadıysa GECERSIZ_PARAMETRE (sira değiştirilmez).
    [[nodiscard]] Sonuc sonBozukKelime(uint32_t& sira) const noexcept;

    // Bölgenin baştan sona kaç kez tarandığı.
    [[nodiscard]] uint32_t turSayisi() const noexcept { return m_turSayisi; }

    [[nodiscard]] uint32_t kelimeSayisi() const noexcept { return m_kelimeSayisi; }

  private:
    Sonuc siradakiniTara() noexcept;
    [[nodiscard]] Sonuc kilitliOnar(KodKelimesi& kelime) noexcept;
    void ilerle() noexcept;

    KodKelimesi* const m_bolge;
    const uint32_t m_kelimeSayisi;
    IKilit& m_kilit;
    uint32_t m_siradaki = 0U;
    uint32_t m_turSayisi = 0U;
    uint32_t m_duzeltilenSayisi = 0U;
    uint32_t m_buTurdakiBozuk = 0U;
    uint32_t m_sonTurdakiBozuk = 0U;
    uint32_t m_sonBozukSira = 0U;
    bool m_bozukBulundu = false;
};

} // namespace kupuydu::hata_tolerans
