#include "FreeRTOS.h"
#include "timers.h"

#include "app.h"

/*
 * TODO (Lab 5.1). Three timers, created in timers_start() with xTimerCreate:
 *
 * - debounce: one-shot, DEBOUNCE_MS. Not started here. button_changed_from_isr()
 *   restarts it with xTimerResetFromISR (then portYIELD_FROM_ISR). Its callback reads
 *   button_level; if it differs from the last stable level, remember it and
 *   log_event("button pressed") or log_event("button released").
 * - heartbeat: auto-reload, HEARTBEAT_MS, started here; its callback does heartbeats++.
 * - watchdog: one-shot, WATCHDOG_MS, started here; watchdog_kick() restarts it with
 *   xTimerReset(watchdog, 0). Its callback logs "watchdog: worker missed its deadline".
 *
 * Callbacks run in the timer service task: never block in them.
 */
void timers_start(void)
{
}

void button_changed_from_isr(void)
{
}

void watchdog_kick(void)
{
}
