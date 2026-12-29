/**
 * @file    yigin_durumu.hpp
 * @brief   Bir görevin yığınından en dar anında ne kadar kaldığı.
 *
 * @details FreeRTOS'tan ayrı bir dosyadadır; telemetri paketini hazırlayan kod FreeRTOS'u bilmez.
 *
 * @gereksinim G-05, G-07
 * @bagimlilik yok (yalnızca standart kütüphane)
 */
#pragma once

#include <cstdint>

namespace kupuydu::rtos
{

struct YiginDurumu
{
    const char* ad = "";
    uint32_t kalanBayt = 0U; // Görev başladığından beri görülen en küçük boş yer.
    uint32_t toplamBayt = 0U;
};

} // namespace kupuydu::rtos
