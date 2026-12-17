#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "report.h"

/*
 * TODO (Lab 1.2). Print every task, like this (the lab page shows the full output):
 *
 *   "  task        state  prio  stack\n"
 *   "  " + name padded to 12 (print_padded) + state letter + 6 spaces + priority
 *        + 5 spaces + "ok" or "LOW" + "\n"
 *
 * 1. uxTaskGetSystemState(array, REPORT_MAX_TASKS, NULL) fills a TaskStatus_t per task
 *    and returns how many. Make the array static.
 * 2. Sort: higher uxCurrentPriority first; equal priorities by strcmp of pcTaskName.
 * 3. State letters: eRunning X, eReady R, eBlocked B, eSuspended S, eDeleted D.
 * 4. Stack: "LOW" if usStackHighWaterMark (free words at the worst point so far)
 *    is below STACK_LOW_WORDS, otherwise "ok".
 */
void task_report(void)
{
}
