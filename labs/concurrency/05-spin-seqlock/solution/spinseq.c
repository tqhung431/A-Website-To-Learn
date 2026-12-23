/*
 * spinseq.c — Lab 5.1, reference solution.
 */
#include "spinseq.h"

void spin_init(struct spinlock *s)
{
	atomic_init(&s->locked, false);
}

void seq_init(struct seqpair *p)
{
	atomic_init(&p->seq, 0);
	atomic_init(&p->x, 0);
	atomic_init(&p->y, 0);
}


bool spin_trylock(struct spinlock *s)
{
	return !atomic_exchange_explicit(&s->locked, true, memory_order_acquire);
}

void spin_lock(struct spinlock *s)
{
	for (;;) {
		if (!atomic_exchange_explicit(&s->locked, true, memory_order_acquire))
			return;
		while (atomic_load_explicit(&s->locked, memory_order_relaxed))
			spin_pause();
	}
}

void spin_unlock(struct spinlock *s)
{
	atomic_store_explicit(&s->locked, false, memory_order_release);
}

void seq_write(struct seqpair *p, long x, long y)
{
	unsigned s = atomic_load_explicit(&p->seq, memory_order_relaxed);

	atomic_store_explicit(&p->seq, s + 1, memory_order_relaxed);
	atomic_store_explicit(&p->x, x, memory_order_release);
	atomic_store_explicit(&p->y, y, memory_order_release);
	atomic_store_explicit(&p->seq, s + 2, memory_order_release);
}

unsigned seq_read(struct seqpair *p, long *x, long *y)
{
	for (unsigned retries = 0;; retries++) {
		unsigned s1 = atomic_load_explicit(&p->seq, memory_order_acquire);
		if (s1 & 1) {
			spin_pause();
			continue;
		}
		*x = atomic_load_explicit(&p->x, memory_order_acquire);
		*y = atomic_load_explicit(&p->y, memory_order_acquire);
		unsigned s2 = atomic_load_explicit(&p->seq, memory_order_relaxed);
		if (s1 == s2)
			return retries;
	}
}
