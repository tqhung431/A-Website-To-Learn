/*
 * cache.c — same O(n) traversal, three memory layouts:
 *   1. an int array
 *   2. a linked list whose nodes sit next to each other in memory
 *   3. the same nodes linked in random order
 * Built with -O2 and no sanitizers (see `make demo-cache`).
 */
#define _POSIX_C_SOURCE 199309L /* clock_gettime() under -std=c11 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct node {
	struct node *next;
	int v;
};

static double now_s(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec * 1e-9;
}

static long sum_list(const struct node *p)
{
	long x = 0;

	for (; p; p = p->next)
		x += p->v;
	return x;
}

int main(void)
{
	enum { N = 1 << 22, ROUNDS = 10 }; /* 4M elements: far larger than any CPU cache */
	int *a = malloc(N * sizeof(*a));
	struct node *pool = malloc(N * sizeof(*pool));
	size_t *perm = malloc(N * sizeof(*perm));
	volatile long sink = 0;
	double t0;

	if (!a || !pool || !perm)
		return 1;
	for (size_t i = 0; i < N; i++) {
		a[i] = (int)i;
		pool[i].v = (int)i;
		perm[i] = i;
	}

	t0 = now_s();
	for (int r = 0; r < ROUNDS; r++) {
		long x = 0;

		for (size_t i = 0; i < N; i++)
			x += a[i];
		sink += x;
	}
	printf("array                  %7.2f ns/element\n", (now_s() - t0) / ROUNDS / N * 1e9);

	for (size_t i = 0; i + 1 < N; i++)
		pool[i].next = &pool[i + 1];
	pool[N - 1].next = NULL;
	t0 = now_s();
	for (int r = 0; r < ROUNDS; r++)
		sink += sum_list(pool);
	printf("list, nodes in order   %7.2f ns/element\n", (now_s() - t0) / ROUNDS / N * 1e9);

	srand(1); /* Fisher-Yates shuffle of the link order */
	for (size_t i = N - 1; i > 0; i--) {
		size_t j = (((size_t)rand() << 16) ^ (size_t)rand()) % (i + 1), t = perm[i];

		perm[i] = perm[j];
		perm[j] = t;
	}
	for (size_t i = 0; i + 1 < N; i++)
		pool[perm[i]].next = &pool[perm[i + 1]];
	pool[perm[N - 1]].next = NULL;
	t0 = now_s();
	for (int r = 0; r < ROUNDS; r++)
		sink += sum_list(&pool[perm[0]]);
	printf("list, nodes scattered  %7.2f ns/element\n", (now_s() - t0) / ROUNDS / N * 1e9);

	free(a);
	free(pool);
	free(perm);
	return (int)(sink & 0);
}
