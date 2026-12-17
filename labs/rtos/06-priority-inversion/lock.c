#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "lock.h"
#include "work.h"

/*
 * TODO (Lab 3.1, step 2). Create the lock:
 * - LOCK_BINARY_SEMAPHORE: xSemaphoreCreateBinary(). It starts EMPTY (taken):
 *   give it once so that the first xSemaphoreTake succeeds.
 * - LOCK_MUTEX: xSemaphoreCreateMutex(). It starts available.
 */
SemaphoreHandle_t lock_create(enum lock_kind kind)
{
	(void)kind;
	return NULL;
}

/*
 * TODO (Lab 3.1, step 3). Use the shared resource:
 * 1. take the lock (portMAX_DELAY); st->waited = ticks spent in that call;
 * 2. work_ms(hold_ms) while holding it;
 * 3. st->prio_before_release = uxTaskPriorityGet(NULL);
 * 4. give the lock back.
 * For now it works without the lock, so nobody ever waits.
 */
void use_shared(SemaphoreHandle_t lock, unsigned hold_ms, struct use_stats *st)
{
	(void)lock;
	st->waited = 0;
	work_ms(hold_ms);
	st->prio_before_release = uxTaskPriorityGet(NULL);
}
