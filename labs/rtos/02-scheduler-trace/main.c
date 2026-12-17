/* main.c — Lab 1.1 (given): a small workload, then a chart of who ran in each tick. */
#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "trace.h"
#include "work.h"

#define CHART_TICKS 40

static TaskHandle_t ctrl, comm, log_a, log_b;

/* Control loop: every 10 ms, 2 ms of work. */
static void ctrl_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		work_ms(2);
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(10));
	}
}

/* Communication: every 20 ms, 5 ms of work. */
static void comm_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		work_ms(5);
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(20));
	}
}

/* Two loggers at the same priority: 4 ms of work, then sleep 6 ms. */
static void log_task(void *arg)
{
	(void)arg;
	for (;;) {
		work_ms(4);
		vTaskDelay(pdMS_TO_TICKS(6));
	}
}

static void chart_row(const char *label, void *task)
{
	uart_puts(label);
	for (TickType_t t = 0; t < CHART_TICKS; t++)
		uart_putc(trace_task_at(t) == task ? '#' : '.');
	uart_puts("\n");
}

static void report_task(void *arg)
{
	(void)arg;
	vTaskDelay(pdMS_TO_TICKS(CHART_TICKS));
	vTaskSuspendAll(); /* freeze the trace while printing */

	uart_puts("tick        0         1         2         3\n");
	uart_puts("            0123456789012345678901234567890123456789\n");
	chart_row("ctrl   (3)  ", ctrl);
	chart_row("comm   (2)  ", comm);
	chart_row("log_a  (1)  ", log_a);
	chart_row("log_b  (1)  ", log_b);
	chart_row("IDLE   (0)  ", xTaskGetIdleTaskHandle());
	uart_puts("switches recorded: ");
	uart_putdec(trace_count());
	uart_puts(", dropped: ");
	uart_putdec(trace_dropped());
	uart_puts("\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 1.1: who runs when (priority in brackets)\n");

	xTaskCreate(report_task, "report", configMINIMAL_STACK_SIZE * 2, NULL, 4, NULL);
	xTaskCreate(ctrl_task, "ctrl", configMINIMAL_STACK_SIZE, NULL, 3, &ctrl);
	xTaskCreate(comm_task, "comm", configMINIMAL_STACK_SIZE, NULL, 2, &comm);
	xTaskCreate(log_task, "log_a", configMINIMAL_STACK_SIZE, NULL, 1, &log_a);
	xTaskCreate(log_task, "log_b", configMINIMAL_STACK_SIZE, NULL, 1, &log_b);
	vTaskStartScheduler();
	return 1;
}
