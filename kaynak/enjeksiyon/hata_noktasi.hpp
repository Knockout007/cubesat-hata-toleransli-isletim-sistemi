/**
 * @file    hata_noktasi.hpp
 * @brief   Bir görevin döngüsüne konan ve istenince o görevi kilitleyen, taşıran veya bozan nokta.
 *
 * @details Sonsuz döngü, deadlock ve yığın taşması, görevin kendi içinde oluşmalıdır; dışarıdan taklit
 * edilemez. KUPUYDU_HATA_ENJEKSIYONU kapalıysa (uçuş derlemesi) uygula() boştur, bozulmaAl() hep YOK döner.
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
    TASMA, // Görev yığınının altına yazar, sonra döngüde kalır.
};

enum class Bozulma : uint8_t
{
    YOK = 0,
    GIRDI, // Görevin bu turdaki girdisi bozulur.
    DURUM, // Görevin durumu bozulur ve yeniden başlayana kadar bozuk kalır.
};

class HataNoktasi
{
  public:
    explicit HataNoktasi(rtos::LogTask& log) noexcept : m_log(log) {}

    HataNoktasi(const HataNoktasi&) = delete;
    HataNoktasi& operator=(const HataNoktasi&) = delete;

    // Görev bu noktadan bir sonraki geçişinde bir kez kilitlenir. Başka görevden çağrılır.
    void iste(Kilitlenme tur) noexcept { m_istek.store(tur); }

    // Görev bir sonraki bozulmaAl() çağrısında bu bozulmayı alır. Başka görevden çağrılır.
    void bozulmaIste(Bozulma tur) noexcept { m_bozulma.store(tur); }

    // Bekleyen bozulma isteğini bir kez döndürür. Veriyi görevin kendisi bozar.
    [[nodiscard]] Bozulma bozulmaAl() noexcept;

    // Görevin döngüsünden her turda çağrılır. Bekleyen kilitlenme isteği varsa geri dönmez.
    void uygula() noexcept;

  private:
    rtos::LogTask& m_log;
    std::atomic<Kilitlenme> m_istek{Kilitlenme::YOK};
    std::atomic<Bozulma> m_bozulma{Bozulma::YOK};
};

} // namespace kupuydu::enjeksiyon
