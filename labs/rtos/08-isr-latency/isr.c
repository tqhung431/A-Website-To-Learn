#include "FreeRTOS.h"
#include "queue.h"

#include "isr.h"
#include "mps2.h"

/*
 * TODO (Lab 4.1, step 2). Start TIMER0 so it interrupts every SAMPLE_PERIOD_US:
 * - TIMER_RELOAD = cycles per period - 1 (the timer counts MPS2_SYSCLK_HZ per second);
 * - NVIC_IPR8(TIMER0_IRQn) = IRQ_PRIORITY << (8 - configPRIO_BITS)  (BEFORE enabling!);
 * - TIMER_CTRL = enable | interrupt enable; NVIC_ISER(0) = 1 << TIMER0_IRQn.
 */
void sample_irq_start(void)
{
}

void sample_irq_stop(void)
{
	NVIC_ICER(0) = 1u << TIMER0_IRQn;
	TIMER_CTRL(TIMER0_BASE) = 0;
}

/*
 * TODO (Lab 4.1, step 3). The interrupt handler:
 * - take a time stamp first (stamp_now()), then clear the interrupt (TIMER_INTCLR = 1);
 * - xQueueSendFromISR(samples, &stamp, &woken), with BaseType_t woken = pdFALSE;
 * - if yield_from_isr: portYIELD_FROM_ISR(woken).
 */
