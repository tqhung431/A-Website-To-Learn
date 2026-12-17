/*
 * bench.c — measure how the running time grows when n doubles.
 * Built without sanitizers and with -O2 (see `make bench`).
 */
#define _POSIX_C_SOURCE 199309L /* clock_gettime() under -std=c11 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "search.h"

static double now_s(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(void)
{
	enum { QUERIES = 2000 };
	volatile long sink = 0; /* keeps the compiler from deleting the loops */

	printf("%10s %14s %14s\n", "n", "linear (us)", "binary (us)");
	for (size_t n = 1u << 16; n <= 1u << 21; n <<= 1) {
		int32_t *a = malloc(n * sizeof(*a));

		if (!a)
			return 1;
		for (size_t i = 0; i < n; i++)
			a[i] = (int32_t)(2 * i); /* sorted, only even numbers */

		double t0 = now_s();
		for (int q = 0; q < QUERIES; q++)
			sink += linear_search(a, n, (int32_t)(2 * n - 1)); /* worst case: absent */
		double t1 = now_s();
		for (int q = 0; q < QUERIES; q++)
			sink += binary_search(a, n, (int32_t)(2 * n - 1));
		double t2 = now_s();

		printf("%10zu %14.2f %14.3f\n", n, (t1 - t0) / QUERIES * 1e6, (t2 - t1) / QUERIES * 1e6);
		free(a);
	}
	return (int)(sink & 0);
}
