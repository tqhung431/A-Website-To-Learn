/* main.c — Lab 3.2 (given): two tellers and an auditor share four accounts. */
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "bank.h"
#include "mps2.h"
#include "work.h"

#define TRANSFERS 40 /* per teller */

struct account acct[N_ACCOUNTS];

enum { TELLER_A, TELLER_B, AUDITOR, N_WORKERS };
static TaskHandle_t worker[N_WORKERS];
static int waiting_for[N_WORKERS] = { -1, -1, -1 };
static volatile uint32_t progress; /* transfers finished, by both tellers */
static uint32_t done[N_WORKERS], refused[N_WORKERS], bad_audits;
static TaskHandle_t director;

static int worker_index(TaskHandle_t t)
{
	for (int w = 0; w < N_WORKERS; w++)
		if (worker[w] == t)
			return w;
	return -1;
}

void acct_lock(int i)
{
	int w = worker_index(xTaskGetCurrentTaskHandle());

	if (w >= 0)
		waiting_for[w] = i;
	xSemaphoreTake(acct[i].lock, portMAX_DELAY);
	if (w >= 0)
		waiting_for[w] = -1;
	work_ms(1); /* read the ledger while holding the lock */
}

void acct_unlock(int i)
{
	xSemaphoreGive(acct[i].lock);
}

/* Teller A walks the accounts upwards, teller B downwards. */
static void teller_task(void *arg)
{
	int w = (int)(uintptr_t)arg;

	for (int i = 0; i < TRANSFERS; i++) {
		int a = i % N_ACCOUNTS, b = (i + 1) % N_ACCOUNTS;
		int32_t amount = w == TELLER_A ? 10 + (i * 7) % 30 : 5 + (i * 11) % 40;
		bool ok = w == TELLER_A ? transfer(a, b, amount) : transfer(b, a, amount);

		done[w]++;
		if (!ok)
			refused[w]++;
		progress++;
	}
	xTaskNotifyGive(director);
	vTaskSuspend(NULL);
}

static void auditor_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(15));
		if (audit() != TOTAL)
			bad_audits++;
		done[AUDITOR]++;
	}
}

static void report_deadlock(void)
{
	static const char *const names[N_WORKERS] = { "teller_a", "teller_b", "auditor " };

	uart_puts("DEADLOCK: no transfer finished for 50 ms\n");
	for (int w = 0; w < N_WORKERS; w++) {
		uart_puts("  ");
		uart_puts(names[w]);
		uart_puts("  holds");
		int held = 0;

		for (int i = 0; i < N_ACCOUNTS; i++) {
			if (xSemaphoreGetMutexHolder(acct[i].lock) == worker[w]) {
				uart_puts(" acct");
				uart_putdec((uint32_t)i);
				held++;
			}
		}
		if (!held)
			uart_puts(" nothing");
		if (waiting_for[w] >= 0) {
			uart_puts(", waits for acct");
			uart_putdec((uint32_t)waiting_for[w]);
		}
		uart_puts("\n");
	}
}

static void director_task(void *arg)
{
	int finished = 0;
	uint32_t seen = 0;

	(void)arg;
	while (finished < 2) {
		if (ulTaskNotifyTake(pdFALSE, pdMS_TO_TICKS(50))) {
			finished++;
		} else if (progress == seen) {
			report_deadlock();
			semihost_exit(1);
		}
		seen = progress;
	}
	vTaskSuspend(worker[AUDITOR]);

	for (int w = TELLER_A; w <= TELLER_B; w++) {
		uart_puts(w == TELLER_A ? "teller_a: " : "teller_b: ");
		uart_putdec(done[w]);
		uart_puts(" transfers, ");
		uart_putdec(refused[w]);
		uart_puts(" refused\n");
	}
	uart_puts("auditor:  ");
	uart_putdec(done[AUDITOR]);
	uart_puts(" audits, ");
	uart_putdec(bad_audits);
	uart_puts(" with a total other than 400\n");
	uart_puts("final audit: ");
	uart_putdec((uint32_t)audit());
	uart_puts(" =");
	for (int i = 0; i < N_ACCOUNTS; i++) {
		uart_puts(" ");
		uart_putdec((uint32_t)acct[i].balance);
	}
	uart_puts("\n");
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	work_calibrate();
	uart_puts("Lab 3.2: four accounts, two tellers, one auditor\n");
	for (int i = 0; i < N_ACCOUNTS; i++) {
		acct[i].balance = TOTAL / N_ACCOUNTS;
		acct[i].lock = xSemaphoreCreateMutex();
	}
	xTaskCreate(director_task, "director", configMINIMAL_STACK_SIZE, NULL, 4, &director);
	xTaskCreate(auditor_task, "auditor", configMINIMAL_STACK_SIZE, NULL, 2, &worker[AUDITOR]);
	xTaskCreate(teller_task, "teller_a", configMINIMAL_STACK_SIZE, (void *)TELLER_A, 2, &worker[TELLER_A]);
	xTaskCreate(teller_task, "teller_b", configMINIMAL_STACK_SIZE, (void *)TELLER_B, 2, &worker[TELLER_B]);
	vTaskStartScheduler();
	return 1;
}
