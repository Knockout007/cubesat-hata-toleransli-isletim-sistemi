/**
 * @file    guvenli_kanal.cpp
 * @brief   GuvenliKanal sınıfının mbedTLS ile gerçeklemesi.
 *
 * @bagimlilik guvenlik/guvenli_kanal.hpp, ucuncu_parti/mbedtls
 */
#include "guvenlik/guvenli_kanal.hpp"

#include <mbedtls/gcm.h>

#include <algorithm>

namespace kupuydu::guvenlik
{

namespace
{

constexpr uint32_t BAYT_BIT = 8U;
constexpr uint32_t SAYAC_YERI = 4U;
constexpr int MBEDTLS_BASARILI = 0;

// Fonksiyondan hangi yolla çıkılırsa çıkılsın anahtardan türetilen tablolar bellekten silinir.
class GcmIslemi
{
  public:
    explicit GcmIslemi(const Anahtar& anahtar) noexcept
    {
        mbedtls_gcm_init(&m_gcm);
        m_hazir = mbedtls_gcm_setkey(&m_gcm, MBEDTLS_CIPHER_ID_AES, anahtar.data(),
                                     ANAHTAR_BOYU * BAYT_BIT) == MBEDTLS_BASARILI;
    }
    ~GcmIslemi() { mbedtls_gcm_free(&m_gcm); }

    GcmIslemi(const GcmIslemi&) = delete;
    GcmIslemi& operator=(const GcmIslemi&) = delete;

    [[nodiscard]] bool hazirMi() const noexcept { return m_hazir; }
    [[nodiscard]] mbedtls_gcm_context* baglam() noexcept { return &m_gcm; }

  private:
    mbedtls_gcm_context m_gcm;
    bool m_hazir = false;
};

} // namespace

std::array<uint8_t, NONCE_BOYU> Nonce::baytlar() const noexcept
{
    std::array<uint8_t, NONCE_BOYU> cikti{};
    for (uint32_t i = 0U; i < SAYAC_YERI; ++i)
    {
        cikti[i] = static_cast<uint8_t>(cihaz >> (i * BAYT_BIT));
    }
    for (uint32_t i = SAYAC_YERI; i < NONCE_BOYU; ++i)
    {
        cikti[i] = static_cast<uint8_t>(sayac >> ((i - SAYAC_YERI) * BAYT_BIT));
    }
    return cikti;
}

Sonuc GuvenliKanal::sifrele(const Nonce& nonce, Dilim baslik, Dilim metin, uint8_t* sifreli,
                            Etiket& etiket) const noexcept
{
    GcmIslemi islem(m_anahtar);
    if (!islem.hazirMi())
    {
        return Sonuc::DONANIM_HATASI;
    }
    const auto nonceBaytlari = nonce.baytlar();
    const int donus = mbedtls_gcm_crypt_and_tag(islem.baglam(), MBEDTLS_GCM_ENCRYPT, metin.uzunluk,
                                                nonceBaytlari.data(), NONCE_BOYU, baslik.veri, baslik.uzunluk,
                                                metin.veri, sifreli, ETIKET_BOYU, etiket.data());
    return (donus == MBEDTLS_BASARILI) ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
}

Sonuc GuvenliKanal::coz(const Nonce& nonce, Dilim baslik, Dilim sifreli, const Etiket& etiket,
                        uint8_t* metin) const noexcept
{
    int donus = MBEDTLS_ERR_GCM_BAD_INPUT;
    GcmIslemi islem(m_anahtar);
    if (islem.hazirMi())
    {
        const auto nonceBaytlari = nonce.baytlar();
        donus = mbedtls_gcm_auth_decrypt(islem.baglam(), sifreli.uzunluk, nonceBaytlari.data(), NONCE_BOYU,
                                         baslik.veri, baslik.uzunluk, etiket.data(), ETIKET_BOYU,
                                         sifreli.veri, metin);
    }
    if (donus == MBEDTLS_BASARILI)
    {
        return Sonuc::BASARILI;
    }
    std::fill_n(metin, sifreli.uzunluk, static_cast<uint8_t>(0U));
    return (donus == MBEDTLS_ERR_GCM_AUTH_FAILED) ? Sonuc::DUZELTILEMEDI : Sonuc::DONANIM_HATASI;
}

} // namespace kupuydu::guvenlik
