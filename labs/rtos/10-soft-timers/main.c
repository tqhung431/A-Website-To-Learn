/* main.c — Lab 5.1 (given): a bouncing button, a worker that hangs once, and a log. */
#include "FreeRTOS.h"
#include "task.h"

#include "app.h"
#include "mps2.h"

#define BUTTON_IRQn       30
#define BUTTON_IRQHandler IRQ30_Handler
#define RUN_MS            310
#define LOG_MAX           16

volatile int button_level;
volatile uint32_t heartbeats;

static struct {
	TickType_t tick;
	const char *what;
} log_buf[LOG_MAX];
static volatile uint32_t log_count;

void log_event(const char *what)
{
	UBaseType_t saved = taskENTER_CRITICAL_FROM_ISR(); /* safe from tasks, callbacks and ISRs */

	if (log_count < LOG_MAX) {
		log_buf[log_count].tick = xTaskGetTickCountFromISR();
		log_buf[log_count].what = what;
		log_count++;
	}
	taskEXIT_CRITICAL_FROM_ISR(saved);
}

/* The "GPIO" interrupt: fires on every edge of the button. */
void BUTTON_IRQHandler(void)
{
	button_changed_from_isr();
}

/* What the button does, edge by edge: a press and a release that bounce, then a glitch. */
static const struct {
	TickType_t at;
	int level;
} edges[] = {
	{ 20, 1 }, { 21, 0 }, { 23, 1 }, { 24, 0 }, { 25, 1 }, /* press, bouncing for 5 ms */
	{ 120, 0 }, { 122, 1 }, { 123, 0 },                    /* release, bouncing */
	{ 200, 1 }, { 202, 0 },                                /* a 2 ms glitch */
};

static void button_task(void *arg)
{
	(void)arg;
	for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
		vTaskDelay(edges[i].at - xTaskGetTickCount());
		button_level = edges[i].level;
		NVIC_STIR = BUTTON_IRQn;
	}
	vTaskSuspend(NULL);
}

/* Kicks the watchdog every 20 ms, but once gets stuck for 80 ms. */
static void worker_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (int i = 1;; i++) {
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(20));
		if (i == 7) {
			log_event("worker: stuck");
			vTaskDelay(pdMS_TO_TICKS(80));
			log_event("worker: running again");
			wake = xTaskGetTickCount();
		}
		watchdog_kick();
	}
}

static void report_task(void *arg)
{
	(void)arg;
	vTaskDelay(pdMS_TO_TICKS(RUN_MS));
	vTaskSuspendAll();
	for (uint32_t i = 0; i < log_count; i++) {
		uart_putdec(log_buf[i].tick);
		uart_puts(" ms  ");
		uart_puts(log_buf[i].what);
		uart_puts("\n");
	}
	uart_puts("heartbeats in ");
	uart_putdec(RUN_MS);
	uart_puts(" ms: ");
	uart_putdec(heartbeats);
	uart_puts("\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 5.1: debounce, heartbeat and watchdog with software timers\n");
	NVIC_IPR8(BUTTON_IRQn) = 6 << (8 - configPRIO_BITS);
	NVIC_ISER(0) = 1u << BUTTON_IRQn;

	timers_start();
	xTaskCreate(report_task, "report", configMINIMAL_STACK_SIZE, NULL, 3, NULL);
	xTaskCreate(button_task, "button", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
	xTaskCreate(worker_task, "worker", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	vTaskStartScheduler();
	return 1;
}
