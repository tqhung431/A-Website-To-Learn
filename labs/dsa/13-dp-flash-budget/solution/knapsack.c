#include <string.h>

#include "knapsack.h"

uint32_t knapsack(const struct feature *f, size_t n, uint32_t budget, uint32_t *dp,
		  uint8_t *keep, bool *chosen)
{
	size_t row = ((size_t)budget + 1 + 7) / 8;
	uint32_t w = budget;

	memset(dp, 0, ((size_t)budget + 1) * sizeof(*dp));
	memset(keep, 0, n * row);
	/* dp[c] = best value using the features seen so far with capacity c. */
	for (size_t i = 0; i < n; i++) {
		/* Go DOWN so that dp[c - kib] still holds the value WITHOUT feature i:
		 * going up would let one feature be taken twice. */
		for (uint32_t c = budget; c >= f[i].kib; c--) {
			uint32_t with = dp[c - f[i].kib] + f[i].value;

			if (with > dp[c]) {
				dp[c] = with;
				keep[i * row + c / 8] |= (uint8_t)(1u << (c % 8));
			}
			if (c == 0)
				break; /* kib == 0: avoid wrapping c below 0 */
		}
	}
	/* Walk back from the last feature: if feature i improved capacity w, it is in. */
	for (size_t i = n; i-- > 0;) {
		chosen[i] = keep[i * row + w / 8] & (1u << (w % 8));
		if (chosen[i])
			w -= f[i].kib;
	}
	return dp[budget];
}
