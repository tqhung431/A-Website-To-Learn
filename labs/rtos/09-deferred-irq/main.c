/* main.c — Lab 4.2 (given): bursts of interrupts, and a task that must handle every one. */
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "deferred.h"
#include "mps2.h"
#include "work.h"

#define BURSTS    4
#define BURST_LEN 5

volatile enum method method;
TaskHandle_t handler;
static volatile uint32_t handled, calls;

static const char *const names[] = {
	"binary semaphore           ",
	"counting semaphore         ",
	"notify, take one (pdFALSE) ",
	"notify, take all (pdTRUE)  ",
};

static void print_num(uint32_t v, int width) /* right-aligned in width columns */
{
	char buf[11];
	int n = 0;

	do {
		buf[n++] = (char)('0' + v % 10);
		v /= 10;
	} while (v);
	while (n < width--)
		uart_putc(' ');
	while (n)
		uart_putc(buf[--n]);
}

/* Priority 2: lower than the task that triggers the interrupts. */
static void handler_task(void *arg)
{
	(void)arg;
	for (;;) {
		uint32_t n = wait_events();

		calls++;
		handled += n;
		work_ms(n); /* 1 ms per event */
	}
}

static void runner_task(void *arg)
{
	(void)arg;
	events_setup();
	uart_puts("method                       fired  handled  lost  calls\n");
	for (int m = M_BINARY; m <= M_NOTIFY_ALL; m++) {
		method = (enum method)m;
		handled = calls = 0;
		xTaskCreate(handler_task, "handler", configMINIMAL_STACK_SIZE, NULL, 2, &handler);

		for (int b = 0; b < BURSTS; b++) {
			for (int i = 0; i < BURST_LEN; i++)
				NVIC_STIR = EVENT_IRQn; /* the ISR runs right here, before the next line */
			vTaskDelay(pdMS_TO_TICKS(10));
		}
		vTaskDelay(pdMS_TO_TICKS(10));
		vTaskDelete(handler);

		uart_puts(names[m]);
		print_num(BURSTS * BURST_LEN, 7);
		print_num(handled, 9);
		print_num(BURSTS * BURST_LEN - handled, 6);
		print_num(calls, 7);
		uart_puts("\n");
	}
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 4.2: 4 bursts of 5 interrupts; the handler task has a lower priority\n");
	xTaskCreate(runner_task, "runner", configMINIMAL_STACK_SIZE * 2, NULL, 3, NULL);
	vTaskStartScheduler();
	return 1;
}
