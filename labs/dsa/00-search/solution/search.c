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
	size_t lo = 0, hi = n; /* invariant: if key is present, it is in [lo, hi) */

	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2; /* no overflow, unlike (lo + hi) / 2 */

		if (a[mid] == key)
			return (long)mid;
		if (a[mid] < key)
			lo = mid + 1;
		else
			hi = mid;
	}
	return -1;
}
