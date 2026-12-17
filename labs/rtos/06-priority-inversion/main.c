/* main.c — Lab 3.1 (given): the classic priority inversion, run twice. */
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "lock.h"
#include "mps2.h"
#include "trace.h"
#include "work.h"

#define CHART_TICKS 20

static TaskHandle_t runner, high, mid, low;
static SemaphoreHandle_t lock;
static TickType_t base;                 /* tick 0 of the chart */
static struct use_stats high_st, low_st;

/* Block until tick t. (xTaskDelayUntil cannot start from a time in the future.) */
static void sleep_until(TickType_t t)
{
	vTaskDelay(t - xTaskGetTickCount());
}

/* low (1): takes the lock at tick 0 and holds it for 4 ms of work. */
static void low_task(void *arg)
{
	(void)arg;
	sleep_until(base);
	use_shared(lock, 4, &low_st);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

/* high (3): needs the lock at tick 1, for 1 ms. */
static void high_task(void *arg)
{
	(void)arg;
	sleep_until(base + pdMS_TO_TICKS(1));
	use_shared(lock, 1, &high_st);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

/* mid (2): wakes at tick 2 and computes for 10 ms. It never touches the lock. */
static void mid_task(void *arg)
{
	(void)arg;
	sleep_until(base + pdMS_TO_TICKS(2));
	work_ms(10);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

static void chart_row(const char *label, void *task)
{
	uart_puts(label);
	for (TickType_t t = 0; t < CHART_TICKS; t++)
		uart_putc(trace_task_at(base + t) == task ? '#' : '.');
	uart_puts("\n");
}

static void run(const char *title, enum lock_kind kind)
{
	int done = 0;

	uart_puts(title);
	lock = lock_create(kind);
	base = xTaskGetTickCount() + 2;
	trace_reset();
	xTaskCreate(low_task, "low", configMINIMAL_STACK_SIZE, NULL, 1, &low);
	xTaskCreate(mid_task, "mid", configMINIMAL_STACK_SIZE, NULL, 2, &mid);
	xTaskCreate(high_task, "high", configMINIMAL_STACK_SIZE, NULL, 3, &high);

	while (done < 3 && ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(200)))
		done++;

	uart_puts("tick        0         1\n");
	uart_puts("            01234567890123456789\n");
	chart_row("high  (3)   ", high);
	chart_row("mid   (2)   ", mid);
	chart_row("low   (1)   ", low);
	if (done < 3) {
		uart_puts("stuck: a task is still waiting for the lock after 200 ms\n");
		semihost_exit(1);
	}
	uart_puts("high waited ");
	uart_putdec(high_st.waited);
	uart_puts(" ms for the lock; low gave it back at priority ");
	uart_putdec(low_st.prio_before_release);
	uart_puts("\n\n");

	vTaskDelete(high);
	vTaskDelete(mid);
	vTaskDelete(low);
	if (lock)
		vSemaphoreDelete(lock);
}

static void runner_task(void *arg)
{
	(void)arg;
	run("1) binary semaphore\n", LOCK_BINARY_SEMAPHORE);
	run("2) mutex\n", LOCK_MUTEX);
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 3.1: priority inversion (low holds the lock high needs; mid runs in between)\n\n");
	xTaskCreate(runner_task, "runner", configMINIMAL_STACK_SIZE * 2, NULL, 4, &runner);
	vTaskStartScheduler();
	return 1;
}
