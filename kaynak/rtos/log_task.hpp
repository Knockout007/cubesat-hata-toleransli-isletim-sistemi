/**
 * @file    log_task.hpp
 * @brief   Görevlerden gelen log satırlarını sırayla seri porta yazan görev.
 *
 * @details Seri port yavaştır: 115200 baud'da bir satır yaklaşık 8 ms sürer. Görevler satırı kuyruğa bırakıp
 *          hemen işine döner, yazma işini en düşük öncelikli bu görev yapar. Böylece iki görevin satırları da
 *          birbirine karışmaz.
 *          Kuyruk doluysa satır atılır ve sayılır; log için hiçbir görev bekletilmez.
 *
 *          Görev watchdog ile izlenmez: log yalnızca teşhis içindir, susması uyduyu resetlemeyi gerektirmez.
 *
 * @gereksinim G-01
 * @bagimlilik driver/i_uart.hpp, ortak/satir_yazici.hpp, rtos/task.hpp, FreeRTOS
 */
#pragma once

#include "driver/i_uart.hpp"
#include "ortak/satir_yazici.hpp"
#include "ortak/sonuc.hpp"
#include "rtos/task.hpp"

#include <FreeRTOS.h>
#include <queue.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace kupuydu::rtos
{

class LogTask final : public Task
{
    // Kuyruk satırı bayt bayt kopyalar.
    static_assert(std::is_trivially_copyable_v<SatirYazici>, "Satir kuyrukta kopyalanabilir olmali.");

  public:
    template <std::size_t KELIME>
    LogTask(driver::IUart& uart, UBaseType_t oncelik, TaskYigini<KELIME>& yigin) noexcept
        : Task("Log", oncelik, yigin), m_uart(uart)
    {
    }

    // Kuyruğu kurar. yaz() veya baslat() ilk kez çağrılmadan önce, bir kez çağrılır.
    void kuyruguKur() noexcept;

    // Satırı kuyruğa bırakır, beklemez. ISR içinden çağrılmaz.
    // Dönüş: BASARILI veya kuyruk doluysa DOLU (satır atılır).
    Sonuc yaz(const SatirYazici& satir) noexcept;

    [[nodiscard]] uint32_t atilanSayisi() const noexcept { return m_atilanSayisi.load(); }

  private:
    static constexpr uint32_t KUYRUK_BOYU = 16U;

    void calis() noexcept override;

    driver::IUart& m_uart;
    std::atomic<uint32_t> m_atilanSayisi{0U};
    QueueHandle_t m_kuyruk = nullptr;
    StaticQueue_t m_kuyrukKaydi{};
    std::array<uint8_t, KUYRUK_BOYU * sizeof(SatirYazici)> m_kuyrukBellegi{};
};

} // namespace kupuydu::rtos
