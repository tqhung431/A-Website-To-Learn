#include <errno.h>

#include "timerq.h"

/* Put t at position i and keep its idx in sync: every move goes through here. */
static void place(struct timerq *q, size_t i, struct timer *t)
{
	q->heap[i] = t;
	t->idx = (long)i;
}

/* Move the timer at i up while it is earlier than its parent. */
static void sift_up(struct timerq *q, size_t i)
{
	struct timer *t = q->heap[i];

	while (i > 0) {
		size_t parent = (i - 1) / 2;

		if (!timer_less(t, q->heap[parent]))
			break;
		place(q, i, q->heap[parent]); /* parent moves down: a "hole" moves up */
		i = parent;
	}
	place(q, i, t);
}

/* Move the timer at i down while a child is earlier than it. */
static void sift_down(struct timerq *q, size_t i)
{
	struct timer *t = q->heap[i];

	for (;;) {
		size_t c = 2 * i + 1; /* left child */

		if (c >= q->n)
			break;
		if (c + 1 < q->n && timer_less(q->heap[c + 1], q->heap[c]))
			c++; /* the earlier of the two children */
		if (!timer_less(q->heap[c], t))
			break;
		place(q, i, q->heap[c]);
		i = c;
	}
	place(q, i, t);
}

int tq_add(struct timerq *q, struct timer *t, uint32_t expires)
{
	if (t->idx >= 0)
		return -EBUSY;
	if (q->n == q->cap)
		return -ENOSPC;
	t->expires = expires;
	t->seq = q->next_seq++;
	place(q, q->n++, t);
	sift_up(q, q->n - 1);
	return 0;
}

int tq_cancel(struct timerq *q, struct timer *t)
{
	size_t i;
	struct timer *last;

	if (t->idx < 0 || (size_t)t->idx >= q->n || q->heap[t->idx] != t)
		return -ENOENT;
	i = (size_t)t->idx;
	last = q->heap[--q->n];
	t->idx = -1;
	if (last != t) {
		/* The last timer fills the hole. It may belong above or below it. */
		place(q, i, last);
		if (i > 0 && timer_less(last, q->heap[(i - 1) / 2]))
			sift_up(q, i);
		else
			sift_down(q, i);
	}
	return 0;
}

struct timer *tq_pop_expired(struct timerq *q, uint32_t now)
{
	struct timer *t = tq_peek(q);

	if (!t || tick_before(now, t->expires))
		return NULL;
	tq_cancel(q, t);
	return t;
}
