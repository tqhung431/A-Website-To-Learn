/* main.c — Lab 8.1 (given): analyse four task sets, then run each and measure. */
#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "rta.h"
#include "work.h"

#define N 3
#define RUN_MS 60 /* three hyperperiods of 20 ms */
#define LL_BOUND_3 779 /* Liu & Layland: 3 * (2^(1/3) - 1) = 0.7798 */

struct scenario {
	const char *what;
	struct rt_task set[N]; /* priority order: [0] highest */
};

static const struct scenario scenarios[] = {
	{ "A: rate monotonic", { { "t1", 5, 1, 5 }, { "t2", 10, 3, 10 }, { "t3", 20, 4, 20 } } },
	{ "B: t3 does 9 ms", { { "t1", 5, 1, 5 }, { "t2", 10, 3, 10 }, { "t3", 20, 9, 20 } } },
	{ "C: t3 does 11 ms", { { "t1", 5, 1, 5 }, { "t2", 10, 3, 10 }, { "t3", 20, 11, 20 } } },
	{ "D: set B, t3 given the highest priority",
	  { { "t3", 20, 9, 20 }, { "t2", 10, 3, 10 }, { "t1", 5, 1, 5 } } },
};

struct result {
	uint32_t worst_us;
	uint32_t jobs, misses;
};

static struct result res[N];
static const struct rt_task *cur_set;
static TickType_t t0;
static TaskHandle_t main_handle;
static volatile int running;

/* Microseconds since the scheduler started: the tick count plus SysTick's progress. */
static uint32_t now_us(void)
{
	uint32_t t, cvr;

	taskENTER_CRITICAL();
	t = xTaskGetTickCount();
	cvr = SYST_CVR;
	if (SCB_ICSR & ICSR_PENDSTSET) { /* SysTick wrapped, its tick not counted yet */
		t++;
		cvr = SYST_CVR;
	}
	taskEXIT_CRITICAL();
	return t * 1000 + (SYST_RVR - cvr) / (configCPU_CLOCK_HZ / 1000000);
}

static void sleep_until(TickType_t t)
{
	TickType_t now = xTaskGetTickCount();

	if ((int32_t)(t - now) > 0)
		vTaskDelay(t - now);
}

static void periodic(void *arg)
{
	int i = (int)(intptr_t)arg;
	const struct rt_task *me = &cur_set[i];
	TickType_t release = t0;

	while ((int32_t)(release - (t0 + RUN_MS)) < 0) {
		uint32_t resp;

		sleep_until(release); /* if the last job overran, start at once: it is late */
		work_ms(me->wcet);
		resp = now_us() - release * 1000;
		if (resp > res[i].worst_us)
			res[i].worst_us = resp;
		if (resp > me->deadline * 1000)
			res[i].misses++;
		res[i].jobs++;
		release += me->period;
	}
	running--;
	if (!running)
		xTaskNotifyGive(main_handle);
	vTaskSuspend(NULL);
}

/* Right-align s in width columns. */
static void field(const char *s, int width)
{
	int n = (int)__builtin_strlen(s);

	for (int i = n; i < width; i++)
		uart_putc(' ');
	uart_puts(s);
}

static const char *num(uint32_t v, char *buf) /* decimal, into a buffer of 12 */
{
	char *p = buf + 11;

	*p = 0;
	do {
		*--p = (char)('0' + v % 10);
		v /= 10;
	} while (v);
	return p;
}

static void run(const struct scenario *sc)
{
	TaskHandle_t h[N];
	uint32_t u = utilization_permille(sc->set, N);

	uart_puts(sc->what);
	uart_puts(": U = ");
	uart_putdec(u);
	uart_puts(" per mille");
	if (u <= LL_BOUND_3)
		uart_puts(" <= 779, the Liu & Layland bound: schedulable for sure\n");
	else if (u <= 1000)
		uart_puts(" > 779: the bound cannot tell, ask RTA\n");
	else
		uart_puts(" > 1000: cannot be schedulable\n");

	cur_set = sc->set;
	for (int i = 0; i < N; i++)
		res[i] = (struct result){ 0 };
	running = N;
	t0 = xTaskGetTickCount() + 2;
	for (int i = 0; i < N; i++)
		xTaskCreate(periodic, sc->set[i].name, configMINIMAL_STACK_SIZE, (void *)(intptr_t)i,
			    (UBaseType_t)(N - i), &h[i]); /* priorities 3, 2, 1 */
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	for (int i = 0; i < N; i++)
		vTaskDelete(h[i]);

	uart_puts("  task   T   C   D   R by RTA   R measured   late\n");
	for (int i = 0; i < N; i++) {
		const struct rt_task *t = &sc->set[i];
		uint32_t r = response_time(sc->set, i);
		char b[12];

		uart_puts("  ");
		uart_puts(t->name);
		field(num(t->period, b), 6);
		field(num(t->wcet, b), 4);
		field(num(t->deadline, b), 4);
		field(r ? num(r, b) : "miss", 11);
		field(num(res[i].worst_us / 1000, b), 13); /* whole ms: the rest is kernel overhead */
		uart_puts("   ");
		uart_putdec(res[i].misses);
		uart_puts(" of ");
		uart_putdec(res[i].jobs);
		uart_puts("\n");
	}
}

static void main_task(void *arg)
{
	(void)arg;
	for (unsigned s = 0; s < sizeof scenarios / sizeof scenarios[0]; s++)
		run(&scenarios[s]);
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 8.1: response-time analysis, then the real thing\n");
	work_calibrate();
	xTaskCreate(main_task, "main", configMINIMAL_STACK_SIZE * 2, NULL, 4, &main_handle);
	vTaskStartScheduler();
	return 1;
}
