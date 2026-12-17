#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "lock.h"
#include "work.h"

SemaphoreHandle_t lock_create(enum lock_kind kind)
{
	SemaphoreHandle_t s;

	if (kind == LOCK_MUTEX)
		return xSemaphoreCreateMutex();

	s = xSemaphoreCreateBinary(); /* created empty */
	xSemaphoreGive(s);            /* make it available */
	return s;
}

void use_shared(SemaphoreHandle_t lock, unsigned hold_ms, struct use_stats *st)
{
	TickType_t t0 = xTaskGetTickCount();

	xSemaphoreTake(lock, portMAX_DELAY);
	st->waited = xTaskGetTickCount() - t0;
	work_ms(hold_ms);
	st->prio_before_release = uxTaskPriorityGet(NULL);
	xSemaphoreGive(lock);
}
