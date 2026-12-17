/* trace.h — Lab 3.1 (given): Lab 1.1's task-switch trace, plus trace_reset(). */
#ifndef TRACE_H
#define TRACE_H

#include <stddef.h>

#include "FreeRTOS.h"
#include "task.h"

#define TRACE_MAX 256

void trace_switch_in(void *task);  /* called by the kernel (lab_config.h) */
void trace_reset(void);            /* forget every event */
void *trace_task_at(TickType_t t); /* the task holding the CPU at the end of tick t */

#endif /* TRACE_H */
