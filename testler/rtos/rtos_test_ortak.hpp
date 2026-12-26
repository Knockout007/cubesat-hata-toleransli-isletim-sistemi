/**
 * @file    rtos_test_ortak.hpp
 * @brief   FreeRTOS senaryolarının ortak parçaları: sahte donanım, sonuç yazımı ve program çıkışı.
 */
#pragma once

#include "driver/i_uart.hpp"
#include "driver/i_watchdog.hpp"
#include "driver/i_yedek_bellek.hpp"
#include "ortak/sonuc.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace rtos_test
{

class SahteUart final : public kupuydu::driver::IUart
{
  public:
    kupuydu::Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override
    {
        for (uint32_t i = 0U; (i < uzunluk) && (m_boyut < sizeof(m_metin) - 1U); ++i)
        {
            m_metin[m_boyut] = static_cast<char>(veri[i]);
            ++m_boyut;
        }
        return kupuydu::Sonuc::BASARILI;
    }

    std::string metin() const { return {m_metin, m_boyut}; }

  private:
    char m_metin[4096] = {};
    uint32_t m_boyut = 0U;
};

class SahteWatchdog final : public kupuydu::driver::IWatchdog
{
  public:
    void besle() noexcept override { beslemeSayisi.fetch_add(1U); }

    std::atomic<uint32_t> beslemeSayisi{0U};
};

class SahteYedekBellek final : public kupuydu::driver::IYedekBellek
{
  public:
    uint32_t oku(uint32_t sira) const noexcept override { return m_kelimeler[sira]; }
    void yaz(uint32_t sira, uint32_t deger) noexcept override { m_kelimeler[sira] = deger; }

  private:
    std::array<std::atomic<uint32_t>, KELIME_SAYISI> m_kelimeler{};
};

inline uint32_t s_basarisiz = 0U;

inline void bekle(bool kosul, const char* aciklama)
{
    std::printf("%s: %s\n", kosul ? "GECTI" : "KALDI", aciklama);
    s_basarisiz += kosul ? 0U : 1U;
}

inline uint32_t gecisSayisi(const std::string& metin, const std::string& aranan)
{
    uint32_t sayi = 0U;
    for (std::size_t yer = metin.find(aranan); yer != std::string::npos; yer = metin.find(aranan, yer + 1U))
    {
        ++sayi;
    }
    return sayi;
}

[[noreturn]] inline void programiBitir()
{
    std::fflush(stdout);
    // exit() değil: o, diğer görevlerin iş parçacıkları çalışırken statik nesneleri yıkardı.
    std::_Exit((s_basarisiz == 0U) ? EXIT_SUCCESS : EXIT_FAILURE);
}

} // namespace rtos_test

// Başlık her senaryo programında tek bir .cpp tarafından içerilir; tanım bu yüzden burada durabilir.
extern "C" void freertosDogrulamaHatasi(const char* dosya, uint32_t satir)
{
    std::printf("configASSERT %s:%u\n", dosya, static_cast<unsigned>(satir));
    rtos_test::bekle(false, "FreeRTOS kendi denetiminde hata buldu");
    rtos_test::programiBitir();
}
