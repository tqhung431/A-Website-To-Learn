#include "FreeRTOS.h"
#include "task.h"

#include "app.h"

/*
 * TODO (Lab 0.2). Two tasks; each is a function that never returns.
 *
 * blink  (priority 1): every 500 ms: log_event("blink", <how many blinks so far>),
 *                      then busy_ms(3) to stand for real work.
 * report (priority 2): every 1000 ms: log_event("report: blinks so far", <count>);
 *                      on its third report call finish().
 *
 * Use xTaskDelayUntil(&wake, pdMS_TO_TICKS(...)) with wake = xTaskGetTickCount() taken
 * once before the loop. Create both tasks in app_start() with xTaskCreate(),
 * stack configMINIMAL_STACK_SIZE. main() starts the scheduler afterwards.
 */

void app_start(void)
{
}
