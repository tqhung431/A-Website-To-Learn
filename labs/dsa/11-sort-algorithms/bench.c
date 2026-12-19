/* Time the three sorts and the C library qsort() on random and nearly sorted data. */
#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SORTS_USE_QSORT /* the reference */
#include "sorts.h"

static int cmp_u32(const void *a, const void *b)
{
	uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

	return (x > y) - (x < y);
}

static double ms(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

int main(void)
{
	static const size_t sizes[] = { 1000, 10000, 100000, 1000000 };

	printf("%-14s %9s %9s %9s %9s %9s\n", "data", "n", "isort", "msort", "hsort", "qsort");
	for (int nearly = 0; nearly < 2; nearly++)
		for (size_t s = 0; s < 4; s++) {
			size_t n = sizes[s];
			uint32_t *src = malloc(n * 4), *a = malloc(n * 4), *buf = malloc(n * 4);
			double t[4];

			srand(1);
			for (size_t i = 0; i < n; i++)
				src[i] = nearly ? (uint32_t)i : (uint32_t)rand();
			for (size_t k = 0; nearly && k < n / 100; k++) { /* swap 1% of neighbours */
				size_t i = (size_t)rand() % (n - 1);
				uint32_t t = src[i];

				src[i] = src[i + 1];
				src[i + 1] = t;
			}
			for (int alg = 0; alg < 4; alg++) {
				double t0;

				memcpy(a, src, n * 4);
				t0 = ms();
				if (alg == 0 && (n <= 10000 || nearly))
					isort(a, n, 4, cmp_u32);
				else if (alg == 0)
					t0 = -1;
				if (alg == 1)
					msort(a, n, 4, cmp_u32, buf);
				if (alg == 2)
					hsort(a, n, 4, cmp_u32);
				if (alg == 3)
					qsort(a, n, 4, cmp_u32);
				t[alg] = t0 < 0 ? -1 : ms() - t0;
			}
			printf("%-14s %9zu", nearly ? "nearly sorted" : "random", n);
			for (int alg = 0; alg < 4; alg++)
				t[alg] < 0 ? printf(" %9s", "-") : printf(" %7.1fms", t[alg]);
			printf("\n");
			free(src);
			free(a);
			free(buf);
		}
	return 0;
}
