/* trace.c — Lab 3.1 (given): the solution of Lab 1.1, plus trace_reset(). */
#include "trace.h"

static struct {
	TickType_t tick;
	void *task;
} events[TRACE_MAX];
static size_t count;

void trace_switch_in(void *task)
{
	if (count == TRACE_MAX)
		return;
	events[count].tick = xTaskGetTickCount();
	events[count].task = task;
	count++;
}

void trace_reset(void)
{
	taskENTER_CRITICAL();
	count = 0;
	taskEXIT_CRITICAL();
}

void *trace_task_at(TickType_t t)
{
	size_t lo = 0, hi = count;

	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;

		if (events[mid].tick <= t)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo ? events[lo - 1].task : NULL;
}
