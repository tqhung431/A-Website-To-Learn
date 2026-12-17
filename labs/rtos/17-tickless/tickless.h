/* tickless.h — Lab 8.2: sleep through idle time instead of taking a tick every 1 ms. */
#ifndef TICKLESS_H
#define TICKLESS_H

#include <stdint.h>

#include "FreeRTOS.h"

#define CYCLES_PER_TICK (configCPU_CLOCK_HZ / configTICK_RATE_HZ) /* 25000 */
#define MAX_IDLE_TICKS  1000 /* sleep at most 1 s at a time */

/* Filled in by vPortSuppressTicksAndSleep, printed by main.c. */
struct tickless_stats {
	uint32_t sleeps;      /* times it really slept (WFI) */
	uint32_t by_timer;    /* ... and woke because TIMER1 expired */
	uint32_t ticks_slept; /* ticks passed to vTaskStepTick in total */
};
extern struct tickless_stats tickless_stats;

/*
 * Yours (tickless.c). The idle task calls it, with the scheduler suspended, when no task
 * is due for at least configEXPECTED_IDLE_TIME_BEFORE_SLEEP ticks. TIMER1 is free for it;
 * main.c has enabled its interrupt and its handler only clears it.
 */
void vPortSuppressTicksAndSleep(TickType_t expected_idle_ticks);

/*
 * main.c: sleep until an enabled interrupt is pending, even with interrupts masked. On a
 * real chip this is `dsb; wfi; isb`. Under QEMU's -icount, WFI sometimes misses the first
 * expiry of a timer and wakes one period late, so this lab waits by polling the NVIC.
 */
void cpu_sleep(void);

#endif /* TICKLESS_H */
