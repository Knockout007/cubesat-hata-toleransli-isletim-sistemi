/**
 * @file    guc_yonetimi.hpp
 * @brief   Güç birimi: yükleri ölçer, batarya hesabını tutar, güç moduna karar verir ve uygular.
 *
 * @details Bir tur üç ayrı adımdır: olc(), kararVer(girdi()), uygula(). Ayrı olmalarının nedeni görev
 *          TMR'ıdır: kararVer() üç görevde ayrı ayrı çalışır, oylanan karar tek yerde uygulanır
 * (GucOylayiciTask).
 *
 * @gereksinim G-02, G-04, G-06
 * @bagimlilik alt_sistemler/guc, driver/i_guc_olcer.hpp, hata_tolerans/paylasilan_tmr.hpp
 */
#pragma once

#include "alt_sistemler/guc/asiri_akim_korumasi.hpp"
#include "alt_sistemler/guc/batarya_modeli.hpp"
#include "alt_sistemler/guc/guc_modu.hpp"
#include "alt_sistemler/guc/yuk_anahtarlari.hpp"
#include "driver/i_guc_olcer.hpp"
#include "hata_tolerans/paylasilan_tmr.hpp"
#include "ortak/kilit.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <atomic>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

// Log ve telemetri için güç biriminin anlık durumu.
struct GucDurumu
{
    GucModu mod = GucModu::GUVENLI;
    uint32_t dolulukBinde = 0U;
    bool guneste = false;
    Sonuc olcumSonucu = Sonuc::DONANIM_HATASI; // BASARILI değilse kanallar eski değerlerdir.
    std::array<driver::GucOlcumu, driver::IGucOlcer::KANAL_SAYISI> kanallar{};
};

// bool değil: TMR'da korunan değer bozulursa ACIK'tan farklı her şey kapalı sayılır.
enum class YukIstegi : uint8_t
{
    KAPALI = 0,
    ACIK,
};

class GucYonetimi
{
  public:
    // Ölçüm alınamazsa yük başına varsayılan tüketim: 3,3 V, yaklaşık 6 mA'lik bir LED kolu.
    static constexpr int32_t VARSAYILAN_YUK_UW = 20'000;

    // kilit: durumu paylaşan görevler arasında kullanılır. Kartta nesnenin tamamı yazmaya kapalı bellekte
    // durur ve kilit onu açar (K-052): üyeler yalnızca kilit altında değiştirilmelidir.
    GucYonetimi(driver::IGucOlcer& olcer, YukAnahtarlari& yukler, IKilit& kilit) noexcept;

    GucYonetimi(const GucYonetimi&) = delete;
    GucYonetimi& operator=(const GucYonetimi&) = delete;

    // Kanalları ölçer, batarya hesabını ve aşırı akım korumasını gecenMs kadar ilerletir. Yalnızca tek bir
    // görev çağırır. Ölçüm başarısızsa bütün yükler açıkmış gibi hesaplanır: batarya olduğundan dolu
    // görünmesin. Dönüş: ölçümün sonucu.
    [[nodiscard]] Sonuc olc(uint32_t gecenMs) noexcept;

    // Kararın bağlı olduğu değerlerin şimdiki hali; kararVer() fonksiyonuna verilir.
    [[nodiscard]] KararGirdisi girdi() noexcept;

    // Modu kaydeder, yükleri ona ve aşırı akım korumasına göre açıp kapatır. Yalnızca tek bir görev çağırır.
    void uygula(GucModu mod) noexcept;

    // Şimdiki mod. Kayıt kurtarılamaz biçimde bozulduysa GUVENLI döner.
    [[nodiscard]] GucModu mod() noexcept;

    // Modun en az bu kadar kısıtlı olmasını sağlar; NORMAL sınırı kaldırır. Yer istasyonu komutu ve güvenli
    // açılış bunu kullanır. Batarya boşken daha serbest bir moda zorlamak bilerek mümkün değildir.
    void sinirla(GucModu enSerbest) noexcept;

    // Yer istasyonu komutu. Yük, güç modu izin vermiyorsa istense de açılmaz. Açılışta istenmiş sayılır.
    // LED bir sonraki uygula() çağrısında değişir.
    void faydaliYukuAc(bool ac) noexcept;

    // Faydalı yük şu an çalışmalı mı? Aşırı akım yüzünden kesikse veya istek kaydı
    // kurtarılamaz biçimde bozulduysa false döner.
    [[nodiscard]] bool faydaliYukAcikMi() noexcept;

    // Senaryo oynatıcı güneş/gölge geçişini buradan bildirir. Açılışta güneşte sayılır.
    void guneseAl(bool guneste) noexcept;

    [[nodiscard]] GucDurumu durum() noexcept;

    [[nodiscard]] YukKorumaDurumlari yukKorumasi() noexcept;

  private:
    friend class enjeksiyon::KritikDegiskenler;

    [[nodiscard]] bool faydaliYukIstendiMi() noexcept;
    [[nodiscard]] AsiriAkimKorumasi asiriAkimOku() noexcept;
    [[nodiscard]] static GucModu guvenliOku(hata_tolerans::PaylasilanTmr<GucModu>& degisken) noexcept;

    driver::IGucOlcer& m_olcer;
    YukAnahtarlari& m_yukler;
    IKilit& m_kilit;
    BataryaModeli m_batarya;
    hata_tolerans::PaylasilanTmr<GucModu> m_mod;
    hata_tolerans::PaylasilanTmr<GucModu> m_sinir;
    hata_tolerans::PaylasilanTmr<YukIstegi> m_faydaliYukIstegi;
    std::atomic<bool> m_guneste{true};
    AsiriAkimKorumasi m_asiriAkim;
    Sonuc m_olcumSonucu = Sonuc::DONANIM_HATASI;
    std::array<driver::GucOlcumu, driver::IGucOlcer::KANAL_SAYISI> m_kanallar{};
};

} // namespace kupuydu::alt_sistemler
