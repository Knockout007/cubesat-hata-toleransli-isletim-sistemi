/**
 * @file    FreeRTOSConfig.h
 * @brief   FreeRTOS ayarları (NUCLEO-F446RE).
 *
 * @details Sabitler #define ile yazılır, çünkü FreeRTOS C ile yazılmıştır ve bunları derlemeden önce okur
 *          (KOD_STANDART §1'deki constexpr kuralının istisnası).
 *
 * @gereksinim G-01
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif
    extern uint32_t SystemCoreClock;
    void freertosDogrulamaHatasi(const char* dosya, uint32_t satir);
    uint32_t calismaSuresiUs(void);
#ifdef __cplusplus
}
#endif

/* Zamanlayıcı */
#define configCPU_CLOCK_HZ (SystemCoreClock)
#define configTICK_RATE_HZ 1000
#define configTICK_TYPE_WIDTH_IN_BITS TICK_TYPE_WIDTH_32_BITS
#define configUSE_PREEMPTION 1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TIME_SLICING 1
#define configMAX_PRIORITIES 6
#define configMINIMAL_STACK_SIZE 128
#define configMAX_TASK_NAME_LEN 16
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configUSE_TIMERS 0

/* Bellek tamamen statik (K-010). Boşta görevinin belleğini çekirdeğin kendisi ayırır. */
#define configSUPPORT_STATIC_ALLOCATION 1
#define configSUPPORT_DYNAMIC_ALLOCATION 0
#define configKERNEL_PROVIDED_STATIC_MEMORY 1

/* Denetimler */
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configASSERT(kosul)                                                                                  \
    if ((kosul) == 0)                                                                                        \
    {                                                                                                        \
        freertosDogrulamaHatasi(__FILE__, __LINE__);                                                         \
    }

/* Görev başına işlemci süresi, TIM5 ile mikrosaniye olarak ölçülür. */
#define configGENERATE_RUN_TIME_STATS 1
#define configUSE_TRACE_FACILITY 1
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS() /* TIM5, uygulamayiBaslat() içinde başlatılır. */
#define portGET_RUN_TIME_COUNTER_VALUE() calismaSuresiUs()

/* Kesme öncelikleri. STM32F4 dört bit kullanır: 0 en acil, 15 en düşük.
   Önceliği 5'ten küçük olan ISR'lar kritik bölgede de çalışır, ama FreeRTOS fonksiyonu çağıramaz. */
#define configPRIO_BITS 4
#define configKERNEL_INTERRUPT_PRIORITY (15 << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (5 << (8 - configPRIO_BITS))

/* Kesme tablosundaki standart adlar doğrudan FreeRTOS'a bağlanır. */
#define vPortSVCHandler SVC_Handler
#define xPortPendSVHandler PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

#define INCLUDE_vTaskDelete 1
#define INCLUDE_vTaskDelay 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_xTaskDelayUntil 1
#define INCLUDE_xTaskGetCurrentTaskHandle 1 // PaylasilanI2c hattın sahibini tanır.
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle 1
#define INCLUDE_xTaskGetHandle 1 // Hata enjektörü denetleyiciyi adıyla bulur.
#define INCLUDE_xTaskGetSchedulerState 1 // Bellek ihlali işleyicisi görev değiştirebilir mi diye sorar.
