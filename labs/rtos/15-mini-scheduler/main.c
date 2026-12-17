/* main.c — Lab 7.2 (given): five tasks, and a timeline of who ran in each tick. */
#include "kernel.h"
#include "mps2.h"

#define WORDS 256
#define TICKS 30

uint32_t timeline_start;
static struct tcb h, m1, m2, l;
static uint32_t st_h[WORDS], st_m1[WORDS], st_m2[WORDS], st_l[WORDS] __attribute__((aligned(8)));

static uint32_t now(void) /* ticks since the start of the timeline */
{
	return ticks - timeline_start;
}

static void high(void *arg) /* priority 3: a short job every 5 ticks */
{
	(void)arg;
	for (;;)
		sleep(5);
}

static void medium(void *arg) /* priority 2, two of them: busy, a 10-tick break, busy */
{
	(void)arg;
	while (now() < 10)
		;
	sleep(10);
	while (now() < 25)
		;
	suspend_self();
}

static void low(void *arg) /* priority 1: busy until tick 28, if it ever gets the CPU */
{
	(void)arg;
	while (now() < 28)
		;
	suspend_self();
}

static void row(const struct tcb *t)
{
	uart_puts("  ");
	uart_puts(t->name);
	uart_puts(" (");
	uart_putdec(t->prio);
	uart_puts(")");
	for (int i = 0; i < 8 - (int)__builtin_strlen(t->name); i++)
		uart_putc(' ');
	for (int k = 0; k < TICKS; k++)
		uart_putc(t->ran & (1u << k) ? '#' : '.');
	uart_puts("\n");
}

struct tcb *idle_tcb(void); /* kernel.c */

void tick_hook(uint32_t k)
{
	if (k < TICKS)
		return;
	uart_puts("tick          0         1         2\n");
	uart_puts("              012345678901234567890123456789\n");
	row(&h);
	row(&m1);
	row(&m2);
	row(&l);
	row(idle_tcb());
	semihost_exit(0);
}

int main(void)
{
	uart_init();
	uart_puts("Lab 7.2: a priority scheduler with a ready bitmap and a delay list\n");
	ticks = 0xfffffff0u; /* the counter wraps 16 ticks into the timeline */
	timeline_start = ticks;
	uart_puts("tick counter starts at ");
	uart_puthex(ticks);
	uart_puts(", wraps to 0 at tick 16\n");
	task_create(&h, "H", 3, high, st_h, WORDS);
	task_create(&m1, "M1", 2, medium, st_m1, WORDS);
	task_create(&m2, "M2", 2, medium, st_m2, WORDS);
	task_create(&l, "L", 1, low, st_l, WORDS);
	kernel_start();
}
