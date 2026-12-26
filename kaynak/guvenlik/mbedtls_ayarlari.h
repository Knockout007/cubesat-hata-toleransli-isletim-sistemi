/**
 * @file    mbedtls_ayarlari.h
 * @brief   mbedTLS'in derleme ayarları: yalnızca AES-128 ve GCM açık.
 *
 * @details mbedTLS bu dosyayı kendi varsayılan ayarlarının yerine okur (CMake'teki MBEDTLS_CONFIG_FILE).
 *          Burada yazmayan her özellik kapalıdır. Kütüphane C ile derlendiği ve makro beklediği için dosya .h
 *          uzantılıdır ve sabitler #define ile yazılır.
 *
 *          Dinamik bellek, dosya, saat ve rastgele sayı kullanan bölümler kapalıdır (K-010, K-034).
 *
 * @gereksinim G-08
 * @bagimlilik ucuncu_parti/mbedtls
 */
#pragma once

#define MBEDTLS_AES_C
#define MBEDTLS_GCM_C

// Etiket karşılaştırması gibi işlemlerde sürenin veriye bağlı olmaması için assembly parçalarına izin verir.
#define MBEDTLS_HAVE_ASM

// Tablolar Flash'ta sabit durur. Kapalıyken ilk kullanımda RAM'de hesaplanırlar: hem RAM harcar hem de SEU'ya
// açıktır.
#define MBEDTLS_AES_ROM_TABLES

// Dört tablo yerine bir tablo: boyut için derlenince (-Os) 3 KB kazandırır, karşılığında biraz yavaştır.
// Saniyede birkaç kısa paket için hız sorun değildir.
#define MBEDTLS_AES_FEWER_TABLES

#define MBEDTLS_AES_ONLY_128_BIT_KEY_LENGTH

// GCM, paketi çözerken de AES'in yalnızca şifreleme yönünü kullanır; ters yönün kodu ve tabloları
// gereksizdir.
#define MBEDTLS_BLOCK_CIPHER_NO_DECRYPT

// Yalnızca PC testleri için: mbedTLS, Windows'ta bu bölüm olmadan derlenmeyi reddeder. Kart programına
// girmez.
#ifdef _WIN32
#define MBEDTLS_PLATFORM_C
#endif
