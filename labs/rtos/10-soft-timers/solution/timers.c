#include "FreeRTOS.h"
#include "timers.h"

#include "app.h"

static TimerHandle_t debounce, heartbeat, watchdog;
static int stable_level;

static void debounce_cb(TimerHandle_t t)
{
	int level = button_level;

	(void)t;
	if (level != stable_level) {
		stable_level = level;
		log_event(level ? "button pressed" : "button released");
	}
}

static void heartbeat_cb(TimerHandle_t t)
{
	(void)t;
	heartbeats++;
}

static void watchdog_cb(TimerHandle_t t)
{
	(void)t;
	log_event("watchdog: worker missed its deadline");
}

void timers_start(void)
{
	debounce = xTimerCreate("debounce", pdMS_TO_TICKS(DEBOUNCE_MS), pdFALSE, NULL, debounce_cb);
	heartbeat = xTimerCreate("heartbeat", pdMS_TO_TICKS(HEARTBEAT_MS), pdTRUE, NULL, heartbeat_cb);
	watchdog = xTimerCreate("watchdog", pdMS_TO_TICKS(WATCHDOG_MS), pdFALSE, NULL, watchdog_cb);
	xTimerStart(heartbeat, 0);
	xTimerStart(watchdog, 0);
}

/* Every edge pushes the deadline back: the callback runs DEBOUNCE_MS after the LAST edge. */
void button_changed_from_isr(void)
{
	BaseType_t woken = pdFALSE;

	xTimerResetFromISR(debounce, &woken);
	portYIELD_FROM_ISR(woken);
}

void watchdog_kick(void)
{
	xTimerReset(watchdog, 0);
}
