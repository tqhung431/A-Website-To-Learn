/*
 * counter.c — Lab 7.1, reference solution.
 */
#include "counter.h"

void counter_init(struct counter *c)
{
	for (int i = 0; i < SHARDS; i++)
		atomic_init(&c->shard[i].value, 0);
}


void counter_add(struct counter *c, unsigned hint, uint64_t n)
{
	atomic_fetch_add_explicit(&c->shard[hint % SHARDS].value, n, memory_order_relaxed);
}

uint64_t counter_read(struct counter *c)
{
	uint64_t sum = 0;

	for (int i = 0; i < SHARDS; i++)
		sum += atomic_load_explicit(&c->shard[i].value, memory_order_relaxed);
	return sum;
}
