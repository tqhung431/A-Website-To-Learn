/* main.c — Lab 7.1 (given): three tasks, a 1 ms SysTick, and a PendSV that switches them. */
#include <stdint.h>

#include "kernel.h"
#include "mps2.h"

#define STACK_WORDS 256
#define SLICES      12  /* stop after 12 ticks of 1 ms */
#define MAX_SEEN    8

struct worker {
	struct tcb tcb;
	uint32_t stack[STACK_WORDS] __attribute__((aligned(8)));
	uint32_t pattern;             /* what this task keeps in r4-r11 */
	uint32_t seen[MAX_SEEN];      /* the ticks in which it ran */
	int n_seen;
	uint32_t checks, bad;
};

static struct worker w[3];
static struct tcb boot = { .name = "boot" };
static uint32_t boot_stack[64] __attribute__((aligned(8)));
struct tcb *volatile current;
static volatile uint32_t ticks;

void schedule(void)
{
	current = current->next;
}

void task_exit(void)
{
	uart_puts("a task returned\n");
	semihost_exit(1);
}

/*
 * Fill r4-r11 with pattern, pattern + 1, ... pattern + 7, spin `spins` times (a switch
 * will happen in the middle now and then), and check they still hold the same values.
 * Returns 0 if they did.
 */
__attribute__((naked, noinline)) static uint32_t regs_hold(uint32_t pattern __attribute__((unused)),
							 uint32_t spins __attribute__((unused)))
{
	__asm__ volatile(
		"push  {r4-r11}\n"
		"mov   r4, r0\n"
		"add   r5, r0, #1\n"
		"add   r6, r0, #2\n"
		"add   r7, r0, #3\n"
		"add   r8, r0, #4\n"
		"add   r9, r0, #5\n"
		"add   r10, r0, #6\n"
		"add   r11, r0, #7\n"
		"1: subs r1, r1, #1\n"
		"bne   1b\n"
		"movs  r2, #0\n"
		"cmp   r4, r0\n"   "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #1\n" "cmp r5, r3\n"  "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #2\n" "cmp r6, r3\n"  "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #3\n" "cmp r7, r3\n"  "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #4\n" "cmp r8, r3\n"  "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #5\n" "cmp r9, r3\n"  "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #6\n" "cmp r10, r3\n" "it ne\n" "movne r2, #1\n"
		"adds  r3, r0, #7\n" "cmp r11, r3\n" "it ne\n" "movne r2, #1\n"
		"mov   r0, r2\n"
		"pop   {r4-r11}\n"
		"bx    lr\n");
}

static void worker_task(void *arg)
{
	struct worker *me = arg;
	uint32_t last = ~0u;

	for (;;) {
		uint32_t t = ticks;

		if (t != last) {
			if (me->n_seen < MAX_SEEN)
				me->seen[me->n_seen++] = t;
			last = t;
		}
		me->bad += regs_hold(me->pattern, 200);
		me->checks++;
	}
}

static void report(void)
{
	uart_puts("slices of 1 ms, round robin:\n");
	for (int i = 0; i < 3; i++) {
		uart_puts("  ");
		uart_puts(w[i].tcb.name);
		uart_puts(" ran in ticks");
		for (int k = 0; k < w[i].n_seen; k++) {
			uart_puts(" ");
			uart_putdec(w[i].seen[k]);
		}
		uart_puts("\n");
	}
	uart_puts("r4-r11 kept across switches:");
	for (int i = 0; i < 3; i++) {
		uart_puts(" ");
		uart_puts(w[i].tcb.name);
		uart_puts(w[i].bad == 0 && w[i].checks > 100 ? " yes" : " NO");
	}
	uart_puts("\n");
	semihost_exit(0);
}

void SysTick_Handler(void)
{
	if (++ticks == SLICES)
		report();
	SCB_ICSR = ICSR_PENDSVSET; /* switch when no other exception is active */
}

static void probe(void *arg)
{
	(void)arg;
}

/* Check the frame stack_init builds, before trusting it with a real task. */
static void check_frame(void)
{
	static uint32_t st[32] __attribute__((aligned(8)));
	uint32_t *top = st + 32;
	uint32_t *sp = stack_init(top, probe, (void *)0x1234);
	uint32_t words = (uint32_t)(top - sp);

	uart_puts("initial frame: ");
	uart_putdec(words);
	uart_puts(" words");
	if (words == 16) {
		uart_puts(sp[8] == 0x1234 ? ", r0 = arg" : ", r0 WRONG");
		uart_puts(sp[13] == (uint32_t)task_exit ? ", lr = task_exit" : ", lr WRONG");
		uart_puts(sp[14] == ((uint32_t)probe & ~1u) ? ", pc = entry" : ", pc WRONG");
		uart_puts(sp[15] == 0x01000000u ? ", xpsr = 0x01000000" : ", xpsr WRONG");
	} else {
		uart_puts(" (16 expected)");
	}
	uart_puts("\n");
}

static void task_create(struct worker *t, const char *name, uint32_t pattern, struct tcb *next)
{
	t->tcb.name = name;
	t->tcb.next = next;
	t->pattern = pattern;
	t->tcb.sp = stack_init(t->stack + STACK_WORDS, worker_task, t);
}

static __attribute__((noreturn)) void kernel_start(struct tcb *first)
{
	SCB_SHPR3 |= 0xffu << 16 | 0xffu << 24; /* PendSV and SysTick: the lowest priority */
	boot.next = first;
	current = &boot; /* PendSV saves this context once and never comes back to it */
	SYST_RVR = MPS2_SYSCLK_HZ / 1000 - 1;
	SYST_CVR = 0;
	/*
	 * Thread mode now uses PSP (CONTROL.SPSEL). Start SysTick, then pend PendSV: it is taken
	 * at once, and boot never runs again. In the other order SysTick would never start.
	 */
	__asm__ volatile(
		"msr   psp, %0     \n"
		"movs  r0, #2      \n"
		"msr   control, r0 \n"
		"isb               \n"
		"movs  r0, #7      \n"
		"str   r0, [%3]    \n" /* SYST_CSR = enable | interrupt | CPU clock */
		"str   %2, [%1]    \n" /* SCB_ICSR = PENDSVSET: PendSV runs right here */
		"1: b 1b           \n"
		:
		: "r"(boot_stack + 64), "r"(&SCB_ICSR), "r"(ICSR_PENDSVSET), "r"(&SYST_CSR)
		: "r0", "memory");
	__builtin_unreachable();
}

int main(void)
{
	uart_init();
	uart_puts("Lab 7.1: a context switch by hand\n");
	check_frame();
	task_create(&w[0], "A", 0xa0000000u, &w[1].tcb);
	task_create(&w[1], "B", 0xb0000000u, &w[2].tcb);
	task_create(&w[2], "C", 0xc0000000u, &w[0].tcb);
	kernel_start(&w[0].tcb);
}
