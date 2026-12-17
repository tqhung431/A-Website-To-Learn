#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "deferred.h"

/*
 * TODO (Lab 4.2, step 2). Create a binary semaphore and a counting semaphore (max 32,
 * initial 0). Then set the IRQ priority (EVENT_IRQ_PRIORITY << (8 - configPRIO_BITS))
 * and enable EVENT_IRQn in the NVIC.
 */
void events_setup(void)
{
}

/*
 * TODO (Lab 4.2, step 3). Write void EVENT_IRQHandler(void): with
 * BaseType_t woken = pdFALSE, give the binary or the counting semaphore (FromISR), or
 * vTaskNotifyGiveFromISR(handler, &woken), depending on method. End with
 * portYIELD_FROM_ISR(woken).
 */

/*
 * TODO (Lab 4.2, step 4). Block (portMAX_DELAY) on the object the current method uses
 * and return the number of events to handle: 1, except for M_NOTIFY_ALL, where
 * ulTaskNotifyTake(pdTRUE, ...) returns how many were pending.
 */
uint32_t wait_events(void)
{
	vTaskDelay(portMAX_DELAY);
	return 0;
}
