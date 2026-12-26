/**
 * @file    telemetri_kaydi.hpp
 * @brief   Telemetri kuyruğunda bekleyen tek bir kayıt.
 *
 * @gereksinim G-05, G-06
 * @bagimlilik driver/i_sensor.hpp, ortak/sonuc.hpp
 */
#pragma once

#include "driver/i_sensor.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::telemetri
{

// Faydalı yükün bir ölçümü. Ölçüm başarısızsa da kayıt oluşur: yer istasyonu sensörün sustuğunu görsün.
struct TelemetriKaydi
{
    uint32_t zamanMs = 0U; // Ölçümün bittiği an, açılıştan beri.
    Sonuc sonuc = Sonuc::DONANIM_HATASI;
    driver::CevreOlcumu olcum; // Yalnızca sonuc BASARILI ise anlamlıdır.
};

} // namespace kupuydu::telemetri
