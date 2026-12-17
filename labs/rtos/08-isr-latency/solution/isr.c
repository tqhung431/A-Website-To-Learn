#include "FreeRTOS.h"
#include "queue.h"

#include "isr.h"
#include "mps2.h"

void sample_irq_start(void)
{
	TIMER_RELOAD(TIMER0_BASE) = MPS2_SYSCLK_HZ / 1000000u * SAMPLE_PERIOD_US - 1;
	TIMER_VALUE(TIMER0_BASE) = TIMER_RELOAD(TIMER0_BASE);
	NVIC_IPR8(TIMER0_IRQn) = IRQ_PRIORITY << (8 - configPRIO_BITS);
	TIMER_CTRL(TIMER0_BASE) = TIMER_CTRL_EN | TIMER_CTRL_IRQEN;
	NVIC_ISER(0) = 1u << TIMER0_IRQn;
}

void sample_irq_stop(void)
{
	NVIC_ICER(0) = 1u << TIMER0_IRQn;
	TIMER_CTRL(TIMER0_BASE) = 0;
}

void TIMER0_IRQHandler(void)
{
	uint32_t stamp = stamp_now();
	BaseType_t woken = pdFALSE;

	TIMER_INTCLR(TIMER0_BASE) = 1;
	xQueueSendFromISR(samples, &stamp, &woken);
	if (yield_from_isr)
		portYIELD_FROM_ISR(woken);
}
