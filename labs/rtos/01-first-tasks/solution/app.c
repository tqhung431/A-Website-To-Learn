#include "FreeRTOS.h"
#include "task.h"

#include "app.h"

static volatile uint32_t blinks; /* written by blink, read by report: one 32-bit word */

static void blink_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (;;) {
		/* Wake at 500, 1000, 1500 ms: the period does not grow by the 3 ms of work. */
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(500));
		log_event("blink", ++blinks);
		busy_ms(3); /* e.g. read a sensor */
	}
}

static void report_task(void *arg)
{
	TickType_t wake = xTaskGetTickCount();

	(void)arg;
	for (uint32_t n = 1;; n++) {
		xTaskDelayUntil(&wake, pdMS_TO_TICKS(1000));
		log_event("report: blinks so far", blinks);
		if (n == 3)
			finish();
	}
}

void app_start(void)
{
	/* Higher number = higher priority. report (2) runs before blink (1) when both are ready. */
	xTaskCreate(blink_task, "blink", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	xTaskCreate(report_task, "report", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
}
