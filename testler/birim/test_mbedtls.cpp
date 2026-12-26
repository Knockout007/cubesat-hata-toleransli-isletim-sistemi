/**
 * @file    test_mbedtls.cpp
 * @brief   mbedTLS'in bizim ayarlarımızla (guvenlik/mbedtls_ayarlari.h) doğru çalıştığını denetler.
 *
 * @details Kapsamlı NIST vektörleri GuvenliKanal testlerindedir. Burada yalnızca kapatılan özelliklerin
 * AES-128-GCM'i bozmadığına bakılır.
 */
#include <gtest/gtest.h>
#include <mbedtls/gcm.h>

#include <array>
#include <cstdint>

namespace
{

constexpr uint32_t ANAHTAR_BIT = 128U;
constexpr uint32_t BLOK_BOYU = 16U;
constexpr uint32_t NONCE_BOYU = 12U;

using Blok = std::array<uint8_t, BLOK_BOYU>;
using Nonce = std::array<uint8_t, NONCE_BOYU>;

// GCM tanım belgesindeki (McGrew ve Viega) 2 numaralı test: anahtar, nonce ve metin sıfır.
constexpr Blok SIFRELI = {0x03, 0x88, 0xDA, 0xCE, 0x60, 0xB6, 0xA3, 0x92,
                          0xF3, 0x28, 0xC2, 0xB9, 0x71, 0xB2, 0xFE, 0x78};
constexpr Blok ETIKET = {0xAB, 0x6E, 0x47, 0xD4, 0x2C, 0xEC, 0x13, 0xBD,
                         0xF5, 0x3A, 0x67, 0xB2, 0x12, 0x57, 0xBD, 0xDF};

class Mbedtls : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        mbedtls_gcm_init(&m_gcm);
        const Blok anahtar{};
        ASSERT_EQ(mbedtls_gcm_setkey(&m_gcm, MBEDTLS_CIPHER_ID_AES, anahtar.data(), ANAHTAR_BIT), 0);
    }

    void TearDown() override { mbedtls_gcm_free(&m_gcm); }

    int coz(const Blok& etiket, Blok& metin)
    {
        const Nonce nonce{};
        return mbedtls_gcm_auth_decrypt(&m_gcm, SIFRELI.size(), nonce.data(), nonce.size(), nullptr, 0U,
                                        etiket.data(), etiket.size(), SIFRELI.data(), metin.data());
    }

    mbedtls_gcm_context m_gcm;
};

} // namespace

TEST_F(Mbedtls, BilinenVektorAyniSifreliMetniVeEtiketiUretir)
{
    const Nonce nonce{};
    const Blok metin{};
    Blok sifreli{};
    Blok etiket{};

    ASSERT_EQ(mbedtls_gcm_crypt_and_tag(&m_gcm, MBEDTLS_GCM_ENCRYPT, metin.size(), nonce.data(), nonce.size(),
                                        nullptr, 0U, metin.data(), sifreli.data(), etiket.size(),
                                        etiket.data()),
              0);

    EXPECT_EQ(sifreli, SIFRELI);
    EXPECT_EQ(etiket, ETIKET);
}

TEST_F(Mbedtls, SifreliMetinGeriCozulur)
{
    Blok metin;
    metin.fill(0xFFU);

    ASSERT_EQ(coz(ETIKET, metin), 0);

    EXPECT_EQ(metin, Blok{});
}

TEST_F(Mbedtls, TekBitiDegisenEtiketReddedilir)
{
    Blok etiket = ETIKET;
    etiket[0] ^= 1U;
    Blok metin;

    EXPECT_EQ(coz(etiket, metin), MBEDTLS_ERR_GCM_AUTH_FAILED);
}
