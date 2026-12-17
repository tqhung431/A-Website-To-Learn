/* rta.h — Lab 8.1: response-time analysis for fixed-priority preemptive scheduling. */
#ifndef RTA_H
#define RTA_H

#include <stdint.h>

/* One periodic task. All three times in ms; deadline <= period. */
struct rt_task {
	const char *name;
	uint32_t period;   /* T: a new job every T ms */
	uint32_t wcet;     /* C: worst-case CPU time of one job */
	uint32_t deadline; /* D: each job must finish within D ms of its release */
};

/*
 * Yours (rta.c). A task set is an array in priority order: set[0] has the highest
 * priority, and task i is preempted by tasks 0 .. i-1 only.
 */

/* Sum of C/T over n tasks, in thousandths (rounded down per task). */
uint32_t utilization_permille(const struct rt_task *set, int n);

/* Worst-case response time of task i in ms, or 0 if it can exceed the deadline. */
uint32_t response_time(const struct rt_task *set, int i);

#endif /* RTA_H */
