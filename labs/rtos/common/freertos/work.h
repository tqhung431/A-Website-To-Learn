/* work.h — simulated work that costs CPU time, not wall-clock time. */
#ifndef WORK_H
#define WORK_H

#include <stdint.h>

/*
 * Measure how many loop iterations take 1 ms, using SysTick as a stopwatch. Call it
 * from main() before vTaskStartScheduler() (FreeRTOS reprograms SysTick afterwards).
 */
void work_calibrate(void);

/*
 * Spin for ms milliseconds of THIS task's CPU time. Unlike waiting for the tick count
 * to advance, time spent preempted by another task does not count.
 */
void work_ms(uint32_t ms);

#endif /* WORK_H */
