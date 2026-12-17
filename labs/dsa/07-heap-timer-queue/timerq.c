#include <errno.h>

#include "timerq.h"

/*
 * TODO (Lab 4.1). The heap lives in q->heap[0 .. n-1]:
 *     parent(i) = (i - 1) / 2,   children(i) = 2i + 1 and 2i + 2
 * Order with timer_less(). Whenever you store a timer at heap[i], also set its
 * idx = i (a small helper "place(q, i, t)" makes that hard to forget).
 *
 *  - tq_add:    -EBUSY if t->idx >= 0, -ENOSPC if full. Set expires and seq
 *               (q->next_seq++), put t at the end, sift it UP.
 *  - tq_cancel: -ENOENT unless q->heap[t->idx] == t. Move the LAST timer into t's
 *               slot, shrink n, then sift that timer up OR down (it can go either way).
 *               Set t->idx = -1.
 *  - tq_pop_expired: if the earliest timer has expires <= now (use tick_before, not <),
 *               remove it as in tq_cancel and return it; otherwise return NULL.
 */

int tq_add(struct timerq *q, struct timer *t, uint32_t expires)
{
	(void)q;
	(void)t;
	(void)expires;
	return -ENOSYS;
}

int tq_cancel(struct timerq *q, struct timer *t)
{
	(void)q;
	(void)t;
	return -ENOSYS;
}

struct timer *tq_pop_expired(struct timerq *q, uint32_t now)
{
	(void)q;
	(void)now;
	return NULL;
}
