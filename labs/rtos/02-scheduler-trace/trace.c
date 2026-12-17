#include "trace.h"

/*
 * TODO (Lab 1.1).
 *
 * trace_switch_in: runs inside the scheduler with interrupts masked. Store
 *     { xTaskGetTickCount(), task } in a static array of TRACE_MAX events; when the
 *     array is full, count the event as dropped instead. No printing, no malloc.
 * trace_task_at: binary search for the last event with tick <= t (events are already in
 *     time order). Return its task, or NULL if there is none. Same shape as the
 *     search in DSA Lab 6.2.
 */

void trace_switch_in(void *task)
{
	(void)task;
}

size_t trace_count(void)
{
	return 0;
}

size_t trace_dropped(void)
{
	return 0;
}

void *trace_task_at(TickType_t t)
{
	(void)t;
	return NULL;
}
