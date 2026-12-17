/* isr.h — Lab 4.1: a timer interrupt hands samples to a task. */
#ifndef ISR_H
#define ISR_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"

#include "mps2.h"

#define SAMPLE_PERIOD_US 1522 /* TIMER0 period: not a multiple of the 1 ms tick */
#define IRQ_PRIORITY     6    /* 0 (most urgent) .. 7, in the top 3 bits of the byte */

extern QueueHandle_t samples;          /* the ISR sends one uint32_t time stamp per interrupt */
extern volatile int yield_from_isr;    /* 1: request a context switch from the ISR */

/* Given (main.c): time stamps from TIMER1, counting DOWN at 25 MHz. */
static inline uint32_t stamp_now(void)
{
	return TIMER_VALUE(TIMER1_BASE);
}

/* Yours (isr.c). */
void sample_irq_start(void); /* program TIMER0 and the NVIC */
void sample_irq_stop(void);
/* and void TIMER0_IRQHandler(void) */

#endif /* ISR_H */
