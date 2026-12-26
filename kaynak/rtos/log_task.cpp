/**
 * @file    log_task.cpp
 * @brief   LogTask sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/log_task.hpp
 */
#include "rtos/log_task.hpp"

#include "ortak/dogrula.hpp"

namespace kupuydu::rtos
{

void LogTask::baslat(UBaseType_t oncelik) noexcept
{
    m_kuyruk = xQueueCreateStatic(KUYRUK_BOYU, sizeof(SatirYazici), m_kuyrukBellegi.data(), &m_kuyrukKaydi);
    KUPUYDU_DOGRULA(m_kuyruk != nullptr);
    const TaskHandle_t task =
        xTaskCreateStatic(&LogTask::giris, "Log", YIGIN_KELIME, this, oncelik, m_yigin.data(), &m_taskKaydi);
    KUPUYDU_DOGRULA(task != nullptr);
}

Sonuc LogTask::yaz(const SatirYazici& satir) noexcept
{
    if (xQueueSend(m_kuyruk, &satir, 0U) != pdPASS)
    {
        m_atilanSayisi.fetch_add(1U);
        return Sonuc::DOLU;
    }
    return Sonuc::BASARILI;
}

void LogTask::giris(void* nesne) noexcept
{
    static_cast<LogTask*>(nesne)->calis();
}

void LogTask::calis() noexcept
{
    static constexpr std::array<uint8_t, 2U> SATIR_SONU = {'\r', '\n'};
    for (;;)
    {
        SatirYazici satir;
        if (xQueueReceive(m_kuyruk, &satir, portMAX_DELAY) == pdPASS)
        {
            // Gönderim hatası bildirilemez: bildirilecek yer yine seri porttur.
            static_cast<void>(m_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
            static_cast<void>(m_uart.gonder(SATIR_SONU.data(), SATIR_SONU.size()));
        }
    }
}

} // namespace kupuydu::rtos
