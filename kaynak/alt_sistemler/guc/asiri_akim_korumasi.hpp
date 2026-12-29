/**
 * @file    asiri_akim_korumasi.hpp
 * @brief   Aşırı akım çeken yükün gücünü kesen, bekleyip yeniden veren koruma (latch-up, SEL).
 *
 * @details Latch-up, parçacık çarpan bir devrenin kısa devreye benzer biçimde kilitlenmesidir; ancak gücü
 *          kesilince geçer. Koruma her yük için ayrı çalışır ve yükü hiçbir zaman tümden bırakmaz: hata
 * sürüyorsa yalnızca denemelerin arası uzar. Radyo da kesilir, çünkü kilitlenmiş radyo zaten çalışmaz
 * (K-053).
 *
 *          Sınırlama: Akım güç turunda bir (500 ms) okunur. Daha hızlı kesme için donanımlı anahtar gerekir.
 *          Dikkat: Kilitleme yapmaz, GucYonetimi kendi kilidi altında kullanır.
 *
 * @gereksinim G-04
 * @bagimlilik driver/i_guc_olcer.hpp
 */
#pragma once

#include "driver/i_guc_olcer.hpp"

#include <array>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

// INA3221'in kanal sırası.
enum class YukKanali : uint8_t
{
    RADYO = 0,
    ISITICI,
    FAYDALI_YUK,
};
constexpr uint32_t YUK_SAYISI = driver::IGucOlcer::KANAL_SAYISI;

[[nodiscard]] const char* yukKanaliAdi(YukKanali kanal) noexcept;

struct YukKorumaDurumu
{
    bool kesik = false;       // Yükün gücü şu an koruma yüzünden kapalı.
    uint32_t olaySayisi = 0U; // Açılıştan beri.
    int32_t sonAkimUa = 0;    // Son olayda ölçülen akım.

    [[nodiscard]] bool operator==(const YukKorumaDurumu& diger) const noexcept
    {
        return (kesik == diger.kesik) && (olaySayisi == diger.olaySayisi) && (sonAkimUa == diger.sonAkimUa);
    }
};
using YukKorumaDurumlari = std::array<YukKorumaDurumu, YUK_SAYISI>;

class AsiriAkimKorumasi
{
  public:
    using Olcumler = std::array<driver::GucOlcumu, YUK_SAYISI>;

    static constexpr int32_t ESIK_UA = 15'000; // Bir LED kolu yaklaşık 6 mA çeker; kartta doğrulanacak.
    static constexpr uint32_t BEKLEME_MS = 2'000U;
    static constexpr uint32_t UZUN_BEKLEME_MS = 60'000U;
    static constexpr uint32_t ART_ARDA_SINIRI = 3U;  // Bu kadarıncı olaydan sonra uzun beklenir.
    static constexpr uint32_t IYILESME_MS = 10'000U; // Bu kadar sorunsuz çalışan yükün geçmişi silinir.

    // Bir turu işler. olcumler: bu turda ölçülen akımlar, ölçüm alınamadıysa nullptr. O zaman yeni olay
    // aranmaz ama kesik yüklerin bekleme süresi yine işler.
    void ilerlet(uint32_t gecenMs, const Olcumler* olcumler) noexcept;

    [[nodiscard]] bool kesikMi(YukKanali kanal) const noexcept
    {
        return m_kayitlar[static_cast<uint32_t>(kanal)].durum.kesik;
    }

    [[nodiscard]] YukKorumaDurumlari durumlar() const noexcept;

  private:
    // TMR'sızdır: bozulan bir sayaç yükü en çok bir bekleme süresi fazla kapalı tutar veya erken açar; erken
    // açılan yük hâlâ aşırı akım çekiyorsa sonraki turda yeniden kesilir.
    struct Kayit
    {
        YukKorumaDurumu durum;
        uint32_t artArda = 0U;
        uint32_t sureMs = 0U; // Kesikse kesileli, değilse açılalı geçen süre.
    };

    static void kesikYukuIlerlet(Kayit& kayit, uint32_t gecenMs) noexcept;
    static void acikYukuDenetle(Kayit& kayit, uint32_t gecenMs, int32_t akimUa) noexcept;

    std::array<Kayit, YUK_SAYISI> m_kayitlar{};
};

} // namespace kupuydu::alt_sistemler
