/* main.c — Lab 5.2 (given): a boot that waits for three subsystems, then a barrier. */
#include "FreeRTOS.h"
#include "event_groups.h"
#include "task.h"

#include "mps2.h"
#include "sync.h"

EventGroupHandle_t boot_events, barrier_events;

static TaskHandle_t app;
static TickType_t t0;
static int network_fails;

static const struct {
	const char *name;
	EventBits_t bit;
	unsigned init_ms;
} subsystems[] = {
	{ "flash", READY_FLASH, 12 },
	{ "sensor", READY_SENSOR, 30 },
	{ "network", READY_NETWORK, 45 },
};

static void say(const char *what)
{
	uart_putdec(xTaskGetTickCount() - t0);
	uart_puts(" ms  ");
	uart_puts(what);
}

static void init_task(void *arg)
{
	int i = (int)(uintptr_t)arg;

	vTaskDelay(pdMS_TO_TICKS(subsystems[i].init_ms)); /* talk to the hardware */
	if (!(network_fails && subsystems[i].bit == READY_NETWORK))
		subsystem_ready(subsystems[i].bit);
	vTaskSuspend(NULL);
}

static void boot(const char *title)
{
	TaskHandle_t t[3];
	EventBits_t bits;

	uart_puts(title);
	xEventGroupClearBits(boot_events, READY_ALL);
	t0 = xTaskGetTickCount();
	for (int i = 0; i < 3; i++)
		xTaskCreate(init_task, subsystems[i].name, configMINIMAL_STACK_SIZE, (void *)(uintptr_t)i, 2, &t[i]);

	bits = wait_for_boot(pdMS_TO_TICKS(100));
	if (bits == READY_ALL) {
		say("all subsystems ready\n");
	} else {
		say("boot timeout, missing:");
		for (int i = 0; i < 3; i++)
			if (!(bits & subsystems[i].bit)) {
				uart_puts(" ");
				uart_puts(subsystems[i].name);
			}
		uart_puts(" -> start in degraded mode\n");
	}
	for (int i = 0; i < 3; i++)
		vTaskDelete(t[i]);
}

/* Part 2: three workers whose part of each round takes a different time. */
static const unsigned work_per_round[3] = { 2, 5, 3 };
static TickType_t arrived[3][3], left[3][3];

static void worker_task(void *arg)
{
	int w = (int)(uintptr_t)arg;

	for (int r = 0; r < 3; r++) {
		vTaskDelay(pdMS_TO_TICKS(work_per_round[w])); /* wait for its own I/O */
		arrived[r][w] = xTaskGetTickCount() - t0;
		barrier(WORKER_BIT(w));
		left[r][w] = xTaskGetTickCount() - t0;
	}
	xTaskNotifyGive(app);
	vTaskSuspend(NULL);
}

static void app_task(void *arg)
{
	TaskHandle_t t[3];
	int done = 0;

	(void)arg;
	boot("1) every subsystem comes up\n");
	network_fails = 1;
	boot("2) the network never comes up\n");

	uart_puts("3) barrier: three workers, 2, 5 and 3 ms per round\n");
	t0 = xTaskGetTickCount();
	for (int w = 0; w < 3; w++)
		xTaskCreate(worker_task, "worker", configMINIMAL_STACK_SIZE, (void *)(uintptr_t)w, 1, &t[w]);
	while (done < 3 && ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(200)))
		done++;
	if (done < 3)
		uart_puts("  stuck: a worker never left the barrier\n");
	for (int r = 0; r < 3; r++) {
		uart_puts("  round ");
		uart_putdec((uint32_t)r + 1);
		uart_puts(": arrived at");
		for (int w = 0; w < 3; w++) {
			uart_puts(" ");
			uart_putdec(arrived[r][w]);
		}
		uart_puts(" ms, left at");
		for (int w = 0; w < 3; w++) {
			uart_puts(" ");
			uart_putdec(left[r][w]);
		}
		uart_puts(" ms\n");
	}
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 5.2: event groups\n");
	boot_events = xEventGroupCreate();
	barrier_events = xEventGroupCreate();
	xTaskCreate(app_task, "app", configMINIMAL_STACK_SIZE * 2, NULL, 3, &app);
	vTaskStartScheduler();
	return 1;
}
