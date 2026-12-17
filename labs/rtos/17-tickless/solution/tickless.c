#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "tickless.h"

struct tickless_stats tickless_stats;

void vPortSuppressTicksAndSleep(TickType_t idle)
{
	uint32_t left, sleep_cycles, remaining, fired, ticks;

	if (idle > MAX_IDLE_TICKS)
		idle = MAX_IDLE_TICKS;

	__asm__ volatile("cpsid i" ::: "memory"); /* interrupts still wake WFI, but wait to run */
	if (eTaskConfirmSleepModeStatus() == eAbortSleep || (SCB_ICSR & ICSR_PENDSTSET)) {
		__asm__ volatile("cpsie i" ::: "memory"); /* a task got ready, or a tick is due */
		return;
	}

	/* Stop the tick. `left` cycles of the current tick period remain. */
	SYST_CSR = 0x4;
	left = SYST_CVR;

	/* Wake at the tick boundary where the first blocked task is due. */
	sleep_cycles = left + (idle - 1) * CYCLES_PER_TICK;
	TIMER_CTRL(TIMER1_BASE) = 0;
	TIMER_INTCLR(TIMER1_BASE) = 1;
	TIMER_RELOAD(TIMER1_BASE) = sleep_cycles;
	TIMER_VALUE(TIMER1_BASE) = sleep_cycles;
	TIMER_CTRL(TIMER1_BASE) = TIMER_CTRL_EN | TIMER_CTRL_IRQEN;

	cpu_sleep(); /* wfi, on real hardware (tickless.h) */

	fired = TIMER_INTCLR(TIMER1_BASE) & 1; /* read first: the timer reloads after 0 */
	remaining = TIMER_VALUE(TIMER1_BASE);
	TIMER_CTRL(TIMER1_BASE) = 0;

	tickless_stats.sleeps++;
	if (fired) {
		/* Exactly on the boundary: every expected tick has passed. */
		tickless_stats.by_timer++;
		ticks = idle;
		SYST_RVR = CYCLES_PER_TICK - 1;
	} else {
		/* Another interrupt woke us: count whole ticks, keep the partial one. */
		uint32_t since_tick = (CYCLES_PER_TICK - left) + (sleep_cycles - remaining);

		ticks = since_tick / CYCLES_PER_TICK;
		SYST_RVR = CYCLES_PER_TICK - since_tick % CYCLES_PER_TICK - 1;
	}
	SYST_CVR = 0;
	SYST_CSR = 0x7;                 /* restart: the first period ends on a tick boundary ... */
	while (SYST_CVR == 0)           /* (wait until the counter has taken that first period) */
		;
	SYST_RVR = CYCLES_PER_TICK - 1; /* ... and every later one is a full tick */

	vTaskStepTick(ticks);
	tickless_stats.ticks_slept += ticks;
	__asm__ volatile("cpsie i" ::: "memory"); /* the interrupt that woke us runs now */
}
