/* main.c — Lab 0.2 (given): board setup, logging, then hand the CPU to FreeRTOS. */
#include "FreeRTOS.h"
#include "task.h"

#include "app.h"
#include "mps2.h"

void log_event(const char *what, uint32_t n)
{
	uint32_t t = xTaskGetTickCount() * portTICK_PERIOD_MS;
	uart_puts("[");
	for (uint32_t lim = 100000; lim > 1 && t < lim; lim /= 10)
		uart_putc(' ');
	uart_putdec(t);
	uart_puts(" ms] ");
	uart_puts(what);
	uart_putc(' ');
	uart_putdec(n);
	uart_puts("\n");
}

void busy_ms(uint32_t ms)
{
	TickType_t start = xTaskGetTickCount();

	while (xTaskGetTickCount() - start < pdMS_TO_TICKS(ms))
		; /* no delay call: the task stays Running (or Ready, if preempted) */
}

void finish(void)
{
	uart_puts("done\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("FreeRTOS " tskKERNEL_VERSION_NUMBER " on Cortex-M3, tick ");
	uart_putdec(configTICK_RATE_HZ);
	uart_puts(" Hz\n");

	app_start();
	vTaskStartScheduler(); /* never returns while things are fine */

	uart_puts("vTaskStartScheduler returned: not enough heap for the idle task?\n");
	return 1;
}
