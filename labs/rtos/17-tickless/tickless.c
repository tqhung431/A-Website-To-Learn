#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "tickless.h"

struct tickless_stats tickless_stats;

/*
 * TODO (Lab 8.2). Until you write it, this returns at once: the idle task spins and
 * SysTick interrupts every 1 ms, as without tickless idle.
 *
 * 1. Clamp idle to MAX_IDLE_TICKS. cpsid i. If eTaskConfirmSleepModeStatus() says
 *    eAbortSleep, or a SysTick is already pending (SCB_ICSR & ICSR_PENDSTSET): cpsie i,
 *    return.
 * 2. Stop SysTick (SYST_CSR = 0x4); left = SYST_CVR, the cycles left in this tick.
 * 3. TIMER1 counts sleep_cycles = left + (idle - 1) * CYCLES_PER_TICK, interrupt enabled
 *    (CTRL 0, INTCLR 1, RELOAD and VALUE = sleep_cycles, CTRL = EN | IRQEN).
 * 4. cpu_sleep() (tickless.h).
 * 5. fired = TIMER_INTCLR(TIMER1_BASE) & 1 (read it first), remaining = TIMER_VALUE,
 *    stop TIMER1.
 * 6. fired: ticks = idle; next SysTick period is a full one.
 *    not fired: since_tick = (CYCLES_PER_TICK - left) + (sleep_cycles - remaining);
 *    ticks = since_tick / CYCLES_PER_TICK; first SysTick period = what is left of it.
 * 7. Restart SysTick (RVR = first period - 1, CVR = 0, CSR = 0x7, then RVR = full - 1),
 *    vTaskStepTick(ticks), update tickless_stats, cpsie i.
 */
void vPortSuppressTicksAndSleep(TickType_t idle)
{
	(void)idle;
}
