#include <string.h>

#include "sorts.h"

#define AT(base, i, size) ((char *)(base) + (i) * (size))

void isort(void *base, size_t n, size_t size, cmp_fn cmp)
{
	for (size_t i = 1; i < n; i++)
		/* Swap the new element left while its left neighbour is STRICTLY greater:
		 * equal elements never pass each other, so the sort is stable. */
		for (size_t j = i; j > 0 && cmp(AT(base, j - 1, size), AT(base, j, size)) > 0; j--)
			swap_bytes(AT(base, j - 1, size), AT(base, j, size), size);
}

/* Merge the sorted runs [lo, mid) and [mid, hi) of src into dst. */
static void merge(const char *src, char *dst, size_t lo, size_t mid, size_t hi, size_t size,
		  cmp_fn cmp)
{
	size_t i = lo, j = mid, k = lo;

	while (i < mid && j < hi) {
		/* "<= 0" takes from the LEFT run on ties: that is what makes it stable. */
		if (cmp(src + i * size, src + j * size) <= 0)
			memcpy(dst + k++ * size, src + i++ * size, size);
		else
			memcpy(dst + k++ * size, src + j++ * size, size);
	}
	memcpy(dst + k * size, src + i * size, (mid - i) * size);
	k += mid - i;
	memcpy(dst + k * size, src + j * size, (hi - j) * size);
}

void msort(void *base, size_t n, size_t size, cmp_fn cmp, void *buf)
{
	char *src = base, *dst = buf;

	/* Bottom-up: merge runs of width 1, 2, 4, ... alternating between the two arrays.
	 * No recursion, so stack use is constant. */
	for (size_t w = 1; w < n; w *= 2) {
		char *t;

		for (size_t lo = 0; lo < n; lo += 2 * w) {
			size_t mid = lo + w < n ? lo + w : n;
			size_t hi = lo + 2 * w < n ? lo + 2 * w : n;

			merge(src, dst, lo, mid, hi, size, cmp);
		}
		t = src;
		src = dst;
		dst = t;
	}
	if (src != base)
		memcpy(base, src, n * size);
}

static void sift_down(char *base, size_t i, size_t n, size_t size, cmp_fn cmp)
{
	for (;;) {
		size_t c = 2 * i + 1;

		if (c >= n)
			return;
		if (c + 1 < n && cmp(base + c * size, base + (c + 1) * size) < 0)
			c++; /* the larger child: this is a MAX-heap */
		if (cmp(base + i * size, base + c * size) >= 0)
			return;
		swap_bytes(base + i * size, base + c * size, size);
		i = c;
	}
}

void hsort(void *base, size_t n, size_t size, cmp_fn cmp)
{
	if (n < 2)
		return;
	/* Build a max-heap bottom-up in O(n): sift down every parent, last one first. */
	for (size_t i = n / 2; i-- > 0;)
		sift_down(base, i, n, size, cmp);
	/* Move the maximum to the end, shrink the heap, repair the root. */
	for (size_t end = n - 1; end > 0; end--) {
		swap_bytes(base, AT(base, end, size), size);
		sift_down(base, 0, end, size, cmp);
	}
}
