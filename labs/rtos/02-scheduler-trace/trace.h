/* trace.h — Lab 1.1: record task switches, then ask who ran when. */
#ifndef TRACE_H
#define TRACE_H

#include <stddef.h>

#include "FreeRTOS.h"
#include "task.h"

#define TRACE_MAX 256 /* events kept; later ones are counted as dropped */

struct trace_event {
	TickType_t tick; /* xTaskGetTickCount() when the switch happened */
	void *task;      /* the task switched in (a TaskHandle_t) */
};

/* Called by the kernel (lab_config.h). Record one event, or count it as dropped. */
void trace_switch_in(void *task);

size_t trace_count(void);   /* events recorded */
size_t trace_dropped(void); /* events that did not fit */

/*
 * The task holding the CPU at the end of tick t: the task of the LAST recorded event
 * whose tick is <= t. NULL if every event is later than t. Events are recorded in time
 * order, so this is a binary search.
 */
void *trace_task_at(TickType_t t);

#endif /* TRACE_H */
