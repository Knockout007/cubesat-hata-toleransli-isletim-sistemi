/**
 * @file    kaynak_sahipligi.hpp
 * @brief   Tek bir donanımı görevler arasında sıraya koyan kayıt: şu an kim kullanıyor?
 *
 * @details Mutex yerine kullanılır: watchdog bir görevi kullanımın ortasında silerse mutex sonsuza dek
 * kilitli kalırdı. Burada yeniden başlatılan görev kendini hâlâ sahip görür, donanımı kurtarıp sürdürür
 *          (K-026).
 *
 * @gereksinim G-01, G-07
 * @bagimlilik FreeRTOS
 */
#pragma once

#include <FreeRTOS.h>
#include <task.h>

#include <cstdint>

namespace kupuydu::rtos
{

// Dikkat: Yalnızca görevlerden çağrılır, ISR'dan veya kritik bölgeden çağrılmaz.
class KaynakSahipligi
{
  public:
    enum class Durum : uint8_t
    {
        ALINDI,
        YARIM_KALMIS, // Alındı, ama bu görevin önceki çalışması kullanımın ortasında silinmiş: önce kurtar.
        ZAMAN_ASIMI,  // Alınamadı.
    };

    // Kaynak boşalana kadar, en çok enCokMs kadar uyuyarak bekler.
    [[nodiscard]] Durum al(uint32_t enCokMs) noexcept;

    void birak() noexcept;

  private:
    TaskHandle_t m_sahip = nullptr;
};

} // namespace kupuydu::rtos
