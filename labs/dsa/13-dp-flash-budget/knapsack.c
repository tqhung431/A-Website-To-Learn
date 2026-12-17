#include <string.h>

#include "knapsack.h"

/*
 * TODO (Lab 7.1).
 *
 * dp[c] = best value with capacity c using the features processed so far; start at 0.
 * For each feature i, for c from budget DOWN to f[i].kib:
 *     if dp[c - kib] + value > dp[c]: update dp[c] and set bit c of row i in keep[]
 *     (row i starts at keep + i * row_bytes, row_bytes = (budget + 1 + 7) / 8).
 * Why down? dp[c - kib] must still be the value from BEFORE feature i.
 * Careful with c unsigned when kib == 0: "c >= 0" is always true.
 *
 * Reconstruct: w = budget; for i = n-1 down to 0: chosen[i] = bit w of row i;
 * if chosen, w -= kib. Return dp[budget].
 */

uint32_t knapsack(const struct feature *f, size_t n, uint32_t budget, uint32_t *dp,
		  uint8_t *keep, bool *chosen)
{
	(void)f;
	(void)budget;
	(void)dp;
	(void)keep;
	for (size_t i = 0; i < n; i++)
		chosen[i] = false;
	return 0;
}
