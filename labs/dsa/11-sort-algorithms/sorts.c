#include <string.h>

#include "sorts.h"

/*
 * TODO (Lab 6.1). Elements are `size` bytes: element i starts at (char *)base + i * size.
 * Move them with swap_bytes() or memcpy(); never assume they are ints.
 *
 * isort: for i = 1 .. n-1, swap element j = i leftwards while element j-1 is STRICTLY
 *        greater (cmp > 0). Stopping on equal keeps the sort stable.
 *
 * msort: bottom-up merge sort. For width w = 1, 2, 4, ... < n, merge every pair of runs
 *        [lo, lo+w) and [lo+w, lo+2w) (clamped to n) from src into dst, then swap the
 *        roles of src and dst. buf (n * size bytes) is the other array. On a tie take the
 *        element from the LEFT run. At the end, copy back to base if the result is in buf.
 *
 * hsort: build a MAX-heap in place (sift down i = n/2-1 .. 0), then repeatedly swap the
 *        root with the last element of the heap, shrink the heap by one and sift the root
 *        down. Careful: i is size_t, so "for (i = n/2 - 1; i >= 0; i--)" never ends.
 */

void isort(void *base, size_t n, size_t size, cmp_fn cmp)
{
	(void)base;
	(void)n;
	(void)size;
	(void)cmp;
}

void msort(void *base, size_t n, size_t size, cmp_fn cmp, void *buf)
{
	(void)base;
	(void)n;
	(void)size;
	(void)cmp;
	(void)buf;
}

void hsort(void *base, size_t n, size_t size, cmp_fn cmp)
{
	(void)base;
	(void)n;
	(void)size;
	(void)cmp;
}
