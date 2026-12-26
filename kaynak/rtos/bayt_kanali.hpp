/**
 * @file    bayt_kanali.hpp
 * @brief   Bir görevden diğerine bayt taşıyan kuyruk. Alan taraf onu seri port gibi görür.
 *
 * @details Seri portu tek görev okur (HaberlesmeTask); enjektöre ait baytlar buradan ona aktarılır.
 *
 * @gereksinim G-05, G-07
 * @bagimlilik driver/i_bayt_alici.hpp, ortak/dogrula.hpp, FreeRTOS
 */
#pragma once

#include "driver/i_bayt_alici.hpp"
#include "ortak/dogrula.hpp"
#include "ortak/sonuc.hpp"

#include <FreeRTOS.h>
#include <queue.h>

#include <array>
#include <cstdint>

namespace kupuydu::rtos
{

class BaytKanali final : public driver::IBaytAlici
{
  public:
    static constexpr uint32_t BOY = 80U; // En uzun iki enjektör komutundan fazla.

    BaytKanali() = default;
    BaytKanali(const BaytKanali&) = delete;
    BaytKanali& operator=(const BaytKanali&) = delete;

    // Görevler başlamadan önce bir kez çağrılır.
    void kur() noexcept
    {
        m_kuyruk = xQueueCreateStatic(BOY, 1U, m_bellek.data(), &m_kayit);
        KUPUYDU_DOGRULA(m_kuyruk != nullptr);
    }

    // Beklemez. Dönüş: BASARILI veya yer yoksa DOLU.
    [[nodiscard]] Sonuc ekle(uint8_t bayt) noexcept
    {
        return (xQueueSend(m_kuyruk, &bayt, 0U) == pdPASS) ? Sonuc::BASARILI : Sonuc::DOLU;
    }

    [[nodiscard]] Sonuc al(uint8_t& cikti, uint32_t beklemeMs) noexcept override
    {
        const bool geldi = xQueueReceive(m_kuyruk, &cikti, pdMS_TO_TICKS(beklemeMs)) == pdPASS;
        return geldi ? Sonuc::BASARILI : Sonuc::ZAMAN_ASIMI;
    }

  private:
    QueueHandle_t m_kuyruk = nullptr;
    StaticQueue_t m_kayit{};
    std::array<uint8_t, BOY> m_bellek{};
};

} // namespace kupuydu::rtos
