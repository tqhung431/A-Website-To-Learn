#include "search.h"

long linear_search(const int32_t *a, size_t n, int32_t key)
{
	for (size_t i = 0; i < n; i++)
		if (a[i] == key)
			return (long)i;
	return -1;
}

long binary_search(const int32_t *a, size_t n, int32_t key)
{
	/*
	 * TODO (Lab 0.1): implement binary search on the half-open range [lo, hi).
	 *  - Start with lo = 0, hi = n.
	 *  - Compute the middle as lo + (hi - lo) / 2, never (lo + hi) / 2.
	 *  - Loop while lo < hi; return -1 when the range is empty.
	 */
	(void)a;
	(void)n;
	(void)key;
	return -1;
}
