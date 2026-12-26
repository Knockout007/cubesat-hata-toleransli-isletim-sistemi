/**
 * @file    reset_kaydi.hpp
 * @brief   Açılışları ve üst üste gelen hata resetlerini sayar, gerekirse güvenli mod ister.
 *
 * @details Aynı hata her açılışta yeniden oluşuyorsa kart sonsuz bir reset döngüsüne girer. Bu sınıf, sistem
 *          kararlı hale gelemeden gelen hata resetlerini sayar; HIZLI_RESET_SINIRI'na ulaşınca açılış güvenli
 *          modda yapılır (yalnızca güç ve haberleşme).
 *          Sayaçlar reset'e dayanan yedek bellekte üçer kopya durur ve oylanarak okunur.
 *
 *          Güç açılışı ve reset düğmesi hata sayılmaz, sayacı sıfırlar: ikisi de insan müdahalesidir.
 *
 * @gereksinim G-02, G-07
 * @bagimlilik driver/i_yedek_bellek.hpp, hata_tolerans/cogunluk.hpp
 */
#pragma once

#include "driver/i_yedek_bellek.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::hata_tolerans
{

enum class ResetNedeni : uint8_t
{
    BILINMIYOR = 0,
    GUC_ACILISI,
    RESET_DUGMESI, // Karttaki düğme veya programlayıcı.
    DONANIM_WATCHDOG,
    YAZILIM, // Yazılımın istediği reset. Hata ayıklayıcı da kartı böyle resetler.
    DUSUK_GERILIM,
};

// Log için okunur ad.
[[nodiscard]] const char* resetNedeniAdi(ResetNedeni neden) noexcept;

struct AcilisDurumu
{
    uint32_t bootSayisi;       // Güç verildiğinden beri kaçıncı açılış (ilk açılış 1).
    uint32_t hizliResetSayisi; // Kararlı çalışmaya ulaşamadan gelen hata reseti sayısı.
    bool guvenliMod;
};

class ResetKaydi
{
  public:
    static constexpr uint32_t HIZLI_RESET_SINIRI = 3U;

    explicit ResetKaydi(driver::IYedekBellek& bellek) noexcept : m_bellek(bellek) {}

    ResetKaydi(const ResetKaydi&) = delete;
    ResetKaydi& operator=(const ResetKaydi&) = delete;

    // Açılışı kaydeder ve nasıl devam edileceğini döndürür. Her açılışta tam bir kez çağrılır.
    // Hızlı reset sayacı kurtarılamıyorsa güvenli mod istenir.
    [[nodiscard]] AcilisDurumu acilisiKaydet(ResetNedeni neden) noexcept;

    // Sistem yeterince uzun sorunsuz çalışınca çağrılır; hızlı reset sayacını sıfırlar.
    // Çağrılmazsa günler arayla gelen resetler de birikip gereksiz yere güvenli moda sokardı.
    void kararliCalisiyor() noexcept;

  private:
    // Yedek bellekteki yerleşim: her sayacın üç kopyası art arda durur.
    static constexpr uint32_t BOOT_SAYISI_YERI = 0U;
    static constexpr uint32_t HIZLI_RESET_YERI = 3U;

    [[nodiscard]] static bool insanMudahalesiMi(ResetNedeni neden) noexcept;
    [[nodiscard]] Sonuc oyla(uint32_t yer, uint32_t& cikti) const noexcept;
    void ucKopyaYaz(uint32_t yer, uint32_t deger) noexcept;

    driver::IYedekBellek& m_bellek;
};

} // namespace kupuydu::hata_tolerans
