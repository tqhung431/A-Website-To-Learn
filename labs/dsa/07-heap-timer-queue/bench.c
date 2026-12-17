/*
 * Heap timer queue vs a sorted linked list (what many small RTOSes use).
 * For each n: add n timers with random deadlines, then pop them all.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "timerq.h"

struct lnode {
	uint32_t expires;
	struct lnode *next;
};

static double now_us(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3;
}

/* Sorted insert: walk until the first later deadline. O(n) per add, O(1) per pop. */
static void list_add_sorted(struct lnode **head, struct lnode *n)
{
	struct lnode **pp = head;

	while (*pp && !tick_before(n->expires, (*pp)->expires))
		pp = &(*pp)->next;
	n->next = *pp;
	*pp = n;
}

int main(void)
{
	static const size_t sizes[] = { 100, 1000, 10000, 50000 };

	printf("%8s  %14s  %14s\n", "timers", "sorted list us", "binary heap us");
	for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
		size_t n = sizes[s];
		uint32_t *exp = malloc(n * sizeof(*exp));
		struct lnode *nodes = malloc(n * sizeof(*nodes)), *head = NULL;
		struct timer *tm = malloc(n * sizeof(*tm));
		struct timer **heap = malloc(n * sizeof(*heap));
		struct timerq q;
		volatile uint32_t sink = 0;
		double t0, t1, t2;

		srand(1);
		for (size_t i = 0; i < n; i++)
			exp[i] = (uint32_t)rand() % 1000000u;

		t0 = now_us();
		for (size_t i = 0; i < n; i++) {
			nodes[i].expires = exp[i];
			list_add_sorted(&head, &nodes[i]);
		}
		while (head) {
			sink += head->expires;
			head = head->next;
		}
		t1 = now_us();
		tq_init(&q, heap, n);
		for (size_t i = 0; i < n; i++) {
			timer_init(&tm[i], NULL);
			tq_add(&q, &tm[i], exp[i]);
		}
		for (struct timer *t; (t = tq_pop_expired(&q, 2000000u));)
			sink += t->expires;
		t2 = now_us();
		printf("%8zu  %14.0f  %14.0f\n", n, t1 - t0, t2 - t1);
		free(exp);
		free(nodes);
		free(tm);
		free(heap);
	}
	return 0;
}
