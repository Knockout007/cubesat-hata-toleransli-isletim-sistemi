/**
 * @file    hata_noktasi.hpp
 * @brief   Bir görevin döngüsüne konan ve istenince o görevi kilitleyen nokta.
 *
 * @details Sonsuz döngü ve deadlock, görevin kendi içinde oluşmalıdır; dışarıdan taklit edilemez.
 *          KUPUYDU_HATA_ENJEKSIYONU kapalıysa (uçuş derlemesi) uygula() boştur.
 *
 * @gereksinim G-07
 * @bagimlilik rtos/log_task.hpp
 */
#pragma once

#include "rtos/log_task.hpp"

#include <atomic>
#include <cstdint>

namespace kupuydu::enjeksiyon
{

enum class Kilitlenme : uint8_t
{
    YOK = 0,
    DONGU,
    BLOKE,
};

class HataNoktasi
{
  public:
    explicit HataNoktasi(rtos::LogTask& log) noexcept : m_log(log) {}

    HataNoktasi(const HataNoktasi&) = delete;
    HataNoktasi& operator=(const HataNoktasi&) = delete;

    // Görev bu noktadan bir sonraki geçişinde bir kez kilitlenir. Başka görevden çağrılır.
    void iste(Kilitlenme tur) noexcept { m_istek.store(tur); }

    // Görevin döngüsünden her turda çağrılır. Bekleyen istek varsa geri dönmez.
    void uygula() noexcept;

  private:
    rtos::LogTask& m_log;
    std::atomic<Kilitlenme> m_istek{Kilitlenme::YOK};
};

} // namespace kupuydu::enjeksiyon
