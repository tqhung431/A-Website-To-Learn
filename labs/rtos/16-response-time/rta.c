#include "rta.h"

/* TODO (Lab 8.1, step 2): the sum of wcet * 1000 / period over the n tasks. */
uint32_t utilization_permille(const struct rt_task *set, int n)
{
	(void)set;
	(void)n;
	return 0;
}

/*
 * TODO (Lab 8.1, step 3). Iterate
 *
 *     R(k+1) = C_i + sum over j < i of ceil(R(k) / T_j) * C_j
 *
 * from R(0) = C_0 + ... + C_i until R stops changing (return it), or until R exceeds
 * the deadline D_i (return 0). ceil(a / b) for integers is (a + b - 1) / b.
 */
uint32_t response_time(const struct rt_task *set, int i)
{
	(void)set;
	(void)i;
	return 0;
}
