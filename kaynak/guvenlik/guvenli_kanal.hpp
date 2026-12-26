/**
 * @file    guvenli_kanal.hpp
 * @brief   Bir paketi AES-128-GCM ile şifreler, gelen paketi doğrulayıp çözer.
 *
 * @details Şifreleme tek adımda iki koruma verir: yükü yalnızca anahtarı bilen okur ve tek biti bile değişen
 *          paket reddedilir. Başlık şifrelenmez ama "ek veri" (AAD) olarak etikete katılır: okunabilir,
 *          değiştirilemez.
 *
 *          Aynı anahtarla aynı nonce iki kez kullanılırsa GCM'in koruması çöker. Bu sınıf nonce'u takip
 *          etmez; tekrarlanmamasını çağıran sağlar.
 *
 *          Anahtardan türetilen tablolar her çağrıda yeniden hesaplanır ve iş bitince silinir. RAM'de sürekli
 *          dursalardı tek bir bit hatası sonraki bütün paketleri bozardı (K-035).
 *
 * @gereksinim G-08
 * @bagimlilik ortak/sonuc.hpp, ucuncu_parti/mbedtls
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <array>
#include <cstdint>

namespace kupuydu::guvenlik
{

constexpr uint32_t ANAHTAR_BOYU = 16U;
constexpr uint32_t ETIKET_BOYU = 16U;
constexpr uint32_t NONCE_BOYU = 12U;

using Anahtar = std::array<uint8_t, ANAHTAR_BOYU>;
using Etiket = std::array<uint8_t, ETIKET_BOYU>;

struct Nonce
{
    // Paketi gönderenin kimliği. Uydu ve yer istasyonu aynı anahtarı kullanır; kimlikleri farklı olmasaydı
    // ikisinin sayaçları aynı değere geldiğinde aynı nonce iki kez kullanılırdı.
    uint32_t cihaz = 0U;
    uint64_t sayac = 0U;

    // Paket başlığındaki sırayla aynı: önce cihaz, sonra sayaç; küçük bayt önce.
    [[nodiscard]] std::array<uint8_t, NONCE_BOYU> baytlar() const noexcept;
};

// Uzunluğuyla birlikte verilen, sahiplenilmeyen baytlar (C#'taki ReadOnlySpan<byte> gibi).
struct Dilim
{
    const uint8_t* veri = nullptr;
    uint32_t uzunluk = 0U;
};

class GuvenliKanal
{
  public:
    // Anahtar kopyalanmaz: Flash'taki sabit her çağrıda yeniden okunur, RAM'de bozulacak bir kopyası olmaz.
    constexpr explicit GuvenliKanal(const Anahtar& anahtar) noexcept : m_anahtar(anahtar) {}
    explicit GuvenliKanal(Anahtar&&) = delete; // Geçici nesne verilirse başvuru boşta kalırdı.

    // baslik: şifrelenmeyen ama etikete katılan baytlar.
    // sifreli: metin.uzunluk kadar yer olmalıdır; şifreleme uzunluğu değiştirmez.
    // Dönüş: BASARILI veya DONANIM_HATASI (kütüphane reddetti; çıktılar kullanılmaz).
    [[nodiscard]] Sonuc sifrele(const Nonce& nonce, Dilim baslik, Dilim metin, uint8_t* sifreli,
                                Etiket& etiket) const noexcept;

    // metin: sifreli.uzunluk kadar yer olmalıdır.
    // Dönüş: BASARILI; etiket tutmuyorsa DUZELTILEMEDI (paket değişmiş veya anahtar, nonce ya da başlık
    // farklı);
    //        kütüphane reddettiyse DONANIM_HATASI. Hatada metin sıfırlanır: doğrulanmamış veri dışarı çıkmaz.
    [[nodiscard]] Sonuc coz(const Nonce& nonce, Dilim baslik, Dilim sifreli, const Etiket& etiket,
                            uint8_t* metin) const noexcept;

  private:
    const Anahtar& m_anahtar;
};

} // namespace kupuydu::guvenlik
