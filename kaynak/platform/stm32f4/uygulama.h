/**
 * @file    uygulama.h
 * @brief   CubeMX'in ürettiği main.c (C) ile uçuş yazılımı (C++) arasındaki tek giriş noktası.
 *
 * @details Uzantısı .h, çünkü C dosyası da içeriyor.
 */
#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

    // Donanım kurulduktan sonra bir kez çağrılır. Görevleri kurar, FreeRTOS'u başlatır ve geri dönmez.
    void uygulamayiBaslat(void);

    // MemManage işleyicisi çağırır. Görev kurtarılabiliyorsa döner; yoksa programı durdurur, kartı IWDG resetler.
    void bellekIhlaliniIsle(void);

#ifdef __cplusplus
}
#endif
