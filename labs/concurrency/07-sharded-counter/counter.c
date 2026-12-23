/*
 * counter.c — Lab 7.1. The starter adds to shard 0 with a plain read and write: a data
 * race, and every thread on one cache line.
 */
#include "counter.h"

void counter_init(struct counter *c)
{
	for (int i = 0; i < SHARDS; i++)
		atomic_init(&c->shard[i].value, 0);
}


void counter_add(struct counter *c, unsigned hint, uint64_t n)
{
	/*
	 * TODO: atomic_fetch_add_explicit(&c->shard[hint % SHARDS].value, n, memory_order_relaxed)
	 * Relaxed is enough: nothing else is published through this counter, we only need
	 * the add itself to be indivisible.
	 */
	(void)hint;
	uint64_t v = atomic_load_explicit(&c->shard[0].value, memory_order_relaxed);
	atomic_store_explicit(&c->shard[0].value, v + n, memory_order_relaxed);
}

uint64_t counter_read(struct counter *c)
{
	/* TODO: the sum of atomic_load_explicit(..., memory_order_relaxed) over all shards. */
	return atomic_load_explicit(&c->shard[0].value, memory_order_relaxed);
}
