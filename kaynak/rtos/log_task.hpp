/**
 * @file    log_task.hpp
 * @brief   Görevlerden gelen log satırlarını sırayla seri porta yazan görev.
 *
 * @details Seri port yavaştır: 115200 baud'da bir satır yaklaşık 8 ms sürer. Görevler satırı kuyruğa bırakıp
 *          hemen işine döner, yazma işini en düşük öncelikli bu görev yapar. Böylece iki görevin satırları da
 *          birbirine karışmaz.
 *          Kuyruk doluysa satır atılır ve sayılır; log için hiçbir görev bekletilmez.
 *
 * @gereksinim G-01
 * @bagimlilik driver/i_uart.hpp, ortak/satir_yazici.hpp, FreeRTOS
 */
#pragma once

#include "driver/i_uart.hpp"
#include "ortak/satir_yazici.hpp"
#include "ortak/sonuc.hpp"

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <type_traits>

namespace kupuydu::rtos
{

class LogTask
{
    // Kuyruk satırı bayt bayt kopyalar.
    static_assert(std::is_trivially_copyable_v<SatirYazici>, "Satir kuyrukta kopyalanabilir olmali.");

  public:
    explicit LogTask(driver::IUart& uart) noexcept : m_uart(uart) {}

    LogTask(const LogTask&) = delete;
    LogTask& operator=(const LogTask&) = delete;

    // Kuyruğu ve görevi kurar. yaz() ilk kez çağrılmadan önce, bir kez çağrılır.
    void baslat(UBaseType_t oncelik) noexcept;

    // Satırı kuyruğa bırakır, beklemez. ISR içinden çağrılmaz.
    // Dönüş: BASARILI veya kuyruk doluysa DOLU (satır atılır).
    Sonuc yaz(const SatirYazici& satir) noexcept;

    [[nodiscard]] uint32_t atilanSayisi() const noexcept { return m_atilanSayisi.load(); }

  private:
    static constexpr uint32_t KUYRUK_BOYU = 16U;
    static constexpr uint32_t YIGIN_KELIME = 256U;

    static void giris(void* nesne) noexcept;
    [[noreturn]] void calis() noexcept;

    driver::IUart& m_uart;
    std::atomic<uint32_t> m_atilanSayisi{0U};
    QueueHandle_t m_kuyruk = nullptr;
    StaticQueue_t m_kuyrukKaydi{};
    std::array<uint8_t, KUYRUK_BOYU * sizeof(SatirYazici)> m_kuyrukBellegi{};
    StaticTask_t m_taskKaydi{};
    std::array<StackType_t, YIGIN_KELIME> m_yigin{};
};

} // namespace kupuydu::rtos
