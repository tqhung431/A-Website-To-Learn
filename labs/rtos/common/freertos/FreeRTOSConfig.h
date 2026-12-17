/* FreeRTOSConfig.h — shared by the RTOS labs (QEMU mps2-an385, Cortex-M3 at 25 MHz). */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#define configCPU_CLOCK_HZ               25000000
#define configTICK_RATE_HZ               1000      /* 1 tick = 1 ms */
#define configUSE_PREEMPTION             1
#define configUSE_TIME_SLICING           1
#define configMAX_PRIORITIES             5
#define configMINIMAL_STACK_SIZE         128       /* in words: 512 bytes */
#define configMAX_TASK_NAME_LEN          12
#define configTICK_TYPE_WIDTH_IN_BITS    TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD          1

#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configSUPPORT_STATIC_ALLOCATION  0
#define configTOTAL_HEAP_SIZE            (32 * 1024)

#define configUSE_IDLE_HOOK              0
#define configUSE_TICK_HOOK              0
#define configUSE_MALLOC_FAILED_HOOK     1
#define configCHECK_FOR_STACK_OVERFLOW   2

#define configUSE_MUTEXES                1
#define configUSE_RECURSIVE_MUTEXES      1
#define configUSE_COUNTING_SEMAPHORES    1
#define configQUEUE_REGISTRY_SIZE        0
#define configUSE_TIMERS                 1
#define configTIMER_TASK_PRIORITY        (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH         8
#define configTIMER_TASK_STACK_DEPTH     configMINIMAL_STACK_SIZE
#define configUSE_TRACE_FACILITY         1

#define INCLUDE_vTaskDelay               1
#define INCLUDE_xTaskDelayUntil          1
#define INCLUDE_vTaskDelete              1
#define INCLUDE_vTaskSuspend             1
#define INCLUDE_vTaskPrioritySet         1
#define INCLUDE_uxTaskPriorityGet        1
#define INCLUDE_xSemaphoreGetMutexHolder 1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetSchedulerState   1

/*
 * Cortex-M interrupt priorities: lower number = more urgent. Only the top
 * configPRIO_BITS bits of the 8-bit field exist. ISRs that call FreeRTOS "FromISR"
 * functions must have a priority number >= configMAX_SYSCALL_INTERRUPT_PRIORITY.
 */
#define configPRIO_BITS                         3
#define configKERNEL_INTERRUPT_PRIORITY         (7 << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    (5 << (8 - configPRIO_BITS))

/* The port's handlers take the names used in the vector table (common/mps2/boot.c). */
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

/* A failed configASSERT prints where, then ends the QEMU run. */
void rtos_assert_failed(const char *file, int line);
#define configASSERT(x) do { if (!(x)) rtos_assert_failed(__FILE__, __LINE__); } while (0)

/* A lab can add or override settings (for example trace hooks) in its own lab_config.h. */
#if defined(__has_include)
#if __has_include("lab_config.h")
#include "lab_config.h"
#endif
#endif

#endif /* FREERTOS_CONFIG_H */
