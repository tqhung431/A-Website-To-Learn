/* kernel.c — Lab 7.2 (given): ticks, sleeping and the scheduler hook, around sched.c. */
#include "kernel.h"
#include "mps2.h"

struct tcb *volatile current;
volatile uint32_t ticks;

static struct tcb boot = { .name = "boot" };
static uint32_t boot_stack[64] __attribute__((aligned(8)));
static struct tcb idle;

struct tcb *idle_tcb(void)
{
	return &idle;
}
static uint32_t idle_stack[128] __attribute__((aligned(8)));

extern uint32_t timeline_start; /* main.c */

static void pend_switch(void)
{
	SCB_ICSR = ICSR_PENDSVSET;
}

void task_exit(void)
{
	uart_puts("a task returned\n");
	semihost_exit(1);
}

void task_create(struct tcb *t, const char *name, uint8_t prio, void (*fn)(void *),
		 uint32_t *stack, uint32_t words)
{
	t->name = name;
	t->prio = prio;
	t->sp = stack_init(stack + words, fn, t);
	ready_add(t);
}

void schedule(void)
{
	struct tcb *next = ready_highest();
	uint32_t k = ticks - timeline_start;

	if (!next)
		next = &idle; /* nothing ready (or sched.c not written yet) */
	if (k < 32)
		next->ran |= 1u << k;
	current = next;
}

void sleep(uint32_t n)
{
	__asm__ volatile("cpsid i" ::: "memory");
	ready_remove(current);
	delay_add(current, ticks + n);
	pend_switch();
	__asm__ volatile("cpsie i" ::: "memory"); /* PendSV runs here */
}

void suspend_self(void)
{
	__asm__ volatile("cpsid i" ::: "memory");
	ready_remove(current);
	pend_switch();
	__asm__ volatile("cpsie i" ::: "memory");
	for (;;) /* never woken up again */
		;
}

void tick_hook(uint32_t k); /* main.c: the timeline ends after a while */

void SysTick_Handler(void)
{
	struct tcb *t;

	ticks++;
	tick_hook(ticks - timeline_start);
	while ((t = delay_pop_due(ticks)) != NULL)
		ready_add(t);
	if (current != &boot)
		ready_rotate(current->prio); /* time slicing: the running task goes to the back */
	pend_switch(); /* every tick: let schedule() decide */
}

static void idle_task(void *arg)
{
	(void)arg;
	for (;;)
		;
}

void kernel_start(void)
{
	task_create(&idle, "idle", 0, idle_task, idle_stack, 128);
	SCB_SHPR3 |= 0xffu << 16 | 0xffu << 24; /* PendSV and SysTick: the lowest priority */
	current = &boot;
	SYST_RVR = MPS2_SYSCLK_HZ / 1000 - 1;
	SYST_CVR = 0;
	__asm__ volatile(
		"msr   psp, %0     \n"
		"movs  r0, #2      \n"
		"msr   control, r0 \n" /* thread mode uses PSP from now on */
		"isb               \n"
		"movs  r0, #7      \n"
		"str   r0, [%3]    \n" /* SYST_CSR: start SysTick ... */
		"str   %2, [%1]    \n" /* ... then PendSV: the first switch, boot never comes back */
		"1: b 1b           \n"
		:
		: "r"(boot_stack + 64), "r"(&SCB_ICSR), "r"(ICSR_PENDSVSET), "r"(&SYST_CSR)
		: "r0", "memory");
	__builtin_unreachable();
}
