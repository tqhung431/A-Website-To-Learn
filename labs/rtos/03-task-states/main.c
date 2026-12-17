/* main.c — Lab 1.2 (given): tasks in different states, and a director that changes them. */
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "report.h"
#include "work.h"

static TaskHandle_t sampler, logger, worker;

void print_padded(const char *s, int width)
{
	int n = (int)strlen(s);

	uart_puts(s);
	while (n++ < width)
		uart_putc(' ');
}

static void sampler_task(void *arg) /* every 10 ms, 1 ms of work */
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		work_ms(1);
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(10));
	}
}

static void logger_task(void *arg) /* every 20 ms, 2 ms of work */
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		work_ms(2);
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(20));
	}
}

static void worker_task(void *arg) /* 1 ms of work, then sleep 5 ms */
{
	(void)arg;
	for (;;) {
		work_ms(1);
		vTaskDelay(pdMS_TO_TICKS(5));
	}
}

/* Parses one big message, then waits for a notification that never comes. */
static void parser_task(void *arg)
{
	volatile char buf[840]; /* most of its 1 KiB stack */

	(void)arg;
	for (size_t i = 0; i < sizeof(buf); i++)
		buf[i] = (char)i;
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	for (;;)
		;
}

static void step(const char *what)
{
	uart_puts("[");
	uart_putdec(xTaskGetTickCount());
	uart_puts(" ms] ");
	uart_puts(what);
	uart_puts("\n");
	task_report();
}

static void director_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
	step("start");

	xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
	vTaskSuspend(sampler);
	step("vTaskSuspend(sampler)");

	xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
	vTaskPrioritySet(logger, 3);
	step("vTaskPrioritySet(logger, 3)");

	xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
	vTaskDelete(worker);
	step("vTaskDelete(worker)");

	xTaskDelayUntil(&wake, pdMS_TO_TICKS(50));
	vTaskResume(sampler);
	step("vTaskResume(sampler)");

	uart_puts("done\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 1.2: task states, priorities and stack headroom\n");

	xTaskCreate(director_task, "director", configMINIMAL_STACK_SIZE * 2, NULL, 4, NULL);
	xTaskCreate(sampler_task, "sampler", configMINIMAL_STACK_SIZE, NULL, 3, &sampler);
	xTaskCreate(parser_task, "parser", configMINIMAL_STACK_SIZE * 2, NULL, 2, NULL);
	xTaskCreate(worker_task, "worker", configMINIMAL_STACK_SIZE, NULL, 2, &worker);
	xTaskCreate(logger_task, "logger", configMINIMAL_STACK_SIZE, NULL, 1, &logger);
	vTaskStartScheduler();
	return 1;
}
