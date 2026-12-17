#include "trace.h"

static struct trace_event events[TRACE_MAX];
static size_t count, dropped;

void trace_switch_in(void *task)
{
	/* Inside the scheduler: a store and two increments, nothing that can block. */
	if (count == TRACE_MAX) {
		dropped++;
		return;
	}
	events[count].tick = xTaskGetTickCount();
	events[count].task = task;
	count++;
}

size_t trace_count(void)
{
	return count;
}

size_t trace_dropped(void)
{
	return dropped;
}

void *trace_task_at(TickType_t t)
{
	size_t lo = 0, hi = count;

	/* Find the first event with tick > t; the one before it is the answer. */
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;

		if (events[mid].tick <= t)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo ? events[lo - 1].task : NULL;
}
