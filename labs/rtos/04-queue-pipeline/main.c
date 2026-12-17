/* main.c — Lab 2.1 (given): run the same producer and consumer in four setups. */
#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "mps2.h"
#include "pipeline.h"
#include "work.h"

struct setup {
	const char *name;
	UBaseType_t producer_prio, consumer_prio;
	UBaseType_t length;       /* queue length, in samples */
	TickType_t send_timeout;
};

static const struct setup setups[] = {
	{ "A consumer above", 2, 3, 10, 0 },
	{ "B consumer below", 3, 2, 10, 0 },
	{ "C short queue",    3, 2,  4, 0 },
	{ "D short + wait",   3, 2,  4, portMAX_DELAY },
};

static TaskHandle_t runner;
static QueueHandle_t queue;
static struct stats stats;
static TickType_t send_timeout;

static void print_padded(const char *s, int width)
{
	int n = (int)strlen(s);

	uart_puts(s);
	while (n++ < width)
		uart_putc(' ');
}

static void print_num(uint32_t v, int width)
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

/* Each side tells the runner it is done, then waits to be deleted. */
static void producer_task(void *arg)
{
	(void)arg;
	producer_run(queue, send_timeout, &stats);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

static void consumer_task(void *arg)
{
	(void)arg;
	consumer_run(queue, &stats);
	xTaskNotifyGive(runner);
	vTaskSuspend(NULL);
}

static void runner_task(void *arg)
{
	(void)arg;
	uart_puts("setup                  p/c  len  wait  sent  dropped  lost  depth  latency\n");
	for (size_t i = 0; i < sizeof(setups) / sizeof(setups[0]); i++) {
		const struct setup *s = &setups[i];
		TaskHandle_t prod, cons;

		memset(&stats, 0, sizeof(stats));
		send_timeout = s->send_timeout;
		queue = xQueueCreate(s->length, sizeof(struct sample));
		xTaskCreate(consumer_task, "consumer", configMINIMAL_STACK_SIZE, NULL, s->consumer_prio, &cons);
		xTaskCreate(producer_task, "producer", configMINIMAL_STACK_SIZE, NULL, s->producer_prio, &prod);

		ulTaskNotifyTake(pdFALSE, portMAX_DELAY); /* one side done */
		ulTaskNotifyTake(pdFALSE, portMAX_DELAY); /* the other side done */
		vTaskDelete(prod);
		vTaskDelete(cons);
		vQueueDelete(queue);

		print_padded(s->name, 20);
		print_num(s->producer_prio, 4);
		uart_puts("/");
		uart_putdec(s->consumer_prio);
		print_num(s->length, 5);
		uart_puts(s->send_timeout ? "   max" : "     0");
		print_num(stats.sent, 6);
		print_num(stats.dropped, 9);
		print_num(stats.lost, 6);
		print_num(stats.max_depth, 7);
		print_num(stats.max_latency, 6);
		uart_puts(" ms");
		if (stats.received != stats.sent)
			uart_puts("  (received != sent)");
		uart_puts("\n");
	}
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 2.1: one queue, four setups (3 bursts of 8 samples, 1 ms of work each)\n");
	xTaskCreate(runner_task, "runner", configMINIMAL_STACK_SIZE * 2, NULL, 4, &runner);
	vTaskStartScheduler();
	return 1;
}
