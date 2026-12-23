/*
 * spinseq.c — Lab 5.1. The starter spinlock does not lock and the starter seqlock ignores
 * the sequence number. Write the TODOs with explicit memory orders (the _explicit functions
 * of <stdatomic.h>), and be ready to say why each order is enough.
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
	/* TODO: one atomic_exchange_explicit(&s->locked, true, memory_order_acquire); we got
	 * the lock if the OLD value was false. */
	(void)s;
	return true;
}

void spin_lock(struct spinlock *s)
{
	/*
	 * TODO: test-and-test-and-set:
	 *   for (;;) {
	 *       if (exchange(locked, true, acquire) == false) return;   <- won
	 *       while (load(locked, relaxed)) spin_pause();               <- wait, read-only
	 *   }
	 * The inner loop only READS, so the cache line stays shared among the waiting cores
	 * instead of bouncing between them on every failed exchange.
	 */
	(void)s;
}

void spin_unlock(struct spinlock *s)
{
	/* TODO: atomic_store_explicit(&s->locked, false, memory_order_release). Release: every
	 * write made while holding the lock is visible to the next thread that acquires it. */
	(void)s;
}

void seq_write(struct seqpair *p, long x, long y)
{
	/*
	 * TODO (one writer at a time, so seq can be read relaxed here):
	 *   s = load(seq, relaxed)
	 *   store(seq, s + 1, relaxed)            odd: readers will retry
	 *   store(x, x, release); store(y, y, release)
	 *                                         release: the odd seq cannot move after them
	 *   store(seq, s + 2, release)            even again, publishes x and y
	 */
	atomic_store_explicit(&p->x, x, memory_order_relaxed);
	atomic_store_explicit(&p->y, y, memory_order_relaxed);
}

unsigned seq_read(struct seqpair *p, long *x, long *y)
{
	/*
	 * TODO:
	 *   for (retries = 0;; retries++) {
	 *       s1 = load(seq, acquire)
	 *       if (s1 is odd) { spin_pause(); continue; }    a write is in progress
	 *       *x = load(x, acquire); *y = load(y, acquire)  acquire: the second seq load
	 *       s2 = load(seq, relaxed)                       cannot move before them
	 *       if (s1 == s2) return retries;                 no write happened in between
	 *   }
	 */
	*x = atomic_load_explicit(&p->x, memory_order_relaxed);
	*y = atomic_load_explicit(&p->y, memory_order_relaxed);
	return 0;
}
