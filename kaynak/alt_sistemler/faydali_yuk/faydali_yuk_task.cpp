/**
 * @file    faydali_yuk_task.cpp
 * @brief   FaydaliYukTask sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/faydali_yuk/faydali_yuk_task.hpp
 */
#include "alt_sistemler/faydali_yuk/faydali_yuk_task.hpp"

namespace kupuydu::alt_sistemler
{

void FaydaliYukTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    for (;;)
    {
        if (m_guc.faydaliYukAcikMi())
        {
            telemetri::TelemetriKaydi kayit;
            kayit.sonuc = m_sensor.oku(kayit.olcum);
            kayit.zamanMs = simdiMs();
            m_kuyruk.ekle(kayit);
        }
        kalpAtisi();
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

} // namespace kupuydu::alt_sistemler
