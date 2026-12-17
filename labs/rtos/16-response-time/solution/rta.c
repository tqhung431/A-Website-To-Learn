#include "rta.h"

uint32_t utilization_permille(const struct rt_task *set, int n)
{
	uint32_t u = 0;

	for (int i = 0; i < n; i++)
		u += set[i].wcet * 1000 / set[i].period;
	return u;
}

uint32_t response_time(const struct rt_task *set, int i)
{
	uint32_t r = 0, prev;

	for (int j = 0; j <= i; j++) /* a first guess no larger than the answer */
		r += set[j].wcet;
	do {
		if (r > set[i].deadline)
			return 0;
		prev = r;
		/* Own work, plus every job of a higher-priority task released within prev. */
		r = set[i].wcet;
		for (int j = 0; j < i; j++)
			r += (prev + set[j].period - 1) / set[j].period * set[j].wcet;
	} while (r != prev);
	return r;
}
