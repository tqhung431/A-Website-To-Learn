/* main.c — Lab 4.1 (given): how long from the interrupt to the task that handles it? */
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "isr.h"
#include "mps2.h"

#define N_SAMPLES 20

QueueHandle_t samples;
volatile int yield_from_isr;

/* Latency bins, in microseconds. */
static const uint32_t bin_top[] = { 50, 500, 1000, 0xffffffffu };
static const char *const bin_name[] = { "   0-49 ", " 50-499 ", "500-999 ", "1000+   " };
#define N_BINS 4

/* Low priority, never blocks: the CPU is always busy with something. */
static void busy_task(void *arg)
{
	(void)arg;
	for (;;)
		;
}

static void measure(const char *title)
{
	uint32_t bins[N_BINS] = { 0 }, got = 0, max = 0;
	uint32_t stamp;

	uart_puts(title);
	xQueueReset(samples);
	vTaskDelay(1); /* start just after a tick, so every run sees the same phases */
	sample_irq_start();
	while (got < N_SAMPLES) {
		if (xQueueReceive(samples, &stamp, pdMS_TO_TICKS(100)) != pdPASS) {
			uart_puts("  no sample for 100 ms: is TIMER0 interrupting?\n");
			break;
		}
		uint32_t us = (stamp - stamp_now()) / (MPS2_SYSCLK_HZ / 1000000u);
		int b = 0;

		while (us >= bin_top[b])
			b++;
		bins[b]++;
		if (us > max)
			max = us;
		got++;
	}
	sample_irq_stop();
	for (int b = 0; b < N_BINS; b++) {
		uart_puts("  ");
		uart_puts(bin_name[b]);
		uart_puts(" us  ");
		for (uint32_t i = 0; i < bins[b]; i++)
			uart_putc('#');
		uart_puts(" ");
		uart_putdec(bins[b]);
		uart_puts("\n");
	}
	uart_puts(max < 50 ? "  worst case: under 50 us\n" : "  worst case: about a tick\n");
}

static void handler_task(void *arg)
{
	(void)arg;
	yield_from_isr = 0;
	measure("1) xQueueSendFromISR, no yield: the task runs at the next tick\n");
	yield_from_isr = 1;
	measure("2) with portYIELD_FROM_ISR(woken): the task runs as the ISR returns\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 4.1: interrupt -> task latency, 20 samples each\n");

	/* TIMER1 runs free from 0xffffffff downwards: the clock for the time stamps. */
	TIMER_RELOAD(TIMER1_BASE) = 0xffffffffu;
	TIMER_VALUE(TIMER1_BASE) = 0xffffffffu;
	TIMER_CTRL(TIMER1_BASE) = TIMER_CTRL_EN;

	samples = xQueueCreate(4, sizeof(uint32_t));
	xTaskCreate(handler_task, "handler", configMINIMAL_STACK_SIZE * 2, NULL, 3, NULL);
	xTaskCreate(busy_task, "busy", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	vTaskStartScheduler();
	return 1;
}
