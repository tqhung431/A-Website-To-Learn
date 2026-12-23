/*
 * counter.h — Lab 7.1: a sharded counter.
 *
 * Many threads add, few read: request counters, byte counters, statistics. One atomic
 * counter is correct but every add takes its cache line away from every other core. A
 * sharded counter gives each thread (by a hint, such as its thread number) its own shard;
 * add touches one shard, read sums them all. Reads become slower and only approximate
 * while adds are in flight; adds scale.
 *
 * You write counter_add and counter_read in counter.c, and the layout in shard.h.
 */
#ifndef COUNTER_H
#define COUNTER_H

#include <stdint.h>

/* <> not "": with make SOL=1, solution/shard.h must win over ./shard.h. */
#include <shard.h>

#define SHARDS 8

struct counter {
	struct shard shard[SHARDS];
};

void counter_init(struct counter *c); /* given: every shard 0 */

/* Add n to shard (hint % SHARDS). Only needs to be atomic, not ordered. */
void counter_add(struct counter *c, unsigned hint, uint64_t n);

/* The sum of the shards. Exact once the adders are done; while they run, some value
 * between the true count at the start and at the end of the call. */
uint64_t counter_read(struct counter *c);

#endif /* COUNTER_H */
