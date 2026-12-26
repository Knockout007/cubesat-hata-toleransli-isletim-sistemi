/**
 * @file    telemetri_kuyrugu.hpp
 * @brief   Yere gönderilmeyi bekleyen telemetri kayıtlarının kuyruğu.
 *
 * @details Kuyruk dolarsa en eski kayıt atılır: bağlantı geri geldiğinde en güncel durum gitsin. Kaydı
 * bırakan görev hiçbir durumda bekletilmez.
 *
 * @gereksinim G-05, G-06
 * @bagimlilik telemetri/telemetri_kaydi.hpp, FreeRTOS
 */
#pragma once

#include "telemetri/telemetri_kaydi.hpp"

#include <FreeRTOS.h>
#include <queue.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kupuydu::telemetri
{

class TelemetriKuyrugu
{
  public:
    static constexpr uint32_t BOY = 16U;

    TelemetriKuyrugu() = default;
    TelemetriKuyrugu(const TelemetriKuyrugu&) = delete;
    TelemetriKuyrugu& operator=(const TelemetriKuyrugu&) = delete;

    // Görevler başlamadan önce bir kez çağrılır.
    void kur() noexcept;

    // Kaydı ekler, beklemez. Yer yoksa en eski kaydı atar. ISR içinden çağrılmaz.
    void ekle(const TelemetriKaydi& kayit) noexcept;

    // En eski kaydı alır. Dönüş: beklemeMs içinde kayıt gelmezse false.
    [[nodiscard]] bool al(TelemetriKaydi& cikti, uint32_t beklemeMs) noexcept;

    [[nodiscard]] uint32_t atilanSayisi() const noexcept { return m_atilanSayisi; }

  private:
    QueueHandle_t m_kuyruk = nullptr;
    StaticQueue_t m_kuyrukKaydi{};
    std::array<uint8_t, BOY * sizeof(TelemetriKaydi)> m_bellek{};
    std::atomic<uint32_t> m_atilanSayisi{0U};
};

} // namespace kupuydu::telemetri
